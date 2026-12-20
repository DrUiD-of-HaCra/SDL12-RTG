/* Classic CGX window and hardware surface checks. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <string.h>

// Read a visible row including two pixels outside the updated rectangle.
static int visible( struct Library *CyberGfxBase, int blue )
{
    struct Window *w = SDL_AmigaWindowAddr( );
    Uint8 rgb[34 * 3];
    if ( !w )
    {
        return 0;
    }
    // Intuition can keep the window on the original bitmap after a page exchange.
    struct RastPort *port = (SDL_GetVideoSurface( )->flags & SDL_DOUBLEBUF) ? &w->WScreen->RastPort : w->RPort;
    if ( ReadPixelArray( rgb, 0, 0, sizeof( rgb ), port, 6, 11, 34, 1, RECTFMT_RGB ) != 34 )
    {
        return 0;
    }
    for ( int i = 0; i < 34; ++i )
    {
        Uint8 *p = rgb + 3 * i;
        int hit = i > 0 && i < 33;
        if ( p[1] || p[blue ? 0 : 2] || (hit ? p[blue ? 2 : 0] < 248 : p[blue ? 2 : 0] != 0) )
        {
            printf( "FAIL pixel %d rgb=%d,%d,%d blue=%d\n", i, p[0], p[1], p[2], blue );
            return 0;
        }
    }
    return 1;
}

// Draw through a lock or fill and present a frame with black margins.
static int paint( SDL_Surface *s, struct Library *CyberGfxBase, int blue )
{
    SDL_Rect rect = { 7, 9, 32, 16 };
    Uint32 ink = SDL_MapRGB( s->format, blue ? 0 : 255, 0, blue ? 255 : 0 );
    if ( SDL_FillRect( s, NULL, 0 ) )
    {
        return 0;
    }
    if ( s->flags & SDL_HWSURFACE && !blue )
    {
        if ( s->format->BitsPerPixel != 32 || SDL_LockSurface( s ) )
        {
            return 0;
        }
        for ( int y = rect.y; y < rect.y + rect.h; ++y )
        {
            Uint32 *row = (Uint32 *)( (Uint8 *)s->pixels + y * s->pitch );
            for ( int x = rect.x; x < rect.x + rect.w; ++x )
            {
                row[x] = ink;
            }
        }
        SDL_UnlockSurface( s );
    }
    else if ( SDL_FillRect( s, &rect, ink ) )
    {
        return 0;
    }
    return !SDL_Flip( s ) && visible( CyberGfxBase, blue );
}

// Verify requested depth, backing storage, palette, native window and grab.
static int toggle( int bits, struct Library *CyberGfxBase )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 256, bits, SDL_RESIZABLE );
    if ( !s || s->format->BitsPerPixel != bits )
    {
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    SDL_Color pal[] = { { 0, 0, 0, 0 }, { 255, 0, 0, 0 }, { 0, 0, 255, 0 } };
    if ( bits == 8 && !SDL_SetColors( s, pal, 0, 3 ) )
    {
        return 0;
    }
    void *pixels = s->pixels;
    int pitch = s->pitch;
    struct Window *w = SDL_AmigaWindowAddr( );
    if ( !w || !paint( s, CyberGfxBase, 0 ) || SDL_LockSurface( s ) )
    {
        return 0;
    }
    int refused = !SDL_WM_ToggleFullScreen( s ) && SDL_AmigaWindowAddr( ) == w;
    SDL_UnlockSurface( s );
    if ( !refused || !visible( CyberGfxBase, 0 ) || SDL_WM_GrabInput( SDL_GRAB_ON ) != SDL_GRAB_ON )
    {
        return 0;
    }
    for ( int i = 0; i < 4; ++i )
    {
        int on = !(i & 1);
        SDL_ClearError( );
        if ( !SDL_WM_ToggleFullScreen( s ) || SDL_GetVideoSurface( ) != s ||
             !!(s->flags & SDL_FULLSCREEN) != on || !(s->flags & SDL_RESIZABLE) ||
             s->format->BitsPerPixel != bits || s->pixels != pixels || s->pitch != pitch ||
             SDL_WM_GrabInput( SDL_GRAB_QUERY ) != SDL_GRAB_ON ||
             !visible( CyberGfxBase, i & 1 ) || !paint( s, CyberGfxBase, on ) )
        {
            printf( "FAIL toggle bits=%d step=%d %s\n", bits, i, SDL_GetError( ) );
            return 0;
        }
        SDL_PumpEvents( );
    }
    SDL_WM_GrabInput( SDL_GRAB_OFF );
    printf( "PASS toggle bits=%d pitch=%d\n", bits, pitch );
    return 1;
}

// Check the actual surface flags and verify both lock writes and hardware fills.
static int hardware( Uint32 flags, struct Library *CyberGfxBase )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 256, 32, flags );
    if ( !s || !(s->flags & SDL_HWSURFACE) || (s->flags & SDL_FULLSCREEN) != (flags & SDL_FULLSCREEN) )
    {
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    printf( "HW request=%08lx actual=%08lx pitch=%d\n", (unsigned long)flags, (unsigned long)s->flags, s->pitch );
    fflush( stdout );
    for ( int i = 0; i < 4; ++i )
    {
        if ( !paint( s, CyberGfxBase, i & 1 ) )
        {
            return 0;
        }
    }
    SDL_PixelFormat *f = s->format;
    SDL_Surface *tile = SDL_CreateRGBSurface( SDL_HWSURFACE, 32, 16, 32, f->Rmask, f->Gmask, f->Bmask, 0 );
    SDL_Rect dst = { 7, 9, 32, 16 };
    int ok = tile && (tile->flags & SDL_HWSURFACE) &&
             !SDL_FillRect( tile, NULL, SDL_MapRGB( tile->format, 255, 0, 0 ) ) &&
             !SDL_BlitSurface( tile, NULL, s, &dst ) && (tile->flags & SDL_HWACCEL) &&
             !SDL_Flip( s ) && visible( CyberGfxBase, 0 );
    SDL_FreeSurface( tile );
    if ( !ok )
    {
        puts( "FAIL offscreen hardware blit" );
        return 0;
    }
    puts( "PASS offscreen hardware blit" );
    return !SDL_WM_ToggleFullScreen( s ) && SDL_GetVideoSurface( ) == s && visible( CyberGfxBase, 0 );
}

// Run on a 32-bit RTG Workbench with a matching fullscreen mode.
int main( int argc, char **argv )
{
    if ( SDL_Init( SDL_INIT_VIDEO ) )
    {
        return 10;
    }
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 40 );
    const SDL_VideoInfo *info = SDL_GetVideoInfo( );
    printf( "VRAM KiB=%lu hw=%u hwblit=%u swblit=%u fill=%u\n", (unsigned long)info->video_mem,
            info->hw_available, info->blit_hw, info->blit_sw, info->blit_fill );
    fflush( stdout );
    int ok = CyberGfxBase && info->hw_available && !info->blit_sw && info->blit_fill;
    if ( argc == 1 || !strcmp( argv[1], "--toggle" ) )
    {
        for ( int bits = 8; ok && bits <= 32; bits *= 2 )
        {
            ok = toggle( bits, CyberGfxBase );
        }
    }
    if ( argc == 1 || !strcmp( argv[1], "--hardware" ) )
    {
        ok = ok && hardware( SDL_HWSURFACE, CyberGfxBase ) &&
             hardware( SDL_FULLSCREEN | SDL_HWSURFACE | SDL_DOUBLEBUF, CyberGfxBase );
    }
    if ( CyberGfxBase )
    {
        CloseLibrary( CyberGfxBase );
    }
    if ( !ok )
    {
        printf( "FAIL RTG modes %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( ok )
    {
        puts( "PASS RTG modes" );
    }
    return ok ? 0 : 10;
}
