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
 "@(#) $Id: SDL_cgxgl_c.h,v 1.2 2002/11/20 08:51:37 gabry Exp $";
#endif

#include "../SDL_sysvideo.h"

// Attach a context to the current CGX window.
int CGX_GL_Init( SDL_VideoDevice *device, int bpp );

// Release the context before its window closes.
void CGX_GL_DestroyContext( SDL_VideoDevice *device );

// Close the driver and release all per-device state.
void CGX_GL_Quit( SDL_VideoDevice *device );

// Select the single context owned by this device.
int CGX_GL_MakeCurrent( SDL_VideoDevice *device );

// Query a capability of the live context.
int CGX_GL_GetAttribute( SDL_VideoDevice *device, SDL_GLattr attr, int *value );

// Present one GL frame.
void CGX_GL_SwapBuffers( SDL_VideoDevice *device );

// Resolve a context-bound stack ABI entry point.
void *CGX_GL_GetProcAddress( SDL_VideoDevice *device, const char *name );

// Open the requested MiniGL driver on demand.
int CGX_GL_LoadLibrary( SDL_VideoDevice *device, const char *path );

// Create a texture for the software SDL_OPENGLBLIT surface.
int CGX_GL_Overlay( SDL_VideoDevice *device, SDL_Surface *surface );

// Save or restore the GL state around nested blits.
void CGX_GL_OverlayLock( SDL_VideoDevice *device, int lock );

// Composite clipped updates into the current framebuffer.
void CGX_GL_OverlayRects( SDL_VideoDevice *device, int count, const SDL_Rect *rects );
