/* AGA screen and palette readback on AmigaOS 3.1. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <graphics/gfxbase.h>
#include <graphics/modeid.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>

// Check all planes, two clipped updates, a one-pixel tail and unreported changes.
static int check_mode( struct GfxBase *GfxBase, int width, int height )
{
    Uint32 flags = SDL_FULLSCREEN | SDL_HWPALETTE;
    if ( width & 31 )
    {
        flags |= SDL_DOUBLEBUF;
    }
    SDL_Surface *s = SDL_SetVideoMode( width, height, 8, flags );
    struct Window *window = SDL_AmigaWindowAddr( );
    if ( !s || !window || !(s->flags & SDL_FULLSCREEN) || !(s->flags & SDL_HWPALETTE) ||
         (s->flags & (SDL_HWSURFACE | SDL_DOUBLEBUF)) || s->format->BitsPerPixel != 8 ||
         s->w != width || s->h != height || s->pitch < width ||
         window->Width != width || window->Height != height || window->RPort->BitMap->Depth != 8 )
    {
        return 0;
    }
    ULONG monitor = (GfxBase->DisplayFlags & PAL) ? PAL_MONITOR_ID : NTSC_MONITOR_ID;
    if ( (GetVPModeID( &window->WScreen->ViewPort ) & MONITOR_ID_MASK) != monitor )
    {
        puts( "FAIL monitor" );
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    SDL_PumpEvents( );
    printf( "AGA %dx%dx8 pitch=%u mode=%08lx\n", width, height, s->pitch,
            GetVPModeID( &window->WScreen->ViewPort ) );
    SDL_Color palette[2] = { { 255, 0, 0, 0 }, { 0, 255, 0, 0 } };
    ULONG rgb[6];
    if ( !SDL_SetColors( s, palette, 211, 2 ) )
    {
        return 0;
    }
    GetRGB32( window->WScreen->ViewPort.ColorMap, 211, 2, rgb );
    if ( (rgb[0]>>24) != 255 || rgb[1] || rgb[2] || rgb[3] || (rgb[4]>>24) != 255 || rgb[5] )
    {
        puts( "FAIL palette" );
        return 0;
    }
    puts( "palette verified" );
    if ( SDL_FillRect( s, NULL, 42 ) || SDL_Flip( s ) )
    {
        return 0;
    }
    for ( int y = 0; y < height; ++y )
    {
        Uint8 *row = (Uint8 *)s->pixels + y * s->pitch;
        for ( int x = 0; x < width; ++x )
        {
            row[x] = x + y * 13;
        }
    }
    puts( "full frame submitted" );
    SDL_Rect rects[] = { { -2, -1, 7, 3 }, { 7, 4, 259, 4 }, { width - 1, height - 1, 33, 2 },
                         { 30, 2, 2, 1 }, { 5, 5, 1, 4 } };
    SDL_UpdateRects( s, 5, rects );
    WaitBlit( );
    puts( "rectangles submitted" );
    for ( int y = 0; y < height; ++y )
    {
        if ( y > 8 && y < height - 2 )
        {
            continue;
        }
        for ( int x = 0; x < width; ++x )
        {
            int hit = (x < 5 && y < 2) || (x >= 7 && x < 266 && y >= 4 && y < 8) ||
                      (x == width - 1 && y == height - 1) || (x >= 30 && x < 32 && y == 2) ||
                      (x == 5 && y >= 5 && y <= 8);
            int expected = hit ? (x + y * 13) & 255 : 42;
            LONG pixel = ReadPixel( window->RPort, x, y );
            if ( pixel != expected )
            {
                printf( "FAIL pixel %d,%d expected=%d actual=%ld\n", x, y, expected, pixel );
                return 0;
            }
        }
    }
    puts( "pixels verified" );
    return 1;
}

// A direct bitmap write must never paint through a second Intuition window.
static int check_occlusion( struct GfxBase *GfxBase, struct IntuitionBase *IntuitionBase )
{
    SDL_Surface *s = SDL_GetVideoSurface( );
    struct Window *w = SDL_AmigaWindowAddr( );
    struct Window *cover = OpenWindowTags( NULL, WA_CustomScreen, (ULONG)w->WScreen,
        WA_Left, 32, WA_Top, 32, WA_Width, 96, WA_Height, 48,
        WA_Flags, WFLG_BORDERLESS, TAG_DONE );
    if ( !cover )
    {
        return 0;
    }
    SetRast( cover->RPort, 117 );
    WaitBlit( );
    int ok = !SDL_FillRect( s, NULL, 211 ) && !SDL_Flip( s );
    WaitBlit( );
    ok = ok && ReadPixel( cover->RPort, 16, 16 ) == 117 && ReadPixel( w->RPort, 8, 8 ) == 211;
    CloseWindow( cover );
    WaitBlit( );
    ok = ok && ReadPixel( w->RPort, 48, 48 ) == 211;
    if ( ok )
    {
        puts( "occlusion and backing store verified" );
    }
    return ok;
}

// Check adjacent pixels for all bit offsets and for complete or clipped spans.
static int check_spans( struct GfxBase *GfxBase )
{
    SDL_Surface *s = SDL_GetVideoSurface( );
    struct RastPort *rp = SDL_AmigaWindowAddr( )->RPort;
    if ( SDL_FillRect( s, NULL, 42 ) || SDL_Flip( s ) )
    {
        return 0;
    }
    SDL_Rect rects[36];
    for ( int y = 0; y < 36; ++y )
    {
        int left = y < 32 ? y : 0;
        int widths[] = { 1, 7, 32, 63, 64, 101, 160, 259 };
        int width = y < 32 ? widths[y%8] : (y == 32 ? 320 : y == 33 ? 32 : 64);
        rects[y] = (SDL_Rect){ left, y + 9, width, 1 };
        Uint8 *line = (Uint8 *)s->pixels + (y+9) * s->pitch;
        for ( int x = 0; x < s->w; ++x )
        {
            line[x] = x * 71 + y * 17;
        }
    }
    SDL_UpdateRects( s, 36, rects );
    WaitBlit( );
    for ( int y = 0; y < 36; ++y )
    {
        for ( int x = 0; x < s->w; ++x )
        {
            int hit = x >= rects[y].x && x < rects[y].x + rects[y].w;
            int expected = hit ? (x * 71 + y * 17) & 255 : 42;
            if ( ReadPixel( rp, x, y + 9 ) != expected )
            {
                printf( "FAIL span x=%d y=%d expected=%d\n", x, y, expected );
                return 0;
            }
        }
    }
    puts( "36 spans and untouched pixels verified" );
    return 1;
}

// Check tile batches, including a one-pixel gap and a gap between bands.
static int check_tiles( struct GfxBase *GfxBase )
{
    SDL_Surface *s = SDL_GetVideoSurface( );
    struct RastPort *rp = SDL_AmigaWindowAddr( )->RPort;
    SDL_Rect tiles[20];
    if ( SDL_FillRect( s, NULL, 42 ) || SDL_Flip( s ) || SDL_FillRect( s, NULL, 197 ) )
    {
        return 0;
    }
    for ( int i = 0; i < 20; ++i )
    {
        tiles[i] = (SDL_Rect){ 16 * (i%10) + (i%10 >= 5), 10 + (i/10) * 17, 16, 16 };
    }
    SDL_UpdateRects( s, 20, tiles );
    WaitBlit( );
    for ( int y = 9; y <= 43; ++y )
    {
        for ( int x = 0; x <= 161; ++x )
        {
            int hit = y >= 10 && y < 43 && y != 26 && x != 80 && x != 161;
            if ( ReadPixel( rp, x, y ) != (hit ? 197 : 42) )
            {
                printf( "FAIL tile x=%d y=%d\n", x, y );
                return 0;
            }
        }
    }
    puts( "PASS tiles and gaps" );
    return 1;
}

// Time contiguous bands, two smaller updates and a tiled strip.
static void measure_updates( struct GfxBase *GfxBase )
{
    SDL_Surface *s = SDL_GetVideoSurface( );
    SDL_Rect cases[] = { { 0, 0, 320, 200 }, { 0, 16, 320, 64 },
                         { 32, 32, 128, 64 }, { 7, 16, 259, 64 } };
    SDL_Rect tiles[20];
    for ( int i = 0; i < 20; ++i )
    {
        tiles[i] = (SDL_Rect){ 16 * i, 16, 16, 64 };
    }
    for ( int k = 0; k < 5; ++k )
    {
        int count = k == 4 ? 20 : 1;
        SDL_Rect *r = k == 4 ? tiles : &cases[k];
        SDL_UpdateRects( s, count, r );
        WaitBlit( );
        Uint32 start = SDL_GetTicks( );
        Uint32 elapsed;
        int n = 0;
        do
        {
            SDL_UpdateRects( s, count, r );
            WaitBlit( );
            ++n;
            elapsed = SDL_GetTicks( ) - start;
        }
        while ( elapsed < 200 );
        printf( "update x=%d w=%d h=%d calls=%d ms=%lu\n",
                r->x, r->w, r->h, n, (unsigned long)elapsed );
    }
}

// Verify both chunky histories and the native bitmap installed in the viewport.
static int check_pages( struct GfxBase *GfxBase, int width, int height )
{
    SDL_Surface *s = SDL_SetVideoMode( width, height, 8, SDL_FULLSCREEN | SDL_HWPALETTE | SDL_DOUBLEBUF );
    if ( !s || !(s->flags & SDL_DOUBLEBUF) || (s->flags & SDL_HWSURFACE) )
    {
        printf( "FAIL no double buffering %dx%d\n", width, height );
        return 0;
    }
    struct Screen *sc = SDL_AmigaWindowAddr( )->WScreen;
    struct BitMap *pages[2] = { sc->RastPort.BitMap, NULL };
    Uint32 start = SDL_GetTicks( );
    for ( int i = 0; i < 9; ++i )
    {
        if ( SDL_LockSurface( s ) )
        {
            return 0;
        }
        int prior = ((Uint8 *)s->pixels)[9 * s->pitch + 13];
        int locked = i || SDL_Flip( s ) < 0;
        SDL_UnlockSurface( s );
        SDL_ClearError( );
        if ( !locked || prior != (i < 2 ? 0 : i - 1) || SDL_FillRect( s, NULL, i + 1 ) ||
             ReadPixel( &sc->RastPort, 13, 9 ) != i || SDL_Flip( s ) ||
             sc->ViewPort.RasInfo->BitMap != sc->RastPort.BitMap ||
             ReadPixel( &sc->RastPort, 13, 9 ) != i + 1 ||
             ReadPixel( &sc->RastPort, width - 1, height - 1 ) != i + 1 )
        {
            printf( "FAIL page frame=%d prior=%d locked=%d\n", i, prior, locked );
            return 0;
        }
        if ( !i )
        {
            pages[1] = sc->RastPort.BitMap;
        }
        if ( pages[0] == pages[1] || pages[(i+1)&1] != sc->RastPort.BitMap )
        {
            puts( "FAIL page identity" );
            return 0;
        }
    }
    printf( "pages %dx%d 9 frames verified in %lu ms\n", width, height,
            (unsigned long)(SDL_GetTicks( )-start) );
    return 1;
}

// Refuse a flip under another window and resume with the same back page.
static int check_obscured_flip( struct GfxBase *GfxBase, struct IntuitionBase *IntuitionBase )
{
    SDL_Surface *s = SDL_GetVideoSurface( );
    struct Screen *sc = SDL_AmigaWindowAddr( )->WScreen;
    struct BitMap *front = sc->RastPort.BitMap;
    void *back = s->pixels;
    struct Window *cover = OpenWindowTags( NULL, WA_CustomScreen, (ULONG)sc,
        WA_Left, 32, WA_Top, 32, WA_Width, 96, WA_Height, 48,
        WA_Flags, WFLG_BORDERLESS, TAG_DONE );
    if ( !cover )
    {
        return 0;
    }
    SetRast( cover->RPort, 117 );
    WaitBlit( );
    int ok = !SDL_FillRect( s, NULL, 211 ) && SDL_Flip( s ) < 0 &&
             front == sc->RastPort.BitMap && back == s->pixels &&
             ReadPixel( cover->RPort, 16, 16 ) == 117;
    CloseWindow( cover );
    SDL_ClearError( );
    if ( !ok || SDL_Flip( s ) || sc->RastPort.BitMap == front || back == s->pixels ||
         ReadPixel( &sc->RastPort, 48, 48 ) != 211 )
    {
        puts( "FAIL obscured page" );
        return 0;
    }
    puts( "obscured flip refused and resumed" );
    return 1;
}

// Verify the selected driver, mode changes and shutdown on the target system.
int main( void )
{
    char driver[16];
    setvbuf( stdout, NULL, _IONBF, 0 );
    printf( "AttnFlags=%04x\n", SysBase->AttnFlags );
    struct GfxBase *gfx = (struct GfxBase *)OpenLibrary( "graphics.library", 40 );
    struct IntuitionBase *intuition = (struct IntuitionBase *)OpenLibrary( "intuition.library", 39 );
    int ok = gfx && intuition && SDL_Init( SDL_INIT_VIDEO ) == 0 &&
             SDL_VideoDriverName( driver, sizeof( driver ) ) && !strcmp( driver, "AGA" ) &&
             !SDL_VideoModeOK( 320, 200, 8, SDL_OPENGL | SDL_FULLSCREEN ) &&
             !SDL_VideoModeOK( 320, 200, 8, 0 ) &&
             check_mode( gfx, 320, 200 ) && check_mode( gfx, 319, 199 ) &&
             ((gfx->DisplayFlags & PAL) || check_mode( gfx, 640, 200 )) &&
             check_mode( gfx, 640, 400 ) && check_mode( gfx, 320, 200 ) &&
             check_spans( gfx ) && check_tiles( gfx ) && check_occlusion( gfx, intuition );
    if ( ok )
    {
        measure_updates( gfx );
        ok = check_pages( gfx, 320, 200 ) && check_obscured_flip( gfx, intuition ) &&
             check_mode( gfx, 320, 200 ) && check_pages( gfx, 640, 400 );
    }
    if ( !ok )
    {
        printf( "FAIL AGA %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( intuition )
    {
        CloseLibrary( (struct Library *)intuition );
    }
    if ( gfx )
    {
        CloseLibrary( (struct Library *)gfx );
    }
    if ( ok && !SDL_AmigaWindowAddr( ) )
    {
        puts( "PASS AGA" );
        return 0;
    }
    return 10;
}
