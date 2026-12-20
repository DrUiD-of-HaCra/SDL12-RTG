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

struct SDL_PrivateGLData
{
    struct Library *base;
    struct MiniGLTable *table;
    void *context;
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
