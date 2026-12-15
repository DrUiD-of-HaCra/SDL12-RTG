/* Native SDL 1.2 worker, synchronization and timer checks. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <proto/exec.h>
#include <dos/dos.h>
#include <stdio.h>
#include <string.h>

struct Group
{
    SDL_sem *ready, *gate, *done;
    SDL_mutex *lock;
    SDL_cond *cond;
    volatile int interrupted;
    int permits;
};

// Report progress even if a later wait stalls.
static void report( const char *label )
{
    puts( label );
    fflush( stdout );
}

// Verify thread-local errors and the ID returned to the creator.
static int identify( void *data )
{
    Uint32 *id = data;
    *id = SDL_ThreadID( );
    SDL_SetError( "worker" );
    return *id == SDL_GetThreadID( NULL ) && !strcmp( SDL_GetError( ), "worker" ) ? 37 : -1;
}

// Wait from a different task than the one which created the worker.
static int join_other( void *data )
{
    int status = -1;
    SDL_WaitThread( data, &status );
    return status;
}

// Check repeated creation, completed handles, break signals and status propagation.
static int threads( void )
{
    Uint32 parent = SDL_ThreadID( );
    ULONG mask = SIGBREAKF_CTRL_E | SIGBREAKF_CTRL_F;
    ULONG old = SetSignal( mask, mask );
    SDL_SetError( "parent" );
    const char *parent_error = SDL_GetError( );
    int ok = 1;
    for ( int i = 0; i < 12 && ok; ++i )
    {
        Uint32 id = 0;
        SDL_Thread *worker = SDL_CreateThread( identify, &id );
        if ( !worker )
        {
            ok = 0;
            break;
        }
        Uint32 expected = SDL_GetThreadID( worker );
        int status = -1;
        if ( i == 0 )
        {
            SDL_Thread *joiner = SDL_CreateThread( join_other, worker );
            if ( !joiner )
            {
                SDL_WaitThread( worker, NULL );
                ok = 0;
                break;
            }
            worker = joiner;
        }
        SDL_WaitThread( worker, &status );
        ok = id && id != parent && id == expected && status == 37 &&
             !strcmp( parent_error, "parent" ) && !strcmp( SDL_GetError( ), "parent" );
    }
    ULONG pending = SetSignal( old, mask );
    Uint32 id = 0;
    SDL_Thread *finished = SDL_CreateThread( identify, &id );
    SDL_Delay( 20 );
    SDL_KillThread( finished );
    ok = ok && id != 0;
    return ok && (pending & mask) == mask && !SDL_CreateThread( NULL, NULL );
}

// Wait for exactly one reserved count, or acknowledge a cooperative break.
static int wait_gate( void *data )
{
    struct Group *g = data;
    SDL_SemPost( g->ready );
    int result = SDL_SemWaitTimeout( g->gate, 1500 );
    if ( result == -1 )
    {
        g->interrupted = 1;
    }
    return result;
}

// Hold off scheduling until two posts have selected their respective waiters.
static int semaphores( struct Group *g )
{
    if ( SDL_SemTryWait( g->gate ) != SDL_MUTEX_TIMEDOUT ||
         SDL_SemWaitTimeout( g->gate, 0 ) != SDL_MUTEX_TIMEDOUT )
    {
        return 0;
    }
    Uint32 start = SDL_GetTicks( );
    if ( SDL_SemWaitTimeout( g->gate, 30 ) != SDL_MUTEX_TIMEDOUT || SDL_GetTicks( ) - start < 29 )
    {
        return 0;
    }
    SDL_Thread *a = SDL_CreateThread( wait_gate, g );
    SDL_Thread *b = SDL_CreateThread( wait_gate, g );
    int ok = a && b && !SDL_SemWaitTimeout( g->ready, 1000 ) && !SDL_SemWaitTimeout( g->ready, 1000 );
    SDL_Delay( 20 );
    Forbid( );
    SDL_SemPost( g->gate );
    SDL_SemPost( g->gate );
    Permit( );
    int first = -1;
    int second = -1;
    SDL_WaitThread( a, &first );
    SDL_WaitThread( b, &second );
    if ( !ok || first || second || SDL_SemValue( g->gate ) )
    {
        return 0;
    }
    a = SDL_CreateThread( wait_gate, g );
    ok = a && !SDL_SemWaitTimeout( g->ready, 1000 );
    SDL_KillThread( a );
    return ok && g->interrupted && !SDL_SemPost( g->gate ) && !SDL_SemWait( g->gate );
}

// Test owner checks and wait for permission under the caller's mutex.
static int await_condition( void *data )
{
    struct Group *g = data;
    if ( SDL_UnlockMutex( g->lock ) != -1 || SDL_LockMutex( g->lock ) < 0 )
    {
        return -1;
    }
    SDL_SemPost( g->ready );
    int result = 0;
    while ( !g->permits && !result )
    {
        result = SDL_CondWaitTimeout( g->cond, g->lock, 1500 );
    }
    if ( !result )
    {
        --g->permits;
    }
    if ( SDL_UnlockMutex( g->lock ) < 0 )
    {
        result = -1;
    }
    SDL_SemPost( g->done );
    return result;
}

// Verify recursive locks, timeout relocking, one notification and broadcast.
static int conditions( struct Group *g )
{
    if ( SDL_LockMutex( g->lock ) || SDL_LockMutex( g->lock ) || SDL_UnlockMutex( g->lock ) ||
         SDL_CondSignal( g->cond ) || SDL_CondWaitTimeout( g->cond, g->lock, 20 ) != SDL_MUTEX_TIMEDOUT ||
         SDL_UnlockMutex( g->lock ) || SDL_UnlockMutex( g->lock ) != -1 )
    {
        return 0;
    }
    SDL_Thread *workers[3];
    int ok = 1;
    for ( int i = 0; i < 3; ++i )
    {
        workers[i] = SDL_CreateThread( await_condition, g );
        ok = ok && workers[i] && !SDL_SemWaitTimeout( g->ready, 1000 );
    }
    SDL_LockMutex( g->lock );
    g->permits = 1;
    SDL_CondSignal( g->cond );
    SDL_UnlockMutex( g->lock );
    ok = ok && !SDL_SemWaitTimeout( g->done, 1000 ) && SDL_SemTryWait( g->done ) == SDL_MUTEX_TIMEDOUT;
    SDL_LockMutex( g->lock );
    g->permits = 2;
    SDL_CondBroadcast( g->cond );
    SDL_UnlockMutex( g->lock );
    for ( int i = 0; i < 3; ++i )
    {
        int status = -1;
        SDL_WaitThread( workers[i], &status );
        ok = ok && !status;
    }
    return ok && !g->permits && SDL_SemValue( g->done ) == 2;
}

struct Clock
{
    volatile int calls, extra, cancelled;
    Uint32 first, second, interval;
};

static volatile int legacy_calls;

// Stop an old-style timer after one call.
static Uint32 legacy( Uint32 ms )
{
    ++legacy_calls;
    return 0;
}

// Confirm that adding a timer from a callback does not discard its return value.
static Uint32 extra_alarm( Uint32 ms, void *data )
{
    struct Clock *clock = data;
    ++clock->extra;
    return 0;
}

// Change the interval while also modifying the timer list.
static Uint32 periodic( Uint32 ms, void *data )
{
    struct Clock *clock = data;
    ++clock->calls;
    if ( clock->calls == 1 )
    {
        clock->first = SDL_GetTicks( );
        SDL_AddTimer( 15, extra_alarm, data );
        return 35;
    }
    clock->second = SDL_GetTicks( );
    clock->interval = ms;
    return 0;
}

// This callback must never run after its timer has been removed.
static Uint32 cancelled( Uint32 ms, void *data )
{
    struct Clock *clock = data;
    ++clock->cancelled;
    return 0;
}

// Pause a running callback so the main task can remove it and insert a replacement.
static Uint32 pause_alarm( Uint32 ms, void *data )
{
    struct Group *g = data;
    SDL_SemPost( g->ready );
    SDL_SemWaitTimeout( g->gate, 1000 );
    SDL_SemPost( g->done );
    return 0;
}

// Check the callback return path when its original timer no longer exists.
static int remove_running( struct Group *g )
{
    struct Clock clock = { 0 };
    SDL_TimerID id = SDL_AddTimer( 10, pause_alarm, g );
    int ok = id && !SDL_SemWaitTimeout( g->ready, 1000 ) && SDL_RemoveTimer( id ) &&
             SDL_AddTimer( 10, extra_alarm, &clock );
    SDL_SemPost( g->gate );
    ok = ok && !SDL_SemWaitTimeout( g->done, 1000 );
    SDL_Delay( 100 );
    SDL_QuitSubSystem( SDL_INIT_TIMER );
    return ok && clock.extra == 1 && !SDL_InitSubSystem( SDL_INIT_TIMER );
}

// Exercise interval rounding, cancellation, callback mutation and reinitialization.
static int timers( void )
{
    struct Clock clock = { 0 };
    Uint32 start = SDL_GetTicks( );
    SDL_TimerID removed = SDL_AddTimer( 100, cancelled, &clock );
    int ok = removed && SDL_RemoveTimer( removed ) && !SDL_RemoveTimer( removed ) &&
             !SDL_AddTimer( 0, periodic, &clock ) && !SDL_AddTimer( 10, NULL, NULL ) &&
             SDL_AddTimer( 25, periodic, &clock );
    SDL_Delay( 200 );
    SDL_QuitSubSystem( SDL_INIT_TIMER );
    printf( "timers calls=%d extra=%d cancelled=%d first=%lu gap=%lu interval=%lu\n",
            clock.calls, clock.extra, clock.cancelled, (unsigned long)(clock.first - start),
            (unsigned long)(clock.second - clock.first), (unsigned long)clock.interval );
    if ( !ok || clock.calls != 2 || clock.extra != 1 || clock.cancelled ||
         clock.first - start < 30 || clock.interval != 40 || clock.second - clock.first < 30 ||
         SDL_InitSubSystem( SDL_INIT_TIMER ) || SDL_SetTimer( 10, legacy ) )
    {
        return 0;
    }
    SDL_Delay( 80 );
    return !SDL_SetTimer( 0, NULL ) && legacy_calls == 1;
}

// The timer worker must survive a separate shutdown of the SDL event thread.
static int restart( void )
{
    ULONG signals = FindTask( NULL )->tc_SigAlloc;
    for ( int i = 0; i < 3; ++i )
    {
        int flags = SDL_INIT_TIMER;
        if ( i == 0 )
        {
            flags |= SDL_INIT_VIDEO | SDL_INIT_EVENTTHREAD;
        }
        if ( SDL_Init( flags ) < 0 || SDL_GetTicks( ) > 1000 )
        {
            SDL_Quit( );
            return 0;
        }
        SDL_QuitSubSystem( SDL_INIT_VIDEO );
        legacy_calls = 0;
        int ok = !SDL_SetTimer( 20, legacy );
        SDL_Delay( 100 );
        SDL_Quit( );
        if ( !ok || legacy_calls != 1 || FindTask( NULL )->tc_SigAlloc != signals )
        {
            printf( "restart=%d callbacks=%d signals=%08lx expected=%08lx\n",
                    i, legacy_calls, FindTask( NULL )->tc_SigAlloc, signals );
            return 0;
        }
    }
    return 1;
}

// Run the same public API checks with both library builds.
int main( void )
{
    report( "START threads and timers" );
    ULONG signals = FindTask( NULL )->tc_SigAlloc;
    if ( SDL_Init( SDL_INIT_TIMER ) < 0 )
    {
        report( "FAIL timer startup" );
        return 1;
    }
    struct Group g = { 0 };
    g.ready = SDL_CreateSemaphore( 0 );
    g.gate = SDL_CreateSemaphore( 0 );
    g.done = SDL_CreateSemaphore( 0 );
    g.lock = SDL_CreateMutex( );
    g.cond = SDL_CreateCond( );
    int ok = g.ready && g.gate && g.done && g.lock && g.cond && threads( );
    report( ok ? "PASS thread IDs, joins, signals and errors" : "FAIL threads" );
    ok = ok && semaphores( &g );
    report( ok ? "PASS semaphore, timeout and break" : "FAIL semaphore" );
    ok = ok && conditions( &g );
    report( ok ? "PASS mutex, condition signal and broadcast" : "FAIL condition" );
    ok = ok && !SDL_SemTryWait( g.done ) && !SDL_SemTryWait( g.done ) && remove_running( &g );
    report( ok ? "PASS remove running timer and replace" : "FAIL remove running timer" );
    SDL_DestroyCond( g.cond );
    SDL_DestroyMutex( g.lock );
    SDL_DestroySemaphore( g.done );
    SDL_DestroySemaphore( g.gate );
    SDL_DestroySemaphore( g.ready );
    ok = ok && timers( );
    SDL_Quit( );
    report( ok ? "PASS multiple timers and interval changes" : "FAIL timer checks" );
    ok = ok && FindTask( NULL )->tc_SigAlloc == signals && restart( );
    report( ok ? "PASS event shutdown, timer restart and signal balance" : "FAIL restart" );
    report( ok ? "PASS threads and timers" : "FAIL threads and timers" );
    return ok ? 0 : 1;
}
