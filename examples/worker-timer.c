/* SDL 1.2 timer and worker example for AmigaShell. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

// Keep the timer callback short. Each tick gives the worker one unit of work.
static Uint32 tick( Uint32 interval, void *data )
{
    SDL_SemPost( data );
    return interval;
}

// Stop after five ticks or report a missing timer to the main task.
static int worker( void *data )
{
    for ( int i = 0; i < 5; ++i )
    {
        if ( SDL_SemWaitTimeout( data, 1000 ) != 0 )
        {
            return -1;
        }
    }
    return 5;
}

// Join the worker and stop the timer before freeing the shared semaphore.
int main( void )
{
    if ( SDL_Init( SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 1;
    }
    int result = -1;
    SDL_sem *ticks = SDL_CreateSemaphore( 0 );
    SDL_TimerID timer = ticks ? SDL_AddTimer( 100, tick, ticks ) : NULL;
    SDL_Thread *thread = timer ? SDL_CreateThread( worker, ticks ) : NULL;
    if ( thread )
    {
        SDL_WaitThread( thread, &result );
        printf( "Worker returned %d after %lu ms\n", result, (unsigned long)SDL_GetTicks( ) );
    }
    else
    {
        puts( SDL_GetError( ) );
    }
    if ( timer )
    {
        SDL_RemoveTimer( timer );
    }
    SDL_QuitSubSystem( SDL_INIT_TIMER );
    SDL_DestroySemaphore( ticks );
    SDL_Quit( );
    return result == 5 ? 0 : 1;
}
