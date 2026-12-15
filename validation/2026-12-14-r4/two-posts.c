/* Two posts before the next task switch. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <stdio.h>

struct Gate
{
    SDL_sem *ready;
    SDL_sem *gate;
};

// Use a timeout so the older library can finish even after a lost wakeup.
static int worker( void *data )
{
    struct Gate *g = data;
    SDL_SemPost( g->ready );
    return SDL_SemWaitTimeout( g->gate, 500 );
}

// Print the observed result so the host can check both historical and new behaviour.
int main( void )
{
    if ( SDL_Init( 0 ) )
    {
        return 20;
    }
    struct Gate g = { SDL_CreateSemaphore( 0 ), SDL_CreateSemaphore( 0 ) };
    if ( !g.ready || !g.gate )
    {
        return 20;
    }
    SDL_Thread *a = SDL_CreateThread( worker, &g );
    SDL_Thread *b = SDL_CreateThread( worker, &g );
    int ok = a && b && !SDL_SemWaitTimeout( g.ready, 1000 ) && !SDL_SemWaitTimeout( g.ready, 1000 );
    SDL_Delay( 40 );
    Forbid( );
    SDL_SemPost( g.gate );
    SDL_SemPost( g.gate );
    Permit( );
    int first = -1;
    int second = -1;
    SDL_WaitThread( a, &first );
    SDL_WaitThread( b, &second );
    printf( "waits=%d,%d count=%lu\n", first, second, (unsigned long)SDL_SemValue( g.gate ) );
    SDL_DestroySemaphore( g.ready );
    SDL_DestroySemaphore( g.gate );
    SDL_Quit( );
    return ok ? 0 : 20;
}
