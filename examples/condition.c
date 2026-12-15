/* SDL 1.2 condition variables on classic AmigaOS. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <stdio.h>

enum { WORKERS = 3 };
static const int numbers[WORKERS] = { 7, 9, 12 };

struct Batch
{
    SDL_mutex *lock;
    SDL_cond *work;
    SDL_cond *progress;
    int ready, available, next, finished, failed;
    int squares[WORKERS];
};

// Each worker waits for one job, takes it under the mutex and computes outside it.
static int worker( void *data )
{
    struct Batch *batch = data;
    if ( SDL_LockMutex( batch->lock ) < 0 )
    {
        return -1;
    }
    ++batch->ready;
    SDL_CondSignal( batch->progress );

    // A notification only means that the condition may have changed.
    while ( batch->next == batch->available && !batch->failed )
    {
        if ( SDL_CondWait( batch->work, batch->lock ) < 0 )
        {
            batch->failed = 1;
            SDL_CondSignal( batch->progress );
        }
    }
    if ( batch->failed )
    {
        SDL_UnlockMutex( batch->lock );
        return -1;
    }
    int job = batch->next++;
    SDL_UnlockMutex( batch->lock );

    int square = numbers[job] * numbers[job];

    SDL_LockMutex( batch->lock );
    batch->squares[job] = square;
    ++batch->finished;
    SDL_CondSignal( batch->progress );
    SDL_UnlockMutex( batch->lock );
    return 0;
}

// The caller holds the mutex. A timed wait returns with that mutex locked again.
static int wait_for( struct Batch *batch, int *counter, int target )
{
    while ( *counter < target && !batch->failed )
    {
        int result = SDL_CondWaitTimeout( batch->progress, batch->lock, 2000 );
        if ( result == SDL_MUTEX_TIMEDOUT && *counter < target )
        {
            puts( "No worker progress for two seconds" );
            return 0;
        }
        if ( result < 0 )
        {
            return 0;
        }
    }
    return !batch->failed;
}

// Publish one job first, then release the two remaining workers together.
static int run_batch( struct Batch *batch )
{
    SDL_Thread *threads[WORKERS];
    int count = 0;
    while ( count < WORKERS )
    {
        threads[count] = SDL_CreateThread( worker, batch );
        if ( !threads[count] )
        {
            break;
        }
        ++count;
    }

    SDL_LockMutex( batch->lock );
    int ok = count == WORKERS && wait_for( batch, &batch->ready, WORKERS );
    if ( ok )
    {
        batch->available = 1;
        SDL_CondSignal( batch->work );
        ok = wait_for( batch, &batch->finished, 1 );
    }
    if ( ok )
    {
        printf( "Signal completed %d job. 7 squared = %d\n", batch->finished, batch->squares[0] );
        batch->available = WORKERS;
        SDL_CondBroadcast( batch->work );
        ok = wait_for( batch, &batch->finished, WORKERS );
    }
    if ( !ok )
    {
        batch->failed = 1;
        SDL_CondBroadcast( batch->work );
    }
    SDL_UnlockMutex( batch->lock );

    for ( int i = 0; i < count; ++i )
    {
        int status = -1;
        SDL_WaitThread( threads[i], &status );
        ok = ok && status == 0;
    }
    if ( ok )
    {
        printf( "Broadcast completed the other two jobs. 9 squared = %d, 12 squared = %d\n",
                batch->squares[1], batch->squares[2] );
    }
    return ok && batch->squares[0] == 49 && batch->squares[1] == 81 && batch->squares[2] == 144;
}

// Keep the shared data and both conditions alive until every worker has exited.
int main( void )
{
    if ( SDL_Init( 0 ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 1;
    }
    struct Batch batch = { 0 };
    batch.lock = SDL_CreateMutex( );
    batch.work = SDL_CreateCond( );
    batch.progress = SDL_CreateCond( );
    int ok = batch.lock && batch.work && batch.progress && run_batch( &batch );
    if ( !ok )
    {
        printf( "Worker batch failed. %s\n", SDL_GetError( ) );
    }
    SDL_DestroyCond( batch.progress );
    SDL_DestroyCond( batch.work );
    SDL_DestroyMutex( batch.lock );
    SDL_Quit( );
    return ok ? 0 : 1;
}
