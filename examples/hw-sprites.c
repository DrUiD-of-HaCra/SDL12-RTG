/* Opaque hardware sprites and optional fullscreen page flipping. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>

enum { WIDTH = 320, HEIGHT = 256, SIDE = 28, FRAMES = 200 };

// Build a small two-colour pixel robot once in a bitmap matching the display.
static SDL_Surface *make_robot( SDL_Surface *screen, Uint32 background )
{
    const char *rows[] = {
        "...#....#...", "....#..#....", "...######...", ".##########.",
        ".##..##..##.", ".##..##..##.", ".##########.", "...######...",
        ".+.######.+.", ".+.++++++.+.", "...++..++...", "..+++..+++.."
    };
    SDL_PixelFormat *f = screen->format;
    SDL_Surface *tile = SDL_CreateRGBSurface( SDL_HWSURFACE, SIDE, SIDE, f->BitsPerPixel,
                                              f->Rmask, f->Gmask, f->Bmask, 0 );
    if ( !tile || SDL_FillRect( tile, NULL, background ) < 0 )
    {
        SDL_FreeSurface( tile );
        return NULL;
    }
    Uint32 gold = SDL_MapRGB( tile->format, 255, 197, 67 );
    Uint32 coral = SDL_MapRGB( tile->format, 254, 93, 92 );
    for ( int y = 0; y < 12; ++y )
    {
        for ( int x = 0; x < 12; ++x )
        {
            if ( rows[y][x] == '.' )
            {
                continue;
            }
            SDL_Rect block = { 2 + x * 2, 2 + y * 2, 2, 2 };
            if ( SDL_FillRect( tile, &block, rows[y][x] == '#' ? gold : coral ) < 0 )
            {
                SDL_FreeSurface( tile );
                return NULL;
            }
        }
    }
    return tile;
}

// Move the formation in a wave without retaining pointers into either display page.
static int draw( SDL_Surface *screen, SDL_Surface *tile, Uint32 background, int frame )
{
    if ( SDL_FillRect( screen, NULL, background ) < 0 )
    {
        return -1;
    }
    for ( int i = 0; i < 32; ++i )
    {
        int phase = (frame + i * 5) % 64;
        int offset = phase < 32 ? phase : 64 - phase;
        SDL_Rect dst = { 6 + (i%8) * 40, 2 + (i/8) * 64 + offset, SIDE, SIDE };
        if ( SDL_BlitSurface( tile, NULL, screen, &dst ) < 0 )
        {
            return -1;
        }
    }
    return SDL_Flip( screen );
}

// Redraw the full page before every flip. Single buffering uses the same loop.
static int animate( SDL_Surface *screen )
{
    Uint32 background = SDL_MapRGB( screen->format, 14, 23, 54 );
    SDL_Surface *tile = make_robot( screen, background );
    if ( !tile )
    {
        return -1;
    }
    int result = 0;
    for ( int frame = 0; frame < FRAMES; ++frame )
    {
        Uint32 start = SDL_GetTicks( );
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
            {
                goto done;
            }
        }
        if ( draw( screen, tile, background, frame ) < 0 )
        {
            result = -1;
            break;
        }
        if ( !frame )
        {
            printf( "Screen HW=%d tile HW=%d accelerated=%d double=%d\n",
                    !!(screen->flags & SDL_HWSURFACE), !!(tile->flags & SDL_HWSURFACE),
                    !!(tile->flags & SDL_HWACCEL), !!(screen->flags & SDL_DOUBLEBUF) );
        }
        Uint32 elapsed = SDL_GetTicks( ) - start;
        if ( elapsed < 20 )
        {
            SDL_Delay( 20 - elapsed );
        }
    }
done:
    SDL_FreeSurface( tile );
    return result;
}

// Run in a window by default, or use --full or --double on a private screen.
int main( int argc, char **argv )
{
    Uint32 flags = SDL_HWSURFACE;
    if ( argc > 1 )
    {
        if ( !strcmp( argv[1], "--double" ) )
        {
            flags |= SDL_FULLSCREEN | SDL_DOUBLEBUF;
        }
        else if ( !strcmp( argv[1], "--full" ) )
        {
            flags |= SDL_FULLSCREEN;
        }
        else
        {
            puts( "Usage: hw-sprites [--full | --double]" );
            return 10;
        }
    }
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 10;
    }
    SDL_WM_SetCaption( "RTG sprite wave", NULL );
    SDL_Surface *screen = SDL_SetVideoMode( WIDTH, HEIGHT, 32, flags );
    int result = screen ? animate( screen ) : -1;
    if ( result < 0 )
    {
        puts( SDL_GetError( ) );
    }
    SDL_Quit( );
    return result < 0 ? 10 : 0;
}
