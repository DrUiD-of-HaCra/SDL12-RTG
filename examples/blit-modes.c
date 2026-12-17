/* Palette expansion, colour key and two ways to blend a sprite.
 * SDL12-RTG, classic AmigaOS. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Draw a two-colour indexed background and expand it to RGBX.
static int background( SDL_Surface *frame )
{
    SDL_Color colors[2] = { { 27, 44, 75, 0 }, { 71, 107, 145, 0 } };
    SDL_Surface *tiles = SDL_CreateRGBSurface( SDL_SWSURFACE, frame->w, frame->h, 8, 0, 0, 0, 0 );
    if ( !tiles )
    {
        return -1;
    }
    for ( int y = 0; y < tiles->h; ++y )
    {
        Uint8 *row = (Uint8 *)tiles->pixels + y * tiles->pitch;
        for ( int x = 0; x < tiles->w; ++x )
        {
            row[x] = ((x/10)^(y/10)) & 1;
        }
    }
    int result = SDL_SetColors( tiles, colors, 0, 2 ) ? SDL_BlitSurface( tiles, NULL, frame, NULL ) : -1;
    SDL_FreeSurface( tiles );
    return result;
}

// Make an XRGB disc on black or an ARGB disc with a horizontal fade.
static SDL_Surface *disc( int fade )
{
    SDL_Surface *s = SDL_CreateRGBSurface( SDL_SWSURFACE, 80, 80, 32, 0xff0000, 0xff00, 0xff,
                                           fade ? 0xff000000 : 0 );
    if ( !s )
    {
        return NULL;
    }
    for ( int y = 0; y < s->h; ++y )
    {
        Uint32 *row = (Uint32 *)((Uint8 *)s->pixels + y * s->pitch);
        for ( int x = 0; x < s->w; ++x )
        {
            int dx = 2 * x - 79;
            int dy = 2 * y - 79;
            Uint8 a = fade ? 255 * x / 79 : 255;
            row[x] = dx * dx + dy * dy < 79 * 79 ? SDL_MapRGBA( s->format, 255, 190, 62, a ) : 0;
        }
    }
    return s;
}

// Reuse the keyed sprite at half opacity, then draw the ARGB sprite.
static int draw( SDL_Surface *screen )
{
    SDL_Surface *frame = SDL_CreateRGBSurface( SDL_SWSURFACE, 320, 200, 32, 0xff000000, 0xff0000, 0xff00, 0 );
    SDL_Surface *keyed = disc( 0 );
    SDL_Surface *faded = disc( 1 );
    SDL_Rect left = { 20, 60, 0, 0 }, middle = { 120, 60, 0, 0 }, right = { 220, 60, 0, 0 };
    int ok = frame && keyed && faded && !background( frame ) &&
             !SDL_SetColorKey( keyed, SDL_SRCCOLORKEY, 0 ) &&
             !SDL_BlitSurface( keyed, NULL, frame, &left ) &&
             !SDL_SetAlpha( keyed, SDL_SRCALPHA, 128 ) &&
             !SDL_BlitSurface( keyed, NULL, frame, &middle ) &&
             !SDL_BlitSurface( faded, NULL, frame, &right ) &&
             !SDL_BlitSurface( frame, NULL, screen, NULL ) && !SDL_Flip( screen );
    SDL_FreeSurface( faded );
    SDL_FreeSurface( keyed );
    SDL_FreeSurface( frame );
    return ok;
}

// Display the three discs for four seconds or until the user exits.
int main( int argc, char **argv )
{
    (void)argc;
    (void)argv;
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 10;
    }
    SDL_WM_SetCaption( "Colour key  |  Alpha 128  |  Pixel alpha", NULL );
    SDL_Surface *screen = SDL_SetVideoMode( 320, 200, 32, SDL_SWSURFACE );
    if ( !screen || !draw( screen ) )
    {
        puts( SDL_GetError( ) );
        SDL_Quit( );
        return 10;
    }
    puts( "Left to right: colour key, colour key with alpha 128, per-pixel alpha." );
    Uint32 start = SDL_GetTicks( );
    while ( SDL_GetTicks( ) - start < 4000 )
    {
        SDL_Event event;
        while ( SDL_PollEvent( &event ) )
        {
            if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
            {
                SDL_Quit( );
                return 0;
            }
        }
        SDL_Delay( 20 );
    }
    SDL_Quit( );
    return 0;
}
