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
#ifdef AROS
#  define _STRUCT_TIMEVAL	1
#endif

#include <SDL_config.h>

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_cgxwm.c,v 1.2 2002/11/20 08:51:53 gabry Exp $";
#endif

#include "SDL/SDL_config.h"
//#include "SDL_error.h"
//#include "SDL_timer.h"
//#include "SDL_video.h"
#include "SDL_syswm.h"
//#include "SDL_events_c.h"
//#include "SDL_pixels_c.h"
#include "SDL_cgxmodes_c.h"
#include "SDL_cgxwm_c.h"

#include <proto/icon.h>
#include <proto/wb.h>
#include <workbench/workbench.h>
#include "../../events/SDL_events_c.h"

static struct Library *wb_library;
static struct Library *icon_library;
static struct AppIcon *app_icon;
static struct MsgPort icon_port;
static struct DiskObject *default_icon;
static struct DiskObject registered_icon;
static struct Image *selected_image;
static struct Image *displayed_image;
static char *icon_label;

// Copy the client's pixels and mask into a two-plane Workbench image.
void CGX_SetIcon( _THIS, SDL_Surface *icon, Uint8 *mask )
{
    if ( icon->w <= 0 || icon->h <= 0 || icon->w > 32767 || icon->h > 32767 )
    {
        SDL_SetError( "Invalid Workbench icon dimensions" );
        return;
    }
    int words = (icon->w+15) / 16;
    int plane = words * icon->h;
    struct Image *img = AllocVec( sizeof( *img ) + plane * 4, MEMF_CHIP | MEMF_CLEAR );
    if ( !img )
    {
        SDL_OutOfMemory( );
        return;
    }
    if ( SDL_LockSurface( icon ) < 0 )
    {
        FreeVec( img );
        return;
    }
    img->Width = icon->w;
    img->Height = icon->h;
    img->Depth = 2;
    img->PlanePick = 3;
    img->ImageData = (UWORD *)(img+1);
    int bytes = icon->format->BytesPerPixel;
    for ( int y = 0; y < icon->h; ++y )
    {
        Uint8 *src = (Uint8 *)icon->pixels + y * icon->pitch;
        for ( int x = 0; x < icon->w; ++x, src += bytes )
        {
            if ( !(mask[y*((icon->w+7)/8)+x/8] & (0x80 >> (x%8))) )
            {
                continue;
            }
            Uint32 pixel = 0;
            Uint8 r, g, b;
            memcpy( (Uint8 *)&pixel + sizeof( pixel ) - bytes, src, bytes );
            SDL_GetRGB( pixel, icon->format, &r, &g, &b );
            int pen = b > r + 32 && b > g + 32 ? 3 : (r+g+b >= 384 ? 2 : 1);
            int i = y * words + x / 16;
            UWORD bit = 0x8000 >> (x%16);
            if ( pen & 1 )
            {
                img->ImageData[i] |= bit;
            }
            if ( pen & 2 )
            {
                img->ImageData[plane+i] |= bit;
            }
        }
    }
    SDL_UnlockSurface( icon );
    SDL_Lock_EventThread( );
    if ( selected_image && selected_image != displayed_image )
    {
        FreeVec( selected_image );
    }
    selected_image = img;
    SDL_Unlock_EventThread( );
}

// Unregister the icon before releasing anything reachable by Workbench.
static void remove_icon( void )
{
    struct Library *WorkbenchBase = wb_library;
    struct Library *IconBase = icon_library;
    if ( app_icon )
    {
        RemoveAppIcon( app_icon );
        app_icon = NULL;
        struct Message *msg;
        while ( (msg = GetMsg( &icon_port )) != NULL )
        {
            ReplyMsg( msg );
        }

    }
    if ( default_icon )
    {
        FreeDiskObject( default_icon );
        default_icon = NULL;
    }
    if ( displayed_image && displayed_image != selected_image )
    {
        FreeVec( displayed_image );
    }
    displayed_image = NULL;
    SDL_free( icon_label );
    icon_label = NULL;
    if ( IconBase )
    {
        CloseLibrary( IconBase );
        icon_library = NULL;
    }
    if ( WorkbenchBase )
    {
        CloseLibrary( WorkbenchBase );
        wb_library = NULL;
    }
}

// Create the AppIcon and retain its image, label and message port until removal.
static int register_icon( _THIS )
{
    struct Library *WorkbenchBase = wb_library = OpenLibrary( "workbench.library", 37 );
    memset( &icon_port, 0, sizeof( icon_port ) );
    icon_port.mp_Node.ln_Type = NT_MSGPORT;
    icon_port.mp_Flags = PA_IGNORE;
    icon_port.mp_MsgList.lh_Head = (struct Node *)&icon_port.mp_MsgList.lh_Tail;
    icon_port.mp_MsgList.lh_TailPred = (struct Node *)&icon_port.mp_MsgList.lh_Head;
    if ( !selected_image )
    {
        struct Library *IconBase = icon_library = OpenLibrary( "icon.library", 37 );
        default_icon = IconBase ? GetDefDiskObject( WBTOOL ) : NULL;
    }
    const char *label = this->wm_icon ? this->wm_icon : this->wm_title;
    icon_label = SDL_strdup( label ? label : "SDL" );
    if ( WorkbenchBase && (selected_image || default_icon) && icon_label )
    {
        displayed_image = selected_image;
        if ( displayed_image )
        {
            memset( &registered_icon, 0, sizeof( registered_icon ) );
            registered_icon.do_Magic = WB_DISKMAGIC;
            registered_icon.do_Version = WB_DISKVERSION;
            registered_icon.do_CurrentX = NO_ICON_POSITION;
            registered_icon.do_CurrentY = NO_ICON_POSITION;
            registered_icon.do_Gadget.GadgetRender = displayed_image;
            registered_icon.do_Gadget.Width = displayed_image->Width;
            registered_icon.do_Gadget.Height = displayed_image->Height;
            registered_icon.do_Gadget.Flags = GFLG_GADGIMAGE | GFLG_GADGHCOMP;
        }
        else
        {
            registered_icon = *default_icon;
            registered_icon.do_Type = 0;
        }
        app_icon = AddAppIconA( 0, 0, icon_label, &icon_port, 0, &registered_icon, NULL );
    }
    if ( !app_icon )
    {
        remove_icon( );
        SDL_SetError( "Could not register the Workbench AppIcon" );
        return 0;
    }
    return 1;
}

// Restore the SDL surface's window, leaving the icon available if reopening fails.
int CGX_RestoreIcon( _THIS )
{
    if ( app_icon )
    {
        if ( !CGX_ResumeWindow( this ) )
        {
            return 0;
        }
        remove_icon( );
    }
    return 1;
}

// Restore on a double click; always reply to Workbench messages.
void CGX_PumpIcon( _THIS )
{
    if ( app_icon )
    {
        struct AppMessage *msg;
        int restore = 0;
        while ( (msg = (struct AppMessage *)GetMsg( &icon_port )) != NULL )
        {
            restore |= msg->am_Type == AMTYPE_APPICON && msg->am_NumArgs == 0;
            ReplyMsg( (struct Message *)msg );
        }
        if ( restore )
        {
            CGX_RestoreIcon( this );
        }
    }
}

// Release both active and pending images when the video device closes.
void CGX_QuitIcon( _THIS )
{
    remove_icon( );
    if ( selected_image )
    {
        FreeVec( selected_image );
        selected_image = NULL;
    }
}

void CGX_SetCaption(_THIS, const char *title, const char *icon) {
	if ( SDL_Window)
		SetWindowTitles(SDL_Window, (char *)title, (char *)icon);
}

// Iconify an owned Workbench window while preserving its drawing surface.
int CGX_IconifyWindow( _THIS )
{
    SDL_Lock_EventThread( );
    if ( !app_icon && SDL_Window && !SDL_windowid && !currently_fullscreen && this->screen &&
         !(this->screen->flags & (SDL_OPENGL | SDL_DOUBLEBUF)) && register_icon( this ) )
    {
        CGX_SuspendWindow( this );
    }
    int iconified = app_icon != NULL;
    SDL_Unlock_EventThread( );
    return iconified;
}

#if 0
SDL_GrabMode X11_GrabInputNoLock(_THIS, SDL_GrabMode mode)
{
	int numtries, result;

	if ( this->screen == NULL ) {
		return(SDL_GRAB_OFF);
	}
	if ( ! SDL_Window ) {
		return(mode);	/* Will be set later on mode switch */
	}
	if ( mode == SDL_GRAB_OFF ) {
		XUngrabPointer(SDL_Display, CurrentTime);
		if ( this->screen->flags & SDL_FULLSCREEN ) {
			/* Rebind the mouse to the fullscreen window */
			for ( numtries = 0; numtries < 10; ++numtries ) {
				result = XGrabPointer(SDL_Display, FSwindow,
						True, 0,
						GrabModeAsync, GrabModeAsync,
						FSwindow, None, CurrentTime);
				if ( result == AlreadyGrabbed ) {
					break;
				}
				SDL_Delay(100);
			}
		}
#ifdef GRAB_FULLSCREEN
		if ( !(this->screen->flags & SDL_FULLSCREEN) )
#endif
		XUngrabKeyboard(SDL_Display, CurrentTime);
	} else {
		if ( this->screen->flags & SDL_FULLSCREEN ) {
			/* Unbind the mouse from the fullscreen window */
			XUngrabPointer(SDL_Display, CurrentTime);
		}
		/* Try to grab the mouse */
		for ( numtries = 0; numtries < 10; ++numtries ) {
			result = XGrabPointer(SDL_Display, SDL_Window, True, 0,
						GrabModeAsync, GrabModeAsync,
						SDL_Window, None, CurrentTime);
			if ( result != AlreadyGrabbed ) {
				break;
			}
			SDL_Delay(100);
		}
#ifdef GRAB_FULLSCREEN
		if ( !(this->screen->flags & SDL_FULLSCREEN) )
#endif
		XGrabKeyboard(SDL_Display, WMwindow, True,
			GrabModeAsync, GrabModeAsync, CurrentTime);
	}
	XSync(SDL_Display, False);

	return(mode);
}

SDL_GrabMode X11_GrabInput(_THIS, SDL_GrabMode mode)
{
	SDL_Lock_EventThread();
	mode = X11_GrabInputNoLock(this, mode);
	SDL_Unlock_EventThread();

	return(mode);
}

/* If 'info' is the right version, this function fills it and returns 1.
   Otherwise, in case of a version mismatch, it returns -1.
*/
static void lock_display(void)
{
	SDL_Lock_EventThread();
}
static void unlock_display(void)
{
	/* Make sure any X11 transactions are completed */
	SDL_VideoDevice *this = current_video;
	XSync(SDL_Display, False);
	SDL_Unlock_EventThread();
}

#endif

// Expose the borrowed Intuition window through the existing 32-bit ABI slot.
int CGX_GetWMInfo( _THIS, SDL_SysWMinfo *info )
{
    if ( !info || info->version.major != SDL_MAJOR_VERSION )
    {
        SDL_SetError( "SDL_GetWMInfo requires a compatible SDL version" );
        return -1;
    }
    if ( !SDL_Window )
    {
        return 0;
    }
    info->data = (int)SDL_Window;
    return 1;
}
