/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997, 1998, 1999, 2000, 2001  Sam Lantinga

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
 "@(#) $Id: SDL_thread.c,v 1.2 2002/11/20 08:52:39 gabry Exp $";
#endif

/* System independent thread management routines for SDL */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "SDL_error.h"
#include "SDL_mutex.h"
#include "SDL_thread.h"
#include "../SDL_thread_c.h"
#include "../SDL_systhread.h"
#include "SDL_amigathread.h"

static thread_args *workers;
static SDL_error SDL_global_error;

// Search only live tasks so a reused Exec task address cannot inherit old errors.
SDL_error *SDL_GetErrBuf( void )
{
    SDL_error *result = &SDL_global_error;
    Uint32 id = SDL_ThreadID( );
    Forbid( );
    for ( thread_args *entry = workers; entry; entry = entry->next )
    {
        if ( entry->info.threadid == id )
        {
            result = &entry->info.errbuf;
            break;
        }
    }
    Permit( );
    return result;
}

// Publish the task ID before releasing the creator and keep errors local.
void SDL_RunThread( void *data )
{
    thread_args *args = data;
    SDL_SYS_SetupThread( );
    args->info.threadid = SDL_ThreadID( );
    Forbid( );
    args->next = workers;
    workers = args;
    Permit( );
    Signal( args->wait, args->start_mask );
    args->info.status = args->func( args->data );
    Forbid( );
    thread_args **link = &workers;
    while ( *link != args )
    {
        link = &(*link)->next;
    }
    *link = args->next;
    Permit( );
}

// Keep the startup signal private to this call, including nested thread creation.
SDL_Thread *SDL_CreateThread( int (*fn)( void * ), void *data )
{
    if ( !fn )
    {
        SDL_SetError( "Missing thread function" );
        return NULL;
    }
    thread_args *args = calloc( 1, sizeof( *args ) );
    if ( !args )
    {
        SDL_OutOfMemory( );
        return NULL;
    }
    LONG bit = AllocSignal( -1 );
    if ( bit < 0 )
    {
        free( args );
        SDL_SetError( "No free Exec signal for thread startup" );
        return NULL;
    }
    args->func = fn;
    args->data = data;
    args->info.status = -1;
    args->info.data = args;
    args->wait = FindTask( NULL );
    args->start_mask = 1UL << bit;
    if ( SDL_SYS_CreateThread( &args->info, args ) < 0 )
    {
        FreeSignal( bit );
        free( args );
        return NULL;
    }
    Wait( args->start_mask );
    FreeSignal( bit );
    return &args->info;
}

// A joined handle owns its argument block and its private error buffer.
void SDL_WaitThread( SDL_Thread *thread, int *status )
{
    if ( thread )
    {
        thread_args *args = thread->data;
        if ( !args->finished && thread->threadid == SDL_ThreadID( ) )
        {
            SDL_SetError( "Cannot join the current thread" );
            return;
        }
        SDL_SYS_WaitThread( thread );
        if ( status )
        {
            *status = thread->status;
        }
        free( args );
    }
}

// NULL selects the current Exec task.
Uint32 SDL_GetThreadID( SDL_Thread *thread )
{
    return thread ? thread->threadid : SDL_ThreadID( );
}

// Request a cooperative break and keep the handle alive until the task exits.
void SDL_KillThread( SDL_Thread *thread )
{
    if ( thread )
    {
        SDL_SYS_KillThread( thread );
        SDL_WaitThread( thread, NULL );
    }
}

