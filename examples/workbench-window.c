/* SDL12-RTG, LGPL-2.1-or-later. Run from AmigaShell to see key and IDCMP events. */
#include <SDL/SDL.h>
#include <SDL/SDL_syswm.h>
#include <stdio.h>

// Set a blue Workbench icon with a white centre.
static int set_icon( void )
{
    SDL_Surface *icon = SDL_CreateRGBSurface( 0, 24, 16, 32, 0xff0000, 0xff00, 0xff, 0 );
    if ( !icon )
    {
        return 0;
    }
    SDL_Rect centre = { 8, 4, 8, 8 };
    SDL_FillRect( icon, NULL, SDL_MapRGB( icon->format, 0, 0, 255 ) );
    SDL_FillRect( icon, &centre, SDL_MapRGB( icon->format, 255, 255, 255 ) );
    SDL_WM_SetIcon( icon, NULL );
    SDL_FreeSurface( icon );
    return 1;
}

// Query the live Intuition window again each time Workbench restores it.
static void print_window( void )
{
    SDL_SysWMinfo info;
    SDL_VERSION( &info.version );
    if ( SDL_GetWMInfo( &info ) == 1 )
    {
        printf( "Intuition window %p\n", (void *)info.data );
        fflush( stdout );
    }
}

// Print the translated keys and let Workbench restore the window from its icon.
int main( void )
{
    if ( SDL_Init( SDL_INIT_VIDEO ) < 0 || !set_icon( ) ||
         !SDL_SetVideoMode( 400, 160, 32, SDL_SWSURFACE ) )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        SDL_Quit( );
        return 1;
    }
    SDL_WM_SetCaption( "Type a key | I: iconify | Esc: quit", "SDL window" );
    print_window( );
    SDL_EnableUNICODE( 1 );
    SDL_EventState( SDL_SYSWMEVENT, SDL_ENABLE );
    SDL_Event event;
    int ok;
    while ( (ok = SDL_WaitEvent( &event )) )
    {
        if ( event.type == SDL_QUIT || (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) )
        {
            break;
        }
        if ( event.type == SDL_KEYDOWN )
        {
            printf( "%s  U+%04X\n", SDL_GetKeyName( event.key.keysym.sym ), (unsigned)event.key.keysym.unicode );
            if ( event.key.keysym.sym == SDLK_i && !SDL_WM_IconifyWindow( ) )
            {
                fprintf( stderr, "Could not iconify window: %s\n", SDL_GetError( ) );
            }
        }
        if ( event.type == SDL_SYSWMEVENT )
        {
            printf( "IDCMP class 0x%08lx\n", (unsigned long)event.syswm.msg->data );
        }
        if ( event.type == SDL_ACTIVEEVENT && event.active.gain && (event.active.state & SDL_APPACTIVE) )
        {
            print_window( );
        }
        fflush( stdout );
    }
    SDL_Quit( );
    return ok ? 0 : 1;
}
