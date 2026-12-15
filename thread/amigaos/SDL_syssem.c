/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998, 1999, 2000, 2001, 2002  Sam Lantinga
    Copyright (C) 2004  Harry Sintonen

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

    Harry Sintonen
    sintonen@iki.fi

		20040824	Non-polling SDL_SemWaitTimeout
				Optimized

		20040822	Reimplementation. Improvements:
				- initial_value != 1 works properly
				- wait can be aborted via CTRL-C
				- doesn't nest per task

		20040513	SDL_SemTryWait() function return value fixed

		20040510	ObtainSemaphore inserted in SDL_SemWaitTimeout

		20040504	Debug lines added
				WarpOS code removed

*/
#include <SDL_config.h>

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_syssem.c,v 1.2 2007/01/13 11:04:43 itix Exp $";
#endif

#include <stdlib.h> /* for malloc/free */

#ifndef NO_AMIGADEBUG
#define NO_AMIGADEBUG
#endif
#ifdef MORPHOS
#include <ppcinline/exec.h>
#else

#include <inline/exec.h>
#include <proto/dos.h>
#include <inline/dos.h>

#endif

#include "SDL_error.h"
#include "SDL_thread.h"
#include "SDL_systhread_c.h"
//#include "SDL_systimer.h"

//#include <exec/semaphores.h>
#include <devices/timer.h>
//#include <dos/dos.h>


#include "SDL_wait.h"

// Allocate a timer request and a reply port owned by the waiting task.
extern struct timerequest *create_timer( ULONG unit );

// Release an idle request and the associated port.
extern void delete_timer( struct timerequest *request );

struct SDL_semaphore
{
    struct SDL_WaitQueue queue;
    Uint32 value;
};

struct SDL_Waiter
{
    struct SDL_Waiter *next, *prev;
    struct Task *task;
    ULONG mask;
    volatile int result;
};

// Unlink a stack entry under Forbid before waking its owner.
static void detach( struct SDL_WaitQueue *queue, struct SDL_Waiter *entry )
{
    if ( entry->prev )
    {
        entry->prev->next = entry->next;
    }
    else
    {
        queue->first = entry->next;
    }
    if ( entry->next )
    {
        entry->next->prev = entry->prev;
    }
    else
    {
        queue->last = entry->prev;
    }
}

// Reserve a post for each selected waiter even if it cannot run immediately.
int SDL_AmigaWake( struct SDL_WaitQueue *queue, int all, int result )
{
    int woke = 0;
    while ( queue->first )
    {
        struct SDL_Waiter *entry = queue->first;
        detach( queue, entry );
        entry->result = result;
        Signal( entry->task, entry->mask );
        woke = 1;
        if ( !all )
        {
            break;
        }
    }
    return woke;
}

// Publish a waiter before dropping the condition mutex. Only the task that
// detaches the entry decides the result of a simultaneous wake and timeout.
int SDL_AmigaWait( struct SDL_WaitQueue *queue, Uint32 *count, SDL_mutex *mutex, Uint32 timeout )
{
    struct SDL_Waiter entry = { 0 };
    struct timerequest *timer = NULL;
    ULONG timer_mask = 0;
    LONG bit = AllocSignal( -1 );
    if ( bit < 0 )
    {
        SDL_SetError( "No free Exec signal for SDL wait" );
        return -1;
    }
    if ( timeout && timeout != SDL_MUTEX_MAXWAIT )
    {
        timer = create_timer( UNIT_MICROHZ );
        if ( !timer )
        {
            FreeSignal( bit );
            SDL_SetError( "Cannot open timer.device for SDL wait" );
            return -1;
        }
        timer_mask = 1UL << timer->tr_node.io_Message.mn_ReplyPort->mp_SigBit;
        timer->tr_node.io_Command = TR_ADDREQUEST;
        timer->tr_time.tv_secs = timeout / 1000;
        timer->tr_time.tv_micro = (timeout % 1000) * 1000;
        SendIO( (struct IORequest *)timer );
    }
    entry.task = FindTask( NULL );
    entry.mask = 1UL << bit;
    entry.result = SDL_MUTEX_TIMEDOUT;
    Forbid( );
    if ( count && *count )
    {
        --*count;
        entry.result = 0;
    }
    else
    {
        entry.prev = queue->last;
        if ( queue->last )
        {
            queue->last->next = &entry;
        }
        else
        {
            queue->first = &entry;
        }
        queue->last = &entry;
        if ( mutex && SDL_UnlockMutex( mutex ) < 0 )
        {
            detach( queue, &entry );
            entry.result = -1;
            mutex = NULL;
        }
    }
    Permit( );

    if ( entry.result == SDL_MUTEX_TIMEDOUT )
    {
        ULONG signals = timeout ? Wait( entry.mask | timer_mask | SIGBREAKF_CTRL_C ) : 0;
        Forbid( );
        if ( entry.result == SDL_MUTEX_TIMEDOUT )
        {
            detach( queue, &entry );
            if ( signals & SIGBREAKF_CTRL_C )
            {
                entry.result = -1;
            }
        }
        Permit( );
    }
    if ( timer )
    {
        struct IORequest *io = (struct IORequest *)timer;
        if ( !CheckIO( io ) )
        {
            AbortIO( io );
        }
        WaitIO( io );
        delete_timer( timer );
    }
    FreeSignal( bit );
    if ( mutex && SDL_LockMutex( mutex ) < 0 )
    {
        return -1;
    }
    return entry.result;
}

// Initialize a counting semaphore without reserving any Exec signals.
SDL_sem *SDL_CreateSemaphore( Uint32 initial_value )
{
    SDL_sem *sem = calloc( 1, sizeof( *sem ) );
    if ( !sem )
    {
        SDL_OutOfMemory( );
        return NULL;
    }
    sem->value = initial_value;
    return sem;
}

// Detach all waiting tasks before freeing the queue.
void SDL_DestroySemaphore( SDL_sem *sem )
{
    if ( sem )
    {
        Forbid( );
        SDL_AmigaWake( &sem->queue, 1, -1 );
        Permit( );
        free( sem );
    }
}

// Consume a count without allocating a signal or a timer.
int SDL_SemTryWait( SDL_sem *sem )
{
    if ( !sem )
    {
        SDL_SetError( "Passed a NULL semaphore" );
        return -1;
    }
    int result = SDL_MUTEX_TIMEDOUT;
    Forbid( );
    if ( sem->value )
    {
        --sem->value;
        result = 0;
    }
    Permit( );
    return result;
}

// Use a single deadline for the entire wait.
int SDL_SemWaitTimeout( SDL_sem *sem, Uint32 timeout )
{
    int result = SDL_SemTryWait( sem );
    if ( result != SDL_MUTEX_TIMEDOUT || !timeout )
    {
        return result;
    }
    return SDL_AmigaWait( &sem->queue, &sem->value, NULL, timeout );
}

// Block until a post or a break signal arrives.
int SDL_SemWait( SDL_sem *sem )
{
    return SDL_SemWaitTimeout( sem, SDL_MUTEX_MAXWAIT );
}

// Return the count still available to new callers.
Uint32 SDL_SemValue( SDL_sem *sem )
{
    if ( !sem )
    {
        SDL_SetError( "Passed a NULL semaphore" );
        return 0;
    }
    Forbid( );
    Uint32 value = sem->value;
    Permit( );
    return value;
}

// Hand a count to the oldest waiter or save it for a future wait.
int SDL_SemPost( SDL_sem *sem )
{
    if ( !sem )
    {
        SDL_SetError( "Passed a NULL semaphore" );
        return -1;
    }
    Forbid( );
    if ( !SDL_AmigaWake( &sem->queue, 0, 0 ) )
    {
        if ( sem->value == ~(Uint32)0 )
        {
            Permit( );
            SDL_SetError( "Semaphore count overflow" );
            return -1;
        }
        ++sem->value;
    }
    Permit( );
    return 0;
}

