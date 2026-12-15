/* Private DOS process state, owned by SDL until join. LGPL-2.1-or-later. */
#ifndef SDL_AMIGATHREAD_H
#define SDL_AMIGATHREAD_H

typedef struct thread_args
{
    SDL_Thread info;
    int (*func)( void * );
    void *data;
    struct Task *wait;
    ULONG start_mask;
    struct Task *joiner;
    ULONG join_mask;
    volatile int finished;
    struct thread_args *next;
#ifdef SHARED_LIB
    APTR LibBase;
#endif
} thread_args;

#endif
