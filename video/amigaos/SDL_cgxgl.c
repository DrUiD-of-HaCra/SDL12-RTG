/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998, 1999, 2000, 2001  Sam Lantinga

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public
    License along with this library; if not, write to the Free
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

    Sam Lantinga
    slouken@libsdl.org
*/

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_cgxgl.c,v 1.2 2002/11/20 08:51:36 gabry Exp $";
#endif

// MiniGL 29.1 on Classic AmigaOS, stack ABI with a per-device context.
#include "SDL_cgxgl_c.h"
#include "SDL_cgxvideo.h"
#include "SDL_minigl.h"
#include "SDL_minigl_table.h"
#include "SDL_error.h"
#include <proto/exec.h>

enum
{
#define SDL_GL_PROC( result, name, params, args, member, call ) index_##name,
#include "SDL_glprocs.h"
#undef SDL_GL_PROC
    entry_count
};

// Only BLIT modes need a staging tile and a copy of the affected GL state.
// Classic cannot reliably query these values through glGetIntegerv.
#define TILE 64
struct Overlay
{
    GLuint texture[2], binding;
    GLenum mode, source, destination, alphaFunc;
    GLclampf alphaRef;
    GLint viewport[4];
    GLfloat color[4], uv[2];
    unsigned locks;
    int allocated[2];
    unsigned next;
    unsigned enabled;
    Uint32 pixels[TILE * TILE];
};

struct SDL_PrivateGLData
{
    struct Library *base;
    struct MiniGLTable *table;
    void *context;
    struct Overlay *overlay;
    Uint16 code[entry_count][6];
};

typedef char check_table_size[sizeof( struct MiniGLTable ) == 840 ? 1 : -1];

// Receive the device in A0. No resident data access through the caller's A4.
#define SDL_GL_PROC( result, name, params, args, member, call ) \
static result adapt_##name params \
{ \
    register struct SDL_PrivateGLData *state asm( "a0" ); \
    asm volatile( "" : "=a"( state ) ); \
    return state->table->member call; \
}
#include "SDL_glprocs.h"
#undef SDL_GL_PROC

// Bind A0 without moving stack arguments or the client's return address.
static void bind_entry( struct SDL_PrivateGLData *state, int index, void *target )
{
    Uint16 *code = state->code[index];
    code[0] = 0x207c; // movea.l #state,a0
    code[1] = (ULONG)state >> 16;
    code[2] = (ULONG)state;
    code[3] = 0x4ef9; // jmp target.l
    code[4] = (ULONG)target >> 16;
    code[5] = (ULONG)target;
}

// Fetch the sole MiniGL API vector, matching the SDK import library.
static struct MiniGLTable *dispatch( struct Library *base )
{
    register struct Library *lib asm( "a6" ) = base;
    register struct MiniGLTable *table asm( "d0" );
    asm volatile( "jsr -30(a6)" : "=r"( table ) : "r"( lib ) : "a0", "a1", "d1", "cc", "memory" );
    return table;
}

// Validate the complete dispatch contract before accepting the driver.
int CGX_GL_LoadLibrary( _THIS, const char *path )
{
    if ( this->gl_data )
    {
        if ( !path )
        {
            return 0;
        }
        SDL_SetError( "MiniGL already loaded" );
        return -1;
    }
    struct SDL_PrivateGLData *state = calloc( 1, sizeof( *state ) );
    if ( !state )
    {
        SDL_OutOfMemory( );
        return -1;
    }
    const char *file = path ? path : "minigl.library";
    state->base = OpenLibrary( (STRPTR)file, 29 );
    if ( !state->base )
    {
        free( state );
        SDL_SetError( "Cannot open %s (MiniGL 29.1 required)", file );
        return -1;
    }
    if ( state->base->lib_NegSize < 30 )
    {
        goto incompatible;
    }
    struct MiniGLTable *t = dispatch( state->base );
    state->table = t;
    if ( !t || t->version != 5 || t->size < sizeof( *t ) || (t->flags&1) ||
         !t->current || !t->MGLCreateContextFromWindow || !t->MGLDeleteContext ||
         !t->MGLSwitchDisplay || !t->mglChooseWindowMode || !t->mglChoosePixelDepth ||
         !t->mglChooseZBufferDepth || !t->mglChooseNumberOfBuffers )
    {
        goto incompatible;
    }
#define SDL_GL_PROC( result, name, params, args, member, call ) \
    if ( !t->member ) \
    { \
        goto incompatible; \
    } \
    bind_entry( state, index_##name, adapt_##name );
#include "SDL_glprocs.h"
#undef SDL_GL_PROC
    CacheClearU( );
    this->gl_data = state;
    this->gl_config.driver_loaded = 1;
    return 0;

incompatible:
    CloseLibrary( state->base );
    free( state );
    SDL_SetError( "MiniGL 29.1 requires a complete ABI 5 table (840 bytes)" );
    return -1;
}

// Return only standard GL signatures, never raw MiniGL dispatch addresses.
void *CGX_GL_GetProcAddress( _THIS, const char *proc )
{
    if ( !this->gl_data || !this->gl_data->context )
    {
        SDL_SetError( "No active MiniGL context" );
        return NULL;
    }
#define SDL_GL_PROC( result, name, params, args, member, call ) \
    if ( !strcmp( proc, #name ) ) \
    { \
        return this->gl_data->code[index_##name]; \
    }
#include "SDL_glprocs.h"
#undef SDL_GL_PROC
    SDL_SetError( "Unknown MiniGL function %s", proc );
    return NULL;
}

// Delete the context while its window and library are still valid.
void CGX_GL_DestroyContext( _THIS )
{
    struct SDL_PrivateGLData *state = this->gl_data;
    if ( state && state->context )
    {
        if ( state->overlay )
        {
            state->table->GLDeleteTextures( state->context, 2, state->overlay->texture );
            free( state->overlay );
            state->overlay = NULL;
#define SDL_GL_PROC( result, name, params, args, member, call ) bind_entry( state, index_##name, adapt_##name );
#include "SDL_glprocs.h"
#undef SDL_GL_PROC
            CacheClearU( );
        }
        state->table->MGLDeleteContext( state->context );
        if ( *state->table->current == state->context )
        {
            *state->table->current = NULL;
        }
        state->context = NULL;
    }
}

// Release an explicit load even if no window was ever created.
void CGX_GL_Quit( _THIS )
{
    if ( this->gl_data )
    {
        CGX_GL_DestroyContext( this );
        CloseLibrary( this->gl_data->base );
        free( this->gl_data );
        this->gl_data = NULL;
        this->gl_config.driver_loaded = 0;
    }
}

// Use the same native window for input and MiniGL presentation.
int CGX_GL_Init( _THIS, int bpp )
{
    if ( CGX_GL_LoadLibrary( this, NULL ) < 0 )
    {
        return -1;
    }
    struct SDL_PrivateGLData *state = this->gl_data;
    struct MiniGLTable *t = state->table;
    if ( *t->current )
    {
        CGX_GL_Quit( this );
        SDL_SetError( "MiniGL driver already has a current context" );
        return -1;
    }
    t->mglChooseWindowMode( GL_TRUE );
    t->mglChoosePixelDepth( (t->flags&4) && bpp == 32 ? 24 : bpp );
    t->mglChooseZBufferDepth( this->gl_config.depth_size );
    t->mglChooseNumberOfBuffers( this->gl_config.double_buffer ? 2 : 1 );
    state->context = t->MGLCreateContextFromWindow( SDL_Window );
    if ( !state->context )
    {
        CGX_GL_Quit( this );
        SDL_SetError( "MiniGL context creation failed (check Warp3D and display mode)" );
        return -1;
    }
    return CGX_GL_MakeCurrent( this );
}

// Select this client's context for SDK operations that consult current.
int CGX_GL_MakeCurrent( _THIS )
{
    struct SDL_PrivateGLData *state = this->gl_data;
    if ( !state || !state->context )
    {
        SDL_SetError( "No active MiniGL context" );
        return -1;
    }
    *state->table->current = state->context;
    return 0;
}

// Present once without using the software update path.
void CGX_GL_SwapBuffers( _THIS )
{
    struct SDL_PrivateGLData *state = this->gl_data;
    state->table->MGLSwitchDisplay( state->context );
}

// Query the driver instead of echoing the requested framebuffer properties.
int CGX_GL_GetAttribute( _THIS, SDL_GLattr attr, int *value )
{
    struct SDL_PrivateGLData *state = this->gl_data;
    GLenum token;
    switch ( attr )
    {
        case SDL_GL_RED_SIZE: token = GL_RED_BITS;
            break;
        case SDL_GL_GREEN_SIZE: token = GL_GREEN_BITS;
            break;
        case SDL_GL_BLUE_SIZE: token = GL_BLUE_BITS;
            break;
        case SDL_GL_ALPHA_SIZE: token = GL_ALPHA_BITS;
            break;
        case SDL_GL_DEPTH_SIZE: token = GL_DEPTH_BITS;
            break;
        case SDL_GL_DOUBLEBUFFER: token = GL_DOUBLEBUFFER;
            break;
        default:
            SDL_SetError( "Unsupported MiniGL attribute" );
            return -1;
    }
    if ( !value || !state || !state->context )
    {
        SDL_SetError( "MiniGL query requires a context and destination" );
        return -1;
    }
    GLint actual = -1;
    state->table->GLGetIntegerv( state->context, token, &actual );
    if ( state->table->GLGetError( state->context ) || actual < 0 ||
         (state->base->lib_Version == 29 && !actual &&
          (attr == SDL_GL_DEPTH_SIZE || attr == SDL_GL_DOUBLEBUFFER)) )
    {
        SDL_SetError( "MiniGL cannot query attribute %d", attr );
        return -1;
    }
    *value = actual;
    return 0;
}

// Adapter calls run with the caller's A4, so use no resident globals here.
static inline unsigned capability_bit( GLenum cap )
{
    switch ( cap )
    {
        case GL_TEXTURE_2D:
            return 1u << 0;
        case GL_BLEND:
            return 1u << 1;
        case GL_DEPTH_TEST:
            return 1u << 2;
        case GL_ALPHA_TEST:
            return 1u << 3;
        case GL_CULL_FACE:
            return 1u << 4;
        case GL_LIGHTING:
            return 1u << 5;
        case GL_SCISSOR_TEST:
            return 1u << 6;
        case GL_FOG:
            return 1u << 7;
        default:
            return 0;
    }
}

// Restore the application alpha test after masked tiles.
static void overlay_glAlphaFunc( GLenum func, GLclampf ref )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    state->overlay->alphaFunc = func;
    state->overlay->alphaRef = ref;
    state->table->GLAlphaFunc( state->context, func, ref );
}

// Remember glEnable for restoration after SDL draws its overlay.
static void overlay_glEnable( GLenum cap )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->enabled |= capability_bit( cap );
    state->table->MGLSetState( state->context, cap, 1 );
}

// Remember glDisable for restoration after SDL draws its overlay.
static void overlay_glDisable( GLenum cap )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->enabled &= ~capability_bit( cap );
    state->table->MGLSetState( state->context, cap, 0 );
}

// Remember glMatrixMode for restoration after SDL draws its overlay.
static void overlay_glMatrixMode( GLenum mode )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->mode = mode;
    state->table->GLMatrixMode( state->context, mode );
}

// Remember glBindTexture for restoration after SDL draws its overlay.
static void overlay_glBindTexture( GLenum target, GLuint texture )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->binding = texture;
    state->table->GLBindTexture( state->context, target, texture );
}

// Remember glDeleteTextures for restoration after SDL draws its overlay.
static void overlay_glDeleteTextures( GLsizei n, const GLuint *textures )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    for ( int i = 0; i < n; ++i )
    {
        if ( textures[i] == o->binding )
        {
            o->binding = 0;
        }
    }
    state->table->GLDeleteTextures( state->context, n, textures );
}

// Remember glBlendFunc for restoration after SDL draws its overlay.
static void overlay_glBlendFunc( GLenum sfactor, GLenum dfactor )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->source = sfactor;
    o->destination = dfactor;
    state->table->GLBlendFunc( state->context, sfactor, dfactor );
}

// Remember glViewport for restoration after SDL draws its overlay.
static void overlay_glViewport( GLint x, GLint y, GLsizei width, GLsizei height )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->viewport[0] = x;
    o->viewport[1] = y;
    o->viewport[2] = width;
    o->viewport[3] = height;
    state->table->GLViewport( state->context, x, y, width, height );
}

// Remember glTexCoord2f for restoration after SDL draws its overlay.
static void overlay_glTexCoord2f( GLfloat s, GLfloat t )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->uv[0] = s;
    o->uv[1] = t;
    state->table->GLTexCoord2f( state->context, s, t );
}

// Remember glColor4f for restoration after SDL draws its overlay.
static void overlay_glColor4f( GLfloat red, GLfloat green, GLfloat blue, GLfloat alpha )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->color[0] = red;
    o->color[1] = green;
    o->color[2] = blue;
    o->color[3] = alpha;
    state->table->GLColor4f( state->context, red, green, blue, alpha );
}

// Remember glColor3f for restoration after SDL draws its overlay.
static void overlay_glColor3f( GLfloat red, GLfloat green, GLfloat blue )
{
    register struct SDL_PrivateGLData *state asm( "a0" );
    asm volatile( "" : "=a"( state ) );
    struct Overlay *o = state->overlay;
    o->color[0] = red;
    o->color[1] = green;
    o->color[2] = blue;
    o->color[3] = 1.0f;
    state->table->GLColor4f( state->context, red, green, blue, 1.0f );
}

// Keep the native GL screen intact and let SDL own the software shadow.
int CGX_GL_Overlay( _THIS, SDL_Surface *surface )
{
    struct SDL_PrivateGLData *state = this->gl_data;
    struct Overlay *o = calloc( 1, sizeof( *o ) );
    if ( !o )
    {
        SDL_OutOfMemory( );
        return -1;
    }
    state->table->GLGenTextures( state->context, 2, o->texture );
    if ( !o->texture[0] || !o->texture[1] )
    {
        free( o );
        SDL_SetError( "MiniGL cannot allocate the SDL overlay texture" );
        return -1;
    }
    state->overlay = o;
    o->mode = GL_MODELVIEW;
    o->alphaFunc = GL_ALWAYS;
    o->source = GL_ONE;
    o->viewport[2] = surface->w;
    o->viewport[3] = surface->h;
    for ( int i = 0; i < 4; ++i )
    {
        o->color[i] = 1.0f;
    }
    bind_entry( state, index_glAlphaFunc, overlay_glAlphaFunc );
    bind_entry( state, index_glEnable, overlay_glEnable );
    bind_entry( state, index_glDisable, overlay_glDisable );
    bind_entry( state, index_glMatrixMode, overlay_glMatrixMode );
    bind_entry( state, index_glBindTexture, overlay_glBindTexture );
    bind_entry( state, index_glDeleteTextures, overlay_glDeleteTextures );
    bind_entry( state, index_glBlendFunc, overlay_glBlendFunc );
    bind_entry( state, index_glViewport, overlay_glViewport );
    bind_entry( state, index_glTexCoord2f, overlay_glTexCoord2f );
    bind_entry( state, index_glColor4f, overlay_glColor4f );
    bind_entry( state, index_glColor3f, overlay_glColor3f );
    CacheClearU( );
    return 0;
}

// Change only the state used to composite an RGBA tile.
void CGX_GL_OverlayLock( _THIS, int lock )
{
    struct SDL_PrivateGLData *state = this ? this->gl_data : NULL;
    struct Overlay *o = state ? state->overlay : NULL;
    if ( !o )
    {
        return;
    }
    if ( lock )
    {
        if ( ++o->locks > 1 )
        {
            return;
        }
    }
    else if ( !o->locks || --o->locks )
    {
        return;
    }
    struct MiniGLTable *t = state->table;
    void *c = state->context;
    const GLenum caps[] = { GL_TEXTURE_2D, GL_BLEND, GL_DEPTH_TEST, GL_ALPHA_TEST, GL_CULL_FACE, GL_LIGHTING, GL_SCISSOR_TEST, GL_FOG };
    for ( unsigned i = 0; i < SDL_arraysize( caps ); ++i )
    {
        unsigned saved = !!(o->enabled & capability_bit( caps[i] ));
        unsigned wanted = caps[i] == GL_TEXTURE_2D || caps[i] == GL_BLEND;
        if ( saved != wanted )
        {
            t->MGLSetState( c, caps[i], lock ? wanted : saved );
        }
    }
    if ( lock )
    {
        t->GLMatrixMode( c, GL_PROJECTION );
        t->GLPushMatrix( c );
        t->GLLoadIdentity( c );
        t->GLMatrixMode( c, GL_MODELVIEW );
        t->GLPushMatrix( c );
        t->GLLoadIdentity( c );
        t->GLViewport( c, 0, 0, this->shadow->w, this->shadow->h );
        t->GLBlendFunc( c, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );
        t->GLColor4f( c, 1, 1, 1, 1 );
    }
    else
    {
        t->GLBindTexture( c, GL_TEXTURE_2D, o->binding );
        t->GLColor4f( c, o->color[0], o->color[1], o->color[2], o->color[3] );
        t->GLTexCoord2f( c, o->uv[0], o->uv[1] );
        t->GLAlphaFunc( c, o->alphaFunc, o->alphaRef );
        t->GLBlendFunc( c, o->source, o->destination );
        t->GLViewport( c, o->viewport[0], o->viewport[1], o->viewport[2], o->viewport[3] );
        t->GLMatrixMode( c, GL_MODELVIEW );
        t->GLPopMatrix( c );
        t->GLMatrixMode( c, GL_PROJECTION );
        t->GLPopMatrix( c );
        t->GLMatrixMode( c, o->mode );
    }
}

// Upload bounded, tightly packed tiles without relying on GL_UNPACK_ROW_LENGTH.
void CGX_GL_OverlayRects( _THIS, int count, const SDL_Rect *rects )
{
    struct SDL_PrivateGLData *state = this ? this->gl_data : NULL;
    if ( !state || !state->overlay || !rects || count <= 0 )
    {
        return;
    }
    CGX_GL_OverlayLock( this, 1 );
    SDL_Surface *s = this->shadow;
    struct MiniGLTable *t = state->table;
    void *c = state->context;
    Uint32 *tile = state->overlay->pixels;
    int masked = 0;
    for ( int i = 0; i < count; ++i )
    {
        int right = SDL_min( s->w, rects[i].x + rects[i].w );
        int bottom = SDL_min( s->h, rects[i].y + rects[i].h );
        for ( int y = SDL_max( 0, rects[i].y ); y < bottom; y += TILE )
        {
            for ( int x = SDL_max( 0, rects[i].x ); x < right; x += TILE )
            {
                int w = SDL_min( TILE, right-x );
                int h = SDL_min( TILE, bottom-y );
                int binary = 1;
                for ( int row = 0; row < h; ++row )
                {
                    Uint8 *src = (Uint8 *)s->pixels + (y+row) * s->pitch + x * 4;
                    memcpy( tile + row * TILE, src, w * 4 );
                    for ( int col = 0; binary && col < w; ++col )
                    {
                        Uint8 alpha = src[col*4+3];
                        binary = alpha == 0 || alpha == 255;
                    }
                }
                // Classic expands 4-bit alpha to 0..240. Avoid blending opaque texels.
                if ( binary != masked )
                {
                    masked = binary;
                    t->MGLSetState( c, GL_BLEND, !masked );
                    t->MGLSetState( c, GL_ALPHA_TEST, masked );
                    t->GLAlphaFunc( c, GL_GREATER, 0.5f );
                }
                // Wazp3D can still be sampling the previous tile during the next upload.
                unsigned slot = state->overlay->next;
                state->overlay->next ^= 1;
                t->GLBindTexture( c, GL_TEXTURE_2D, state->overlay->texture[slot] );
                if ( !state->overlay->allocated[slot] )
                {
                    t->GLTexImage2D( c, GL_TEXTURE_2D, 0, GL_RGBA, TILE, TILE, 0, GL_RGBA, GL_UNSIGNED_BYTE, tile );
                    t->GLTexParameteri( c, GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
                    t->GLTexParameteri( c, GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
                    state->overlay->allocated[slot] = 1;
                }
                else
                {
                    t->GLTexSubImage2D( c, GL_TEXTURE_2D, 0, 0, 0, TILE, TILE, GL_RGBA, GL_UNSIGNED_BYTE, tile );
                }
                GLfloat l = 2.0f * x / s->w - 1;
                GLfloat r = 2.0f * (x+w) / s->w - 1;
                GLfloat top = 1 - 2.0f * y / s->h;
                GLfloat b = 1 - 2.0f * (y+h) / s->h;
                GLfloat u = (GLfloat)w / TILE;
                GLfloat v = (GLfloat)h / TILE;
                t->GLBegin( c, GL_TRIANGLE_FAN );
                t->GLTexCoord2f( c, 0, 0 );
                t->GLVertex4f( c, l, top, 0, 1 );
                t->GLTexCoord2f( c, 0, v );
                t->GLVertex4f( c, l, b, 0, 1 );
                t->GLTexCoord2f( c, u, v );
                t->GLVertex4f( c, r, b, 0, 1 );
                t->GLTexCoord2f( c, u, 0 );
                t->GLVertex4f( c, r, top, 0, 1 );
                t->GLEnd( c );
            }
        }
    }
    if ( masked )
    {
        t->MGLSetState( c, GL_BLEND, 1 );
        t->MGLSetState( c, GL_ALPHA_TEST, 0 );
    }
    CGX_GL_OverlayLock( this, 0 );
}
