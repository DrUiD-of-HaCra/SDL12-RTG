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
 "@(#) $Id: SDL_cgxwm_c.h,v 1.2 2002/11/20 08:51:54 gabry Exp $";
#endif

#include "SDL_cgxvideo.h"

/* Functions to be exported */
extern void CGX_SetCaption(_THIS,
const char *title,
const char *icon
);

extern void CGX_SetIcon(_THIS,
SDL_Surface *icon, Uint8
*mask);

extern int CGX_IconifyWindow(_THIS);

// Detach the Workbench window without discarding the SDL framebuffer.
void CGX_SuspendWindow( _THIS );

// Reconnect a Workbench window to its original framebuffer.
int CGX_ResumeWindow( _THIS );

// Restore the window before a mode change or after an icon double click.
int CGX_RestoreIcon( _THIS );

// Collect AppIcon notifications from Workbench.
void CGX_PumpIcon( _THIS );

// Dispose of Workbench icon resources on video shutdown.
void CGX_QuitIcon( _THIS );

// Change pointer confinement for the current CGX window.
extern SDL_GrabMode CGX_GrabInput( _THIS, SDL_GrabMode mode );

// Synchronize the handler with the cursor and forget pending motion.
void CGX_ResetMotion( _THIS );

// Check whether the handler owns pointer motion.
int CGX_RelativeMouse( _THIS );

// Deliver raw motion from the input handler.
void CGX_PumpMotion( _THIS );

extern int CGX_GetWMInfo(_THIS,
SDL_SysWMinfo *info
);

