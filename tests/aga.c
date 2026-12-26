/* AGA screen and palette readback on AmigaOS 3.1. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <graphics/gfxbase.h>
#include <intuition/screens.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <stdio.h>
#include <string.h>

// Check all planes, two clipped updates, a one-pixel tail and unreported changes.
static int check_mode( struct GfxBase *GfxBase, int width, int height )
{
    Uint32 flags = SDL_FULLSCREEN | SDL_HWPALETTE | SDL_DOUBLEBUF;
    SDL_Surface *s = SDL_SetVideoMode( width, height, 8, flags );
    struct Window *window = SDL_AmigaWindowAddr( );
    if ( !s || !window || !(s->flags & SDL_FULLSCREEN) || !(s->flags & SDL_HWPALETTE) ||
         (s->flags & (SDL_HWSURFACE | SDL_DOUBLEBUF)) || s->format->BitsPerPixel != 8 ||
         s->w != width || s->h != height || s->pitch < width ||
         window->Width != width || window->Height != height || window->RPort->BitMap->Depth != 8 )
    {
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
             check_mode( gfx, 640, 400 ) && check_mode( gfx, 320, 200 ) &&
             check_occlusion( gfx, intuition );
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
