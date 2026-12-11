/* Interactive SDL 1.2 example for classic AmigaOS. LGPL-2.1-or-later.
 * Link with -lSDL for static or -lSDL12RTG for shared. */
#include <SDL/SDL.h>
#include <stdio.h>

// Print the Unicode code points of the UTF-8 word Lodz (with Polish letters).
static int show_conversion( void )
{
    const char utf8[] = "\xC5\x81\xC3\xB3" "d" "\xC5\xBA";
    Uint32 *text = SDL_iconv_utf8_ucs4( utf8 );
    if ( !text )
    {
        fputs( "UTF-8 conversion failed\n", stderr );
        return 0;
    }
    printf( "UTF-8 -> UCS-4:" );
    for ( const Uint32 *p = text; *p; ++p )
    {
        printf( " U+%04lX", (unsigned long)*p );
    }
    putchar( '\n' );
    fflush( stdout );
    SDL_free( text );
    return 1;
}

// Show the current grab mode in the title and background colour.
static int draw_window( SDL_Surface *screen )
{
    int grabbed = SDL_WM_GrabInput( SDL_GRAB_QUERY ) == SDL_GRAB_ON;
    SDL_WM_SetCaption( grabbed ? "Mysz w oknie | Klik: zwolnij | Esc: koniec"
                               : "Mysz wolna | Klik: przechwyc | Esc: koniec", NULL );
    Uint32 color = grabbed ? SDL_MapRGB( screen->format, 36, 140, 80 )
                           : SDL_MapRGB( screen->format, 45, 80, 148 );
    return SDL_FillRect( screen, NULL, color ) == 0 && SDL_Flip( screen ) == 0;
}

// Toggle confinement on a left click and leave the demo on Escape or window close.
static int run_window( void )
{
    SDL_Surface *screen = SDL_SetVideoMode( 400, 200, 16, SDL_SWSURFACE );
    if ( !screen || !draw_window( screen ) )
    {
        return 0;
    }
    SDL_Event event;
    while ( SDL_WaitEvent( &event ) )
    {
        if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
        {
            return 1;
        }
        if ( event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT )
        {
            SDL_GrabMode current = SDL_WM_GrabInput( SDL_GRAB_QUERY );
            SDL_GrabMode wanted = current == SDL_GRAB_ON ? SDL_GRAB_OFF : SDL_GRAB_ON;
            if ( SDL_WM_GrabInput( wanted ) != wanted )
            {
                return 0;
            }
        }
        else if ( event.type != SDL_VIDEOEXPOSE )
        {
            continue;
        }
        if ( !draw_window( screen ) )
        {
            return 0;
        }
    }
    return 0;
}

// Demonstrate string conversion in AmigaShell and pointer confinement on the desktop.
int main( void )
{
    if ( !show_conversion( ) )
    {
        return 1;
    }
    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 )
    {
        fprintf( stderr, "SDL_Init: %s\n", SDL_GetError( ) );
        return 1;
    }
    int ok = run_window( );
    if ( !ok )
    {
        fprintf( stderr, "SDL: %s\n", SDL_GetError( ) );
    }
    SDL_WM_GrabInput( SDL_GRAB_OFF );
    SDL_Quit( );
    return ok ? 0 : 1;
}
