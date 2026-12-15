/* Private Exec wait queues shared by conditions and semaphores. LGPL-2.1-or-later. */
#ifndef SDL_AMIGA_WAIT_H
#define SDL_AMIGA_WAIT_H

#include "SDL_thread.h"

struct SDL_WaitQueue
{
    struct SDL_Waiter *first;
    struct SDL_Waiter *last;
};

// Wait for a reserved semaphore count or a condition notification.
int SDL_AmigaWait( struct SDL_WaitQueue *queue, Uint32 *count, SDL_mutex *mutex, Uint32 timeout );

// Detach and notify one or all waiters while task switching is forbidden.
int SDL_AmigaWake( struct SDL_WaitQueue *queue, int all, int result );

#endif
