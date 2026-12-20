/* Play raw 160x120 I420 frames or generate a moving colour pattern. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

enum { WIDTH = 160, HEIGHT = 120, FPS = 25 };

// Fill a locked IYUV overlay one row at a time, respecting each plane's pitch.
static int next_frame( SDL_Overlay *image, SDL_RWops *input, unsigned frame )
{
    const Uint8 bars[3][5] = {
        { 185, 140, 110, 75, 35 },
        { 45, 165, 80, 175, 128 },
        { 145, 55, 190, 110, 128 }
    };
    for ( int plane = 0; plane < 3; ++plane )
    {
        int step = plane ? 2 : 1;
        int width = WIDTH / step;
        for ( int y = 0; y < HEIGHT / step; ++y )
        {
            Uint8 *row = image->pixels[plane] + y * image->pitches[plane];
            if ( input )
            {
                int n = SDL_RWread( input, row, 1, width );
                if ( !n && !plane && !y )
                {
                    return 0;
                }
                if ( n != width )
                {
                    SDL_SetError( "Incomplete I420 frame" );
                    return -1;
                }
                continue;
            }
            for ( int x = 0; x < width; ++x )
            {
                int column = (x*step + frame*2) % WIDTH;
                row[x] = bars[plane][column / (WIDTH/5)];
                if ( !plane && (y + frame) % HEIGHT < 4 )
                {
                    row[x] = 220;
                }
            }
        }
    }
    return 1;
}

// Target 25 frames per second until EOF, Escape or window close.
static int play( SDL_Overlay *image, SDL_RWops *input )
{
    SDL_Rect dst = { 0, 0, WIDTH * 2, HEIGHT * 2 };
    Uint32 deadline = SDL_GetTicks( );
    unsigned frame = 0;
    while ( input || frame < FPS * 4 )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
            {
                return 0;
            }
        }
        if ( SDL_LockYUVOverlay( image ) < 0 )
        {
            return -1;
        }
        int status = next_frame( image, input, frame );
        SDL_UnlockYUVOverlay( image );
        if ( status < 0 )
        {
            return -1;
        }
        if ( !status )
        {
            if ( !frame )
            {
                SDL_SetError( "Empty I420 input" );
                return -1;
            }
            break;
        }
        if ( SDL_DisplayYUVOverlay( image, &dst ) < 0 )
        {
            return -1;
        }
        ++frame;
        deadline += 1000 / FPS;
        Sint32 wait = (Sint32)( deadline - SDL_GetTicks( ) );
        if ( wait > 0 )
        {
            SDL_Delay( wait );
        }
    }
    printf( "Displayed %u frames\n", frame );
    return 0;
}

// Open a software display and optionally read a headerless file in Y, U, V order.
int main( int argc, char **argv )
{
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 10;
    }
    SDL_RWops *input = argc > 1 ? SDL_RWFromFile( argv[1], "rb" ) : NULL;
    SDL_Overlay *image = NULL;
    int result = -1;
    if ( argc == 1 || input )
    {
        SDL_WM_SetCaption( "I420 playback", NULL );
        SDL_Surface *screen = SDL_SetVideoMode( WIDTH * 2, HEIGHT * 2, 32, SDL_SWSURFACE );
        if ( screen )
        {
            image = SDL_CreateYUVOverlay( WIDTH, HEIGHT, SDL_IYUV_OVERLAY, screen );
            if ( image )
            {
                result = play( image, input );
            }
        }
    }
    if ( result < 0 )
    {
        puts( SDL_GetError( ) );
    }
    SDL_FreeYUVOverlay( image );
    if ( input )
    {
        SDL_RWclose( input );
    }
    SDL_Quit( );
    return result < 0 ? 10 : 0;
}
