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
 "@(#) $Id: SDL_sysmutex.c,v 1.3 2003/09/07 17:09:24 gabry Exp $";
#endif

/* An implementation of mutexes using semaphores */

#include <stdio.h>
#include <stdlib.h>

#include "SDL_error.h"
#include "SDL_thread.h"
#include "SDL_systhread_c.h"


struct SDL_mutex
{
    struct SignalSemaphore lock;
};

// Exec signal semaphores already track the owner and nesting depth.
SDL_mutex *SDL_CreateMutex( void )
{
    SDL_mutex *mutex = calloc( 1, sizeof( *mutex ) );
    if ( mutex )
    {
        InitSemaphore( &mutex->lock );
    }
    else
    {
        SDL_OutOfMemory( );
    }
    return mutex;
}

// Release an unused mutex.
void SDL_DestroyMutex( SDL_mutex *mutex )
{
    free( mutex );
}

// Acquire exclusive ownership, including recursive acquisition by this task.
int SDL_mutexP( SDL_mutex *mutex )
{
    if ( !mutex )
    {
        SDL_SetError( "Passed a NULL mutex" );
        return -1;
    }
    ObtainSemaphore( &mutex->lock );
    return 0;
}

// Only the owning task may release an Exec semaphore.
int SDL_mutexV( SDL_mutex *mutex )
{
    if ( !mutex || mutex->lock.ss_Owner != FindTask( NULL ) )
    {
        SDL_SetError( "Mutex not owned by this thread" );
        return -1;
    }
    ReleaseSemaphore( &mutex->lock );
    return 0;
}
