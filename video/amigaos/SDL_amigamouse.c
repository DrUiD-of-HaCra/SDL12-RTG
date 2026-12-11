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
#include <SDL_config.h>

#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_amigamouse.c,v 1.2 2002/11/20 08:51:19 gabry Exp $";
#endif

//#include "SDL_error.h"
//#include "SDL_mouse.h"
//#include "SDL_events_c.h"
//#include "SDL_cursor_c.h"
#include "SDL_amigamouse_c.h"


#include <devices/input.h>
#include <devices/inputevent.h>
#include <exec/memory.h>
#include "../../events/SDL_events_c.h"

struct WMcursor
{
    WORD height, hot_x, hot_y;
    UWORD sprite[];
};

static WMcursor system_pointer;

// Release the chip-memory sprite when SDL has finished using it.
void amiga_FreeWMCursor( _THIS, WMcursor *cursor )
{
    if ( cursor != &system_pointer )
    {
        FreeVec( cursor );
    }
}

// Convert narrow SDL bitmaps to Intuition sprite planes; SDL draws wider cursors.
WMcursor *amiga_CreateWMCursor( _THIS, Uint8 *data, Uint8 *mask,
                                int w, int h, int hot_x, int hot_y )
{
    if ( !SDL_GetCursor( ) && !SDL_Window )
    {
        return &system_pointer;
    }
    if ( w > 16 || h > 127 )
    {
        return NULL;
    }
    WMcursor *cursor = AllocVec( sizeof( *cursor ) + (h+2) * 4, MEMF_CHIP | MEMF_CLEAR );
    if ( cursor )
    {
        cursor->height = h;
        cursor->hot_x = hot_x;
        cursor->hot_y = hot_y;
        for ( int y = 0; y < h; ++y )
        {
            for ( int x = 0; x < w; ++x )
            {
                int offset = y * (w/8) + x / 8;
                int bit = 0x80 >> (x%8);
                if ( data[offset] & bit )
                {
                    cursor->sprite[2+y*2] |= 0x8000 >> x;
                }
                else if ( mask[offset] & bit )
                {
                    cursor->sprite[3+y*2] |= 0x8000 >> x;
                }
            }
        }
    }
    return cursor;
}

// Select the current system pointer, SDL sprite, or invisible pointer.
int amiga_ShowWMCursor( _THIS, WMcursor *cursor )
{
    if ( SDL_Window )
    {
        SDL_Lock_EventThread( );
        if ( cursor == &system_pointer )
        {
            ClearPointer( SDL_Window );
        }
        else if ( cursor )
        {
            SetPointer( SDL_Window, cursor->sprite, cursor->height, 16, -cursor->hot_x, -cursor->hot_y );
        }
        else if ( SDL_BlankCursor )
        {
            SetPointer( SDL_Window, (UWORD *)SDL_BlankCursor, 1, 1, 0, 0 );
        }
        SDL_Unlock_EventThread( );
    }
    return 1;
}

// Move the native pointer using coordinates relative to the window's client area.
void amiga_WarpWMCursor( _THIS, Uint16 x, Uint16 y )
{
    SDL_Lock_EventThread( );
    if ( !SDL_Window )
    {
        SDL_Unlock_EventThread( );
        return;
    }
    struct MsgPort *port = CreateMsgPort( );
    struct IOStdReq *request = port ? CreateIORequest( port, sizeof( *request ) ) : NULL;
    if ( request && OpenDevice( "input.device", 0, (struct IORequest *)request, 0 ) == 0 )
    {
        struct IEPointerPixel pixel = { 0 };
        struct InputEvent event = { 0 };
        pixel.iepp_Screen = SDL_Window->WScreen;
        pixel.iepp_Position.X = SDL_Window->LeftEdge + SDL_Window->BorderLeft + x;
        pixel.iepp_Position.Y = SDL_Window->TopEdge + SDL_Window->BorderTop + y;
        event.ie_Class = IECLASS_NEWPOINTERPOS;
        event.ie_SubClass = IESUBCLASS_PIXEL;
        event.ie_Code = IECODE_NOBUTTON;
        event.ie_EventAddress = &pixel;
        request->io_Command = IND_WRITEEVENT;
        request->io_Length = sizeof( event );
        request->io_Data = &event;
        if ( DoIO( (struct IORequest *)request ) == 0 )
        {
            SDL_PrivateMouseMotion( 0, 0, x, y );
        }
        else
        {
            SDL_SetError( "input.device rejected pointer position" );
        }
        CloseDevice( (struct IORequest *)request );
    }
    else
    {
        SDL_SetError( "Could not open input.device to move the pointer" );
    }
    if ( request )
    {
        DeleteIORequest( (struct IORequest *)request );
    }
    if ( port )
    {
        DeleteMsgPort( port );
    }
    SDL_Unlock_EventThread( );
}
/* Check to see if we need to enter or leave mouse relative mode */
void amiga_CheckMouseMode(_THIS) {
	/* If the mouse is hidden and input is grabbed, we use relative mode */
#if 0
	SDL_Lock_EventThread();
	if ( !(SDL_cursorstate & CURSOR_VISIBLE) &&
		 (this->input_grab != SDL_GRAB_OFF) ) {
		mouse_relative = 1;
		X11_EnableDGAMouse(this);
		if ( ! (using_dga & DGA_MOUSE) ) {
			char *use_mouse_accel;

			SDL_GetMouseState(&mouse_last.x, &mouse_last.y);
			/* Use as raw mouse mickeys as possible */
			XGetPointerControl(SDL_Display,
						&mouse_accel.numerator,
						&mouse_accel.denominator,
						&mouse_accel.threshold);
			use_mouse_accel = getenv("SDL_VIDEO_X11_MOUSEACCEL");
			if ( use_mouse_accel ) {
				SetMouseAccel(this, use_mouse_accel);
			}
		}
	} else {
		if ( mouse_relative ) {
			if ( using_dga & DGA_MOUSE ) {
				X11_DisableDGAMouse(this);
			} else {
				XChangePointerControl(SDL_Display, True, True,
						mouse_accel.numerator,
						mouse_accel.denominator,
						mouse_accel.threshold);
			}
			mouse_relative = 0;
		}
	}
	SDL_Unlock_EventThread();
#endif
}
