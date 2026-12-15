/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998, 1999, 2000, 2001, 2002  Sam Lantinga

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Library General Public
    License as published by the Free Software Foundation; either
    version 2 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Library General Public License for more details.

    You should have received a copy of the GNU Library General Public
    License along with this library; if not, write to the Free
    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA

    Sam Lantinga
    slouken@libsdl.org
*/

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_syscond.c,v 1.3 2003/09/07 17:09:24 gabry Exp $";
#endif

/* An implementation of condition variables using semaphores and mutexes */
/*
   This implementation borrows heavily from the BeOS condition variable
   implementation, written by Christopher Tate and Owen Smith.  Thanks!
 */

#include <stdio.h>
#include <stdlib.h>

#include "SDL_error.h"
#include "SDL_thread.h"

#include "SDL_systhread_c.h"
#include "SDL_wait.h"

struct SDL_cond
{
    struct SDL_WaitQueue queue;
};

// A condition has no stored count. Only current waiters can receive a signal.
SDL_cond *SDL_CreateCond( void )
{
    SDL_cond *cond = calloc( 1, sizeof( *cond ) );
    if ( !cond )
    {
        SDL_OutOfMemory( );
    }
    return cond;
}

// Release the queue after detaching the remaining waiters.
void SDL_DestroyCond( SDL_cond *cond )
{
    if ( cond )
    {
        Forbid( );
        SDL_AmigaWake( &cond->queue, 1, -1 );
        Permit( );
        free( cond );
    }
}

// Select the current waiters without blocking the signaling task.
static int notify( SDL_cond *cond, int all )
{
    if ( !cond )
    {
        SDL_SetError( "Passed a NULL condition variable" );
        return -1;
    }
    Forbid( );
    SDL_AmigaWake( &cond->queue, all, 0 );
    Permit( );
    return 0;
}

// Notify the first waiter.
int SDL_CondSignal( SDL_cond *cond )
{
    return notify( cond, 0 );
}

// Notify all waiters present at this point.
int SDL_CondBroadcast( SDL_cond *cond )
{
    return notify( cond, 1 );
}

// Atomically enqueue and unlock, then reacquire the mutex before returning.
int SDL_CondWaitTimeout( SDL_cond *cond, SDL_mutex *mutex, Uint32 ms )
{
    if ( !cond || !mutex )
    {
        SDL_SetError( "Missing condition variable or mutex" );
        return -1;
    }
    return SDL_AmigaWait( &cond->queue, NULL, mutex, ms );
}

// Wait without a deadline.
int SDL_CondWait( SDL_cond *cond, SDL_mutex *mutex )
{
    return SDL_CondWaitTimeout( cond, mutex, SDL_MUTEX_MAXWAIT );
}
