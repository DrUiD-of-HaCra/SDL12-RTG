#include <SDL/SDL.h>
#include "video/SDL_sysvideo.h"
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/cybergraphics.h>
#include <intuition/screens.h>
#include <intuition/intuition.h>
#include <stdio.h>

static SDL_Surface *(*open_mode)( SDL_VideoDevice *, SDL_Surface *, int, int, int, Uint32 );
static int (*swap_buffers)( SDL_VideoDevice *, SDL_Surface * );
static int swaps;

// Ask CGX for Intuition screen buffers after the classic public mode filter.
static SDL_Surface *open_buffers( SDL_VideoDevice *device, SDL_Surface *surface, int w, int h, int bpp, Uint32 flags )
{
    return open_mode( device, surface, w, h, 32, flags | SDL_HWSURFACE | SDL_DOUBLEBUF );
}

// Verify the surface passed to the actual CGX flip entry point.
static int count_swap( SDL_VideoDevice *device, SDL_Surface *surface )
{
    if ( surface != device->screen )
    {
        return -1;
    }
    ++swaps;
    return swap_buffers( device, surface );
}

// Exercise the real RTG page swap and read the bitmap selected for display.
int main( void )
{
    setvbuf( stdout, NULL, _IONBF, 0 );
    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 )
    {
        return 20;
    }
    open_mode = current_video->SetVideoMode;
    current_video->SetVideoMode = open_buffers;
    puts( "Requesting two actual screen buffers from CGX" );
    SDL_Surface *app = SDL_SetVideoMode( 640, 480, 8, SDL_FULLSCREEN | SDL_HWSURFACE | SDL_DOUBLEBUF );
    current_video->SetVideoMode = open_mode;
    if ( !app || !(SDL_VideoSurface->flags & SDL_DOUBLEBUF) || app != SDL_ShadowSurface )
    {
        printf( "FAIL mode: %s\n", SDL_GetError( ) );
        return 20;
    }
    struct Library *CyberGfxBase = OpenLibrary( "cybergraphics.library", 0 );
    struct GfxBase *GfxBase = (struct GfxBase *)OpenLibrary( "graphics.library", 0 );
    struct Window *window = SDL_AmigaWindowAddr( );
    SDL_Color palette[2] = { { 220, 48, 12, 0 }, { 19, 62, 237, 0 } };
    SDL_SetColors( app, palette, 0, 2 );
    swap_buffers = current_video->FlipHWSurface;
    current_video->FlipHWSurface = count_swap;
    struct BitMap *previous = NULL;
    int ok = 1;
    for ( int i = 0; i < 4; ++i )
    {
        int index = i & 1;
        if ( SDL_FillRect( app, NULL, index ) < 0 || SDL_Flip( app ) < 0 )
        {
            return 20;
        }
        WaitTOF( );
        struct RastPort raster = window->WScreen->RastPort;
        raster.BitMap = window->WScreen->ViewPort.RasInfo->BitMap;
        raster.Layer = NULL;
        ULONG rgb = ReadRGBPixel( &raster, 16, 16 ) & 0xffffff;
        ULONG expected = index ? 0x133eed : 0xdc300c;
        printf( "frame=%d bitmap=%p RGB=%06lx expected=%06lx swaps=%d\n", i, raster.BitMap, rgb, expected, swaps );
        ok &= rgb == expected && previous != raster.BitMap && swaps == i + 1;
        previous = raster.BitMap;
    }
    current_video->FlipHWSurface = swap_buffers;
    SDL_Quit( );
    CloseLibrary( CyberGfxBase );
    CloseLibrary( (struct Library *)GfxBase );
    puts( ok ? "PASS CGX double buffering" : "FAIL CGX double buffering" );
    return ok ? 0 : 20;
}
