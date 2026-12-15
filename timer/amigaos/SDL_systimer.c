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


	20040210	atexit(close_timer) removed
			static struct definitions removed

	20040208	extern struct GfxBase removed

*/
#include <SDL_config.h>

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_systimer.c,v 1.4 2008/09/29 20:54:05 r? Exp $";
#endif

#include <SDL.h>
#include <devices/timer.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#include <exec/execbase.h>

//#include <clib/alib_protos.h>
#ifdef MORPHOS
#include <ppcinline/dos.h>
#include <ppcinline/exec.h>
#include <ppcinline/graphics.h>
#else

#include <proto/dos.h>
#include <inline/dos.h>
#include <inline/exec.h>
#include <inline/graphics.h>

#endif

#include "../../mydebug.h"

#include "SDL_error.h"
#include "SDL_timer.h"
#include "../SDL_timer_c.h"

#if defined(DISABLE_THREADS) || defined(FORK_HACK)
#define USE_ITIMER
#endif

/* The first ticks value of the application */

#ifdef MORPHOS
#include <ppcinline/timer.h>
#else

#include <inline/timer.h>

#endif

extern struct ExecBase *SysBase;

static struct timeval basetime;
struct Device *TimerBase;

static struct timerequest *clock_request;
static int registered_quit;

// Free a completed timer request before releasing its reply port.
void delete_timer( struct timerequest *request )
{
    if ( request )
    {
        struct MsgPort *port = request->tr_node.io_Message.mn_ReplyPort;
        CloseDevice( (struct IORequest *)request );
        DeleteIORequest( (struct IORequest *)request );
        DeleteMsgPort( port );
    }
}

// Create an independent request with a signal owned by the current task.
struct timerequest *create_timer( ULONG unit )
{
    struct MsgPort *port = CreateMsgPort( );
    if ( !port )
    {
        return NULL;
    }
    struct timerequest *request = (struct timerequest *)CreateIORequest( port, sizeof( *request ) );
    if ( request )
    {
        if ( OpenDevice( TIMERNAME, unit, (struct IORequest *)request, 0 ) == 0 )
        {
            return request;
        }
        DeleteIORequest( (struct IORequest *)request );
    }
    DeleteMsgPort( port );
    return NULL;
}

// Wait for a relative timer.device deadline.
static void wait_for_timer( struct timerequest *request, Uint32 ms )
{
    request->tr_node.io_Command = TR_ADDREQUEST;
    request->tr_time.tv_secs = ms / 1000;
    request->tr_time.tv_micro = (ms % 1000) * 1000;
    DoIO( (struct IORequest *)request );
}

// Keep the clock open for a single SDL lifetime.
void SDL_StartTicks( void )
{
    if ( !clock_request )
    {
        clock_request = create_timer( UNIT_MICROHZ );
        if ( !clock_request )
        {
            SDL_SetError( "Cannot open timer.device for SDL ticks" );
            return;
        }
        TimerBase = (struct Device *)clock_request->tr_node.io_Device;
        if ( !registered_quit )
        {
            registered_quit = atexit( SDL_Quit ) == 0;
        }
    }
    GetSysTime( &basetime );
}

// Return elapsed milliseconds since initialization, including across second boundaries.
Uint32 SDL_GetTicks( void )
{
    struct timeval tv;
    if ( !clock_request )
    {
        SDL_StartTicks( );
        if ( !clock_request )
        {
            return 0;
        }
    }
    GetSysTime( &tv );
    if ( basetime.tv_micro > tv.tv_micro )
    {
        --tv.tv_secs;
        tv.tv_micro += 1000000;
    }
    return (tv.tv_secs - basetime.tv_secs) * 1000 + (tv.tv_micro - basetime.tv_micro) / 1000;
}

// Leave the shared clock request idle while other tasks sleep independently.
void SDL_Delay( Uint32 ms )
{
    if ( ms )
    {
        struct timerequest *request = create_timer( UNIT_MICROHZ );
        if ( request )
        {
            wait_for_timer( request, ms );
            delete_timer( request );
        }
        else
        {
            Delay( ms / 20 + (ms % 20 != 0) );
        }
    }
}

#include "SDL_thread.h"

static volatile int timer_alive;
static SDL_Thread *timer_thread;

// The reply port must belong to this worker. Publish device failure at startup.
static int RunTimer( void *ready )
{
    struct timerequest *request = create_timer( UNIT_MICROHZ );
    if ( !request )
    {
        timer_alive = 0;
    }
    SDL_SemPost( (SDL_sem *)ready );
    if ( !request )
    {
        return -1;
    }
    SetTaskPri( FindTask( NULL ), 4 );
    while ( timer_alive )
    {
        wait_for_timer( request, 4 );
        if ( timer_alive && SDL_timer_running )
        {
            SDL_ThreadedTimerCheck( );
        }
    }
    delete_timer( request );
    return 0;
}

// Wait for the worker's own timer.device request before accepting callbacks.
int SDL_SYS_TimerInit( void )
{
    SDL_sem *ready = SDL_CreateSemaphore( 0 );
    if ( !ready )
    {
        return -1;
    }
    timer_alive = 1;
    timer_thread = SDL_CreateThread( RunTimer, ready );
    if ( !timer_thread )
    {
        timer_alive = 0;
        SDL_DestroySemaphore( ready );
        return -1;
    }
    int result = SDL_SemWait( ready );
    if ( result < 0 || !timer_alive )
    {
        timer_alive = 0;
        SDL_WaitThread( timer_thread, NULL );
        timer_thread = NULL;
        SDL_DestroySemaphore( ready );
        SDL_SetError( "Timer worker initialization failed" );
        return -1;
    }
    SDL_DestroySemaphore( ready );
    return SDL_SetTimerThreaded( 1 );
}

// Join the worker before destroying callback storage.
void SDL_SYS_TimerQuit( void )
{
    timer_alive = 0;
    if ( timer_thread )
    {
        SDL_WaitThread( timer_thread, NULL );
        timer_thread = NULL;
    }
}

// Invalidate the device base so a later SDL_Init reopens the clock.
void amiga_quit_timer( void )
{
    delete_timer( clock_request );
    clock_request = NULL;
    TimerBase = NULL;
}

// This backend always uses the threaded scheduler.
int SDL_SYS_StartTimer( void )
{
    SDL_SetError( "Internal logic error: AmigaOS uses threaded timer" );
    return -1;
}

// No separate non-threaded alarm needs cancellation.
void SDL_SYS_StopTimer( void )
{
}
