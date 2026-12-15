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
 "@(#) $Id: SDL_sysjoystick.c,v 1.2 2002/11/20 08:52:34 gabry Exp $";
#endif

/* This is the system specific header for the SDL joystick API */

#include <stdio.h>		/* For the definition of NULL */

#include <libraries/lowlevel.h>
#if defined(__SASC) || defined(WARPOS) || defined(AROS)
#include <proto/exec.h>
#include <proto/lowlevel.h>
#include <proto/graphics.h>
#else
#ifdef MORPHOS
#include <ppcinline/exec.h>
#include <ppcinline/lowlevel.h>
#include <ppcinline/graphics.h>
#else
#include <proto/dos.h>
#include <inline/dos.h>
#include <inline/exec.h>
#include <inline/lowlevel.h>
#include <inline/graphics.h>
#endif
#endif
#include "../mydebug.h"

extern struct ExecBase *SysBase;
extern struct GfxBase *GfxBase;

#include <stdlib.h>

#include "SDL_error.h"
#include "SDL_joystick.h"
#include "SDL_sysjoystick.h"
#include "SDL_joystick_c.h"
#include <SDL_events.h>

// Keep SDL indices stable until the next joystick subsystem initialization.
struct joystick_hwdata
{
    ULONG port;
    ULONG type;
};

static struct joystick_hwdata ports[2];
struct Library *LowLevelBase = NULL;

static const ULONG buttons[] =
{
    JPF_BUTTON_RED, JPF_BUTTON_BLUE, JPF_BUTTON_PLAY, JPF_BUTTON_YELLOW,
    JPF_BUTTON_GREEN, JPF_BUTTON_FORWARD, JPF_BUTTON_REVERSE
};

// Prefer the game port. A stationary digital stick can initially be unknown.
int SDL_SYS_JoystickInit( void )
{
    int count = 0;
    if ( !LowLevelBase )
    {
        LowLevelBase = OpenLibrary( "lowlevel.library", 40 );
    }
    if ( !LowLevelBase )
    {
        return 0;
    }
    for ( int port = 1; port >= 0; --port )
    {
        ULONG type = ReadJoyPort( port ) & JP_TYPE_MASK;
        if ( type == JP_TYPE_GAMECTLR || type == JP_TYPE_JOYSTK ||
             (type == JP_TYPE_UNKNOWN && port == 1) )
        {
            ports[count].port = port;
            ports[count].type = type;
            ++count;
        }
    }
    return count;
}

// Describe the physical port even if the other one was skipped.
const char *SDL_SYS_JoystickName( int index )
{
    struct joystick_hwdata *device = &ports[index];
    if ( device->type == JP_TYPE_GAMECTLR )
    {
        return device->port ? "Port 2 CD32 Joypad" : "Port 1 CD32 Joypad";
    }
    return device->port ? "Port 2 Amiga Joystick" : "Port 1 Amiga Joystick";
}

// Use the current controller type without waiting for user movement.
int SDL_SYS_JoystickOpen( SDL_Joystick *joystick )
{
    struct joystick_hwdata *device = &ports[joystick->index];
    ULONG type = ReadJoyPort( device->port ) & JP_TYPE_MASK;
    if ( type == JP_TYPE_MOUSE )
    {
        SDL_SetError( "Joystick port now contains a mouse" );
        return -1;
    }
    if ( type == JP_TYPE_GAMECTLR || type == JP_TYPE_JOYSTK )
    {
        device->type = type;
    }
    joystick->hwdata = device;
    joystick->nbuttons = device->type == JP_TYPE_GAMECTLR ? 7 : 2;
    joystick->naxes = 2;
    return 0;
}

// Treat opposing directions as neutral and use SDL's full signed axis range.
static Sint16 digital_axis( ULONG state, ULONG negative, ULONG positive )
{
    ULONG direction = state & (negative | positive);
    return direction == negative ? -32768 : (direction == positive ? 32767 : 0);
}

// Ignore a busy lowlevel.library and never interpret mouse counters as directions.
void SDL_SYS_JoystickUpdate( SDL_Joystick *joystick )
{
    ULONG data = ReadJoyPort( joystick->hwdata->port );
    ULONG type = data & JP_TYPE_MASK;
    if ( type == JP_TYPE_NOTAVAIL )
    {
        return;
    }
    if ( type == JP_TYPE_UNKNOWN && joystick->hwdata->port == 1 )
    {
        // Fire can be the first input before a stick moves enough for detection.
        data &= JPF_BUTTON_RED | JPF_BUTTON_BLUE;
    }
    else if ( type != JP_TYPE_GAMECTLR && type != JP_TYPE_JOYSTK )
    {
        data = 0;
    }
    Sint16 x = digital_axis( data, JPF_JOY_LEFT, JPF_JOY_RIGHT );
    Sint16 y = digital_axis( data, JPF_JOY_UP, JPF_JOY_DOWN );
    if ( x != joystick->axes[0] )
    {
        SDL_PrivateJoystickAxis( joystick, 0, x );
    }
    if ( y != joystick->axes[1] )
    {
        SDL_PrivateJoystickAxis( joystick, 1, y );
    }
    for ( int i = 0; i < joystick->nbuttons; ++i )
    {
        Uint8 state = (i < 2 || type == JP_TYPE_GAMECTLR) && (data & buttons[i]) ? SDL_PRESSED : SDL_RELEASED;
        if ( state != joystick->buttons[i] )
        {
            SDL_PrivateJoystickButton( joystick, i, state );
        }
    }
}

// Drop the reference to the port owned by the subsystem.
void SDL_SYS_JoystickClose( SDL_Joystick *joystick )
{
    joystick->hwdata = NULL;
}

// Release lowlevel.library after all open joysticks have been closed.
void SDL_SYS_JoystickQuit( void )
{
    if ( LowLevelBase )
    {
        CloseLibrary( LowLevelBase );
        LowLevelBase = NULL;
    }
}

