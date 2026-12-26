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
#define BITMAPMEM
#ifdef SAVE_RCSID
static char rcsid =
 "@(#) $Id: SDL_cgximage.c,v 1.2 2002/11/20 08:51:42 gabry Exp $";
#endif

#include <stdlib.h>

#ifndef _HAVE_STDINT_H

#include <machine/types.h>

#endif

#include "SDL_config.h"
#include "SDL_error.h"
#include "SDL_endian.h"
#include "SDL_cgximage_c.h"
#define PICASSO96API_BASE_NAME (this->hidden->picasso96)
#include <proto/Picasso96.h>

#ifdef HAVE_KSTAT
#include <kstat.h>
#endif
#ifndef RECTFMT_RAW
#define RECTFMT_RAW    (5UL)
#endif

#include "../../mydebug.h"

// this is an undocumented feature of CGX, and recently of AROS
// and P96, if it's not defined let define it ourselves.

int skipframe = 0, toggle = 0;


#define USE_CGX_WRITELUTPIXEL
#if 1

#ifdef USE_CGX_WRITELUTPIXEL
#if defined(MORPHOS) || defined(__SASC) || defined(AROS) || defined(WARPOS) || defined(__GNUC__)
#define WLUT WriteLUTPixelArray
#elif STORMC4_M68K

void WLUT(APTR a,UWORD b,UWORD c,UWORD d,struct RastPort *e,APTR f,UWORD g,UWORD h,UWORD i,UWORD l,UBYTE m)
{
	WriteLUTPixelArray(a,b,c,d,e,f,g,h,i,l,m);
}
#else
#error "empty WLUT"

void WLUT(APTR a, UWORD b, UWORD c, UWORD d, struct RastPort *e, APTR f, UWORD g, UWORD h, UWORD i, UWORD l, UBYTE m) {};
#endif
#endif

#endif

#if 0
// this is an old workaround for a gcc optimizer bug, it shouldn't be needed anymore

static void WLPA(SDL_Surface *s,SDL_Rect *rect,struct RastPort *rp,APTR colortable,struct Window *win);

static void WLPA(SDL_Surface *s,SDL_Rect *rect,struct RastPort *rp,APTR colortable,struct Window *win)
{
	WriteLUTPixelArray(s->pixels,rect->x, rect->y,s->pitch,rp,colortable,
		win->BorderLeft+rect->x,win->BorderTop+rect->y,rect->w,rect->h,CTABFMT_XRGB8);
}
#endif

/* Various screen update functions available */
static void CGX_NormalUpdate(_THIS, int numrects, SDL_Rect *rects);

static void CGX_FakeUpdate(_THIS, int numrects, SDL_Rect *rects);

int use_picasso96 = 0;

Uint32 SDL_Swap2x16_b(Uint32 x) {
#ifdef APOLLO_BLIT
	__asm__("rorw #8,%0\n\tswap %0\n\trorw #8,%0\n\tswap %0\t\n" : "=d" (x) :  "0" (x) : "cc");
#else
	x = ((x>>8)&0x00ff00ffUL) | ((x<<8)&0xff00ff00UL);
#endif
	return x;
}

void bcopy_swap2(APTR dst, APTR src, int size) {
	Uint32 *s;
	Uint32 *d;

	s = src;
	d = dst;
	if ( !d )return;
	if ( !s )return;
	if ( size >= 16 ) {
		do {
			*(d++) = SDL_Swap2x16_b(*s++);
			*(d++) = SDL_Swap2x16_b(*s++);
			*(d++) = SDL_Swap2x16_b(*s++);
			*(d++) = SDL_Swap2x16_b(*s++);
			size -= 16;
		} while ( size >= 16 );
	}
	if ( size > 0 ) {
		UWORD *tail_s = (UWORD *)s, *tail_d = (UWORD *)d;

		do {
			//UWORD a = *s;

			//*d = ((a >> 8) & 0xff) | ((a & 0xff) << 8);
			*tail_d = SDL_Swap16( *tail_s );

			tail_s++;
                tail_d++;
			size -= 2;
		} while ( size > 0 );
	}

}

#if 1

enum { PAGE_SAFE = 1, PAGE_DISPLAYED = 2 };

// Replies can arrive in either order on the private port.
void SDL_AmigaWaitPages( _THIS, int both )
{
    int mask = both ? PAGE_SAFE | PAGE_DISPLAYED : PAGE_SAFE;
    while ( this->hidden->swap_pending & mask )
    {
        struct DBufInfo *info = this->hidden->SB[this->hidden->front_page]->sb_DBufInfo;
        WaitPort( this->hidden->swap_port );
        struct Message *reply = GetMsg( this->hidden->swap_port );
        if ( reply == &info->dbi_SafeMessage )
        {
            this->hidden->swap_pending &= ~PAGE_SAFE;
        }
        else if ( reply == &info->dbi_DispMessage )
        {
            this->hidden->swap_pending &= ~PAGE_DISPLAYED;
        }
    }
}

// Free only Intuition's handles. Neither bitmap belongs to FreeBitMap.
void SDL_AmigaReleasePages( _THIS )
{
    SDL_AmigaWaitPages( this, 1 );
    for ( int i = 1; i >= 0; --i )
    {
        if ( this->hidden->SB[i] )
        {
            FreeScreenBuffer( SDL_Display, this->hidden->SB[i] );
            this->hidden->SB[i] = NULL;
        }
    }
    if ( this->hidden->swap_port )
    {
        DeleteMsgPort( this->hidden->swap_port );
        this->hidden->swap_port = NULL;
    }
    this->hidden->bmap = NULL;
    this->hidden->front_page = 0;
    this->hidden->dbuffer = 0;
}

// Keep a single swap in flight and advance only after Intuition accepts it.
int SDL_AmigaQueuePages( _THIS )
{
    int next = this->hidden->front_page ^ 1;
    SDL_AmigaWaitPages( this, 1 );
    if ( !ChangeScreenBuffer( SDL_Display, this->hidden->SB[next] ) )
    {
        return 0;
    }
    this->hidden->swap_pending = PAGE_SAFE | PAGE_DISPLAYED;
    this->hidden->front_page = next;
    this->hidden->bmap = this->hidden->SB[next ^ 1]->sb_BitMap;
    return 1;
}

// Keep RTG and the initial screen probe synchronous.
int SDL_AmigaSwapPages( _THIS )
{
    int accepted = SDL_AmigaQueuePages( this );
    SDL_AmigaWaitPages( this, 1 );
    return accepted;
}

// Set up the Intuition reply port and both pages for AGA or RTG.
int SDL_AmigaAllocPages( _THIS )
{
    this->hidden->swap_port = CreateMsgPort( );
    if ( !this->hidden->swap_port )
    {
        return 0;
    }
    for ( int i = 0; i < 2; ++i )
    {
        struct ScreenBuffer *page = AllocScreenBuffer( SDL_Display, NULL,
                                                       i ? SB_COPY_BITMAP : SB_SCREEN_BITMAP );
        this->hidden->SB[i] = page;
        if ( !page || !page->sb_BitMap || !page->sb_DBufInfo )
        {
            SDL_AmigaReleasePages( this );
            return 0;
        }
        page->sb_DBufInfo->dbi_SafeMessage.mn_ReplyPort = this->hidden->swap_port;
        page->sb_DBufInfo->dbi_DispMessage.mn_ReplyPort = this->hidden->swap_port;
    }
    if ( this->hidden->SB[0]->sb_BitMap == this->hidden->SB[1]->sb_BitMap )
    {
        SDL_AmigaReleasePages( this );
        return 0;
    }
    return 1;
}

// Use two actual screen bitmaps only when the SDL and native layouts agree.
static int setup_pages( _THIS, SDL_Surface *screen )
{
    ULONG format = GetCyberMapAttr( SDL_Display->RastPort.BitMap, CYBRMATTR_PIXFMT );
    if ( !(screen->flags & SDL_FULLSCREEN) || !currently_fullscreen ||
         this->hidden->swap_bytes || this->hidden->gamma_active ||
         screen->w != SDL_Display->Width || screen->h != SDL_Display->Height ||
         screen->format->BitsPerPixel != this->hidden->depth ||
         !((this->hidden->depth == 8 && format == PIXFMT_LUT8) ||
           (this->hidden->depth == 32 && format == PIXFMT_BGRA32 &&
            screen->format->Rmask == 0x0000ff00 && screen->format->Bmask == 0xff000000)) )
    {
        return 0;
    }
    if ( !SDL_AmigaAllocPages( this ) )
    {
        return 0;
    }
    // Probe the swap before advertising SDL_DOUBLEBUF to the application.
    if ( GetCyberMapAttr( this->hidden->SB[0]->sb_BitMap, CYBRMATTR_PIXFMT ) != format ||
         GetCyberMapAttr( this->hidden->SB[1]->sb_BitMap, CYBRMATTR_PIXFMT ) != format ||
         !SDL_AmigaSwapPages( this ) )
    {
        SDL_AmigaReleasePages( this );
        return 0;
    }
    // Intuition updates the screen RastPort even if the window keeps the original bitmap.
    SDL_RastPort = &SDL_Display->RastPort;
    this->hidden->dbuffer = 1;
    screen->hwdata->bmap = this->hidden->bmap;
    if ( CGX_LockHWSurface( this, screen ) < 0 )
    {
        screen->hwdata->bmap = NULL;
        SDL_AmigaReleasePages( this );
        return 0;
    }
    CGX_UnlockHWSurface( this, screen );
    this->UpdateRects = CGX_NormalUpdate;
    return 1;
}

// Allocate storage for the active display surface.
int CGX_SetupImage( _THIS, SDL_Surface *screen )
{
	ULONG pitch;
	unsigned int format = BMF_MINPLANES | BMF_DISPLAYABLE;
	struct BitMap *friendbmap = SDL_RastPort->BitMap;

	SDL_Ximage = NULL;
	if ( screen->flags & SDL_HWSURFACE ) {
		if ( this->hidden->swap_bytes && this->hidden->depth == 16 ) {
			D(bug("Slow 16 bit pixel swap need better use a rgb16 screenmode \n"));
			format = BMF_DISPLAYABLE | BMF_MINPLANES | BMF_SPECIALFMT | (PIXFMT_RGB16 << 24);
			friendbmap = 0;
		}
		if ( this->hidden->swap_bytes && this->hidden->depth == 32 ) {
			D(bug("Slow 32 bit pixel swap need better use a BGRA Screenmode \n"));
			format = BMF_DISPLAYABLE | BMF_MINPLANES | BMF_SPECIALFMT | (PIXFMT_BGRA32 << 24);
			friendbmap = 0;
		}

		if ( !screen->hwdata ) {
			if ( !(screen->hwdata = malloc(sizeof(struct private_hwdata))))
				return -1;

			D(bug("Creating system accel struct\n"));
		}
		screen->hwdata->lock = NULL;
		screen->hwdata->bmap = 0;
		screen->hwdata->allocated = 0;
		screen->hwdata->mask = NULL;
		screen->hwdata->videodata = this;

        if ( (screen->flags & SDL_DOUBLEBUF) && !this->hidden->dbscrollscreen )
        {
            if ( setup_pages( this, screen ) )
            {
                return 0;
            }
            screen->flags &= ~SDL_DOUBLEBUF;
            friendbmap = SDL_RastPort->BitMap;
        }

		{
			if ( AvailMem(MEMF_LARGEST) < (screen->w * screen->h * (this->hidden->depth / 8) + 500000)) {
				D(bug("Too little RAM for other bitmap \n"));
				return -1;
			}
			if ( !(this->hidden->bmap = AllocBitMap(screen->w, screen->h, this->hidden->depth, format, friendbmap))) {
				format &= ~BMF_DISPLAYABLE;
				if ( !(this->hidden->bmap = AllocBitMap(screen->w, screen->h, this->hidden->depth, format, friendbmap))) {
					D(bug("cant alloc Bitmap\n"));
					return -1;
				}
			}
			screen->hwdata->bmap = this->hidden->bmap;
			D(bug("before lock %lx\n", screen->hwdata->bmap));
			if ( !(screen->hwdata->lock = LockBitMapTags(screen->hwdata->bmap,
														 LBMI_BASEADDRESS, (ULONG) & screen->pixels,
														 LBMI_BYTESPERROW, (ULONG) & pitch, TAG_DONE))) {
				free(screen->hwdata);
				screen->hwdata = NULL;
				return -1;
			} else {
				UnLockBitMap(screen->hwdata->lock);
				screen->hwdata->lock = NULL;
			}
			D(bug("after lock\n"));
			screen->pitch = pitch;
			this->UpdateRects = CGX_NormalUpdate;
			return 0;
		}

		if ( !(screen->hwdata->lock = LockBitMapTags(SDL_RastPort->BitMap,
													 LBMI_BASEADDRESS, (ULONG) & screen->pixels,
													 LBMI_BYTESPERROW, (ULONG) & pitch, TAG_DONE))) {
			free(screen->hwdata);
			screen->hwdata = NULL;
			screen->hwdata->lock = NULL;
			return -1;
		} else {
			UnLockBitMap(screen->hwdata->lock);
			screen->hwdata->lock = NULL;
		}

		this->UpdateRects = (void (*)(_THIS, int numrects, SDL_Rect *rects))CGX_FlipHWSurface;
		screen->pitch = pitch;

		D(bug("HWSURFACE created\n"));
		D(bug("Accel video image configured (%lx, pitch %ld).\n", screen->pixels, screen->pitch));
		return 0;
	}

	/* Large mode buffers must return to Exec on a mode switch. Allocating
	 * these in libnix's general heap lets small UI/history allocations pin
	 * freed multi-megabyte blocks during repeated window/fullscreen changes.
	 * CGX_DestroyImage owns this storage; generic SDL surface code never does.
	 */
        screen->pixels = AllocVec( (screen->h) * screen->pitch, MEMF_PUBLIC );

	if ( screen->pixels == NULL ) {
		SDL_OutOfMemory();
		return (-1);
	}

	SDL_Ximage = screen->pixels;

	if ( SDL_Ximage == NULL ) {
		SDL_SetError("Couldn't create XImage");
		return (-1);
	}

	this->UpdateRects = CGX_NormalUpdate;

	return (0);
}

// Release bitmap locks before returning screen buffers or ordinary storage.
void CGX_DestroyImage( _THIS, SDL_Surface *screen )
{
    if ( screen && screen->hwdata && screen->hwdata->lock )
    {
        CGX_UnlockHWSurface( this, screen );
    }
    if ( this->hidden->dbuffer == 1 )
    {
        SDL_AmigaReleasePages( this );
    }
    else if ( this->hidden->bmap )
    {
        FreeBitMap( this->hidden->bmap );
        this->hidden->bmap = NULL;
    }
	if ( SDL_Ximage) {
		FreeVec( SDL_Ximage );
		SDL_Ximage = NULL;
	}
	if ( screen ) {

		screen->pixels = NULL;
		if ( screen->hwdata ) {
			free(screen->hwdata);
			screen->hwdata = NULL;
		}
	}
}

#endif

/* This is a hack to see whether this system has more than 1 CPU */
static int num_CPU(void) {
	return 1;
}

#if 1

int CGX_ResizeImage(_THIS, SDL_Surface *screen, Uint32 flags) {
	int retval;

	D(bug("Calling ResizeImage(%lx,%lx)\n", this, screen));
	CGX_DestroyImage(this, screen);
	D(bug("after Destroy Image(%lx,%lx)\n", this, screen));

	if ( flags & SDL_OPENGL ) {  /* No image when using GL */
		retval = 0;
	} else {
        if ( !this->hidden->dbscrollscreen )
        {
            screen->flags = (screen->flags & ~SDL_DOUBLEBUF) | (flags & SDL_DOUBLEBUF);
        }
		retval = CGX_SetupImage(this, screen);
		/* We support asynchronous blitting on the display */
		if ( flags & SDL_ASYNCBLIT ) {
			if ( num_CPU() > 1 ) {
				screen->flags |= SDL_ASYNCBLIT;
			}
		}
	}

	return (retval);
}

#endif

int CGX_AllocHWSurface(_THIS, SDL_Surface *surface) {
	D(bug("Alloc HW surface...%ld x %ld x %ld!\n", surface->w, surface->h, this->hidden->depth));

	if ( surface == SDL_VideoSurface) {
		D(bug("Allocation skipped, it's system one!\n"));
		return 0;
	}

	if ( !surface->hwdata ) {
		if ( !(surface->hwdata = malloc(sizeof(struct private_hwdata))))
			return -1;
	}

	surface->hwdata->mask = NULL;
	surface->hwdata->lock = NULL;
	surface->hwdata->videodata = this;
	surface->hwdata->allocated = 0;

    // Match the backing bitmap. RGB16PC displays use CPU-order RGB565 for SDL locks.
    struct BitMap *backing = this->hidden->bmap;
    struct BitMap *friend_bitmap = backing ? backing : SDL_Display->RastPort.BitMap;
    struct BitMap *bitmap = AllocBitMap( surface->w, surface->h, this->hidden->depth,
                                        BMF_MINPLANES, friend_bitmap );
    if ( bitmap && backing && GetCyberMapAttr( bitmap, CYBRMATTR_PIXFMT ) !=
                              GetCyberMapAttr( backing, CYBRMATTR_PIXFMT ) )
    {
        FreeBitMap( bitmap );
        bitmap = NULL;
    }
    surface->hwdata->bmap = bitmap;
    if ( bitmap )
    {

		surface->hwdata->allocated = 1;
		surface->flags |= SDL_HWSURFACE;
		D(bug("...OK\n"));

		return 0;
	} else {
		free(surface->hwdata);
		surface->hwdata = NULL;
	}

	return (-1);
}

void CGX_FreeHWSurface(_THIS, SDL_Surface *surface) {

	if ( surface && surface != SDL_VideoSurface && surface->hwdata ) {
		D(bug("Free hw surface.\n"));

		if ( surface->hwdata->mask )
			free(surface->hwdata->mask);

		if ( surface->hwdata->bmap && surface->hwdata->allocated )
			FreeBitMap(surface->hwdata->bmap);

		free(surface->hwdata);
		surface->hwdata = NULL;
		surface->pixels = NULL;
		D(bug("end of free hw surface\n"));
	}
	return;
}

int CGX_LockHWSurface(_THIS, SDL_Surface *surface) {

	if ( surface->hwdata ) {
//		D(bug("Locking a bitmap...\n"));
		if ( !surface->hwdata->lock ) {
			Uint32 pitch;
			if ( surface->hwdata->bmap ) {
				if ( !(surface->hwdata->lock = LockBitMapTags(surface->hwdata->bmap,
															  LBMI_BASEADDRESS, (ULONG) & surface->pixels,
															  LBMI_BYTESPERROW, (ULONG) & pitch, TAG_DONE)))
					return -1;
			} else {
				if ( !(surface->hwdata->lock = LockBitMapTags(SDL_RastPort->BitMap,
															  LBMI_BASEADDRESS, (ULONG) & surface->pixels,
															  LBMI_BYTESPERROW, (ULONG) & pitch, TAG_DONE)))
					return -1;
			}
// surface->pitch e' a 16bit!

			surface->pitch = pitch;
			if ( this->hidden->dbscrollscreen == 1 ) {
				if ( this->hidden->dbpos )
					surface->pixels += pitch * this->hidden->dbheight;
			}

			//if(currently_fullscreen&&surface==SDL_VideoSurface)
			//{
			//	surface->pixels=((char *)surface->pixels)+(surface->pitch*(/*SDL_Window->BorderTop + */SDL_Window->TopEdge)+
			//		surface->format->BytesPerPixel*(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge));
			//
			//}

		} D(else bug("Already locked!!!\n"));
	}
	return (0);
}

void CGX_UnlockHWSurface(_THIS, SDL_Surface *surface) {
	if ( surface->hwdata && surface->hwdata->lock ) {
		UnLockBitMap(surface->hwdata->lock);
		surface->hwdata->lock = NULL;
		//surface->pixels=0xdeadbeef;
	}
}

// Exchange the visible and writable pages without a full-frame blit.
int CGX_FlipHWSurface( _THIS, SDL_Surface *surface )
{
    if ( !surface || !surface->hwdata || surface->locked || surface->hwdata->lock )
    {
        SDL_SetError( "Unlock the display before flipping" );
        return -1;
    }
    if ( this->hidden->dbuffer == 1 )
    {
        if ( !SDL_AmigaSwapPages( this ) )
        {
            SDL_SetError( "Intuition refused the screen buffer exchange" );
            return -1;
        }
        surface->hwdata->bmap = this->hidden->bmap;
        // The next SDL_LockSurface obtains the new page address and pitch.
        surface->pixels = NULL;
        return 0;
    }
    if ( this->hidden->dbscrollscreen )
    {
        this->hidden->dbpos ^= 1;
        surface->hwdata->bmap = this->hidden->dbpos ? SDL_Display->RastPort.BitMap : &this->hidden->dbitmap;
        SDL_Display->ViewPort.RasInfo->RyOffset = this->hidden->dbpos ? this->hidden->dbheight : 0;
        ScrollVPort( &SDL_Display->ViewPort );
        return 0;
    }
    SDL_SetError( "No double-buffered display" );
    return -1;
}

/* Byte-swap the pixels in the display image */
static void CGX_SwapAllPixels(SDL_Surface *screen) {
	int x, y;

	switch ( screen->format->BytesPerPixel ) {
		case 2: {
			Uint16 *spot;
			for ( y = 0; y < screen->h; ++y ) {
				spot = (Uint16 * )((Uint8 *)screen->pixels +
								   y * screen->pitch);
				for ( x = 0; x < screen->w; ++x, ++spot ) {
					*spot = SDL_Swap16(*spot);
				}
			}
		}
			break;

		case 4: {
			Uint32 *spot;
			for ( y = 0; y < screen->h; ++y ) {
				spot = (Uint32 * )((Uint8 *)screen->pixels +
								   y * screen->pitch);
				for ( x = 0; x < screen->w; ++x, ++spot ) {
					*spot = SDL_Swap32(*spot);
				}
			}
		}
			break;

		default:
			/* should never get here */
			break;
	}
}

static void CGX_SwapPixels(SDL_Surface *screen, int numrects, SDL_Rect *rects) {
	int i;
	int x, minx, maxx;
	int y, miny, maxy;

	switch ( screen->format->BytesPerPixel ) {
		case 2: {
			Uint16 *spot;
			for ( i = 0; i < numrects; ++i ) {
				minx = rects[i].x;
				maxx = rects[i].x + rects[i].w;
				miny = rects[i].y;
				maxy = rects[i].y + rects[i].h;
				for ( y = miny; y < maxy; ++y ) {
					spot = (Uint16 * )((Uint8 *)screen->pixels +
									   y * screen->pitch + minx * 2);
					for ( x = minx; x < maxx; ++x, ++spot ) {
						*spot = SDL_Swap16(*spot);
					}
				}
			}
		}
			break;

		case 4: {
			Uint32 *spot;
			for ( i = 0; i < numrects; ++i ) {
				minx = rects[i].x;
				maxx = rects[i].x + rects[i].w;
				miny = rects[i].y;
				maxy = rects[i].y + rects[i].h;
				for ( y = miny; y < maxy; ++y ) {
					spot = (Uint32 * )((Uint8 *)screen->pixels +
									   y * screen->pitch + minx * 4);
					for ( x = minx; x < maxx; ++x, ++spot ) {
						*spot = SDL_Swap32(*spot);
					}
				}
			}
		}
			break;

		default:
			/* should never get here */
			break;
	}
}

#ifdef __SASC

#define USE_WPA WritePixelArray
#else

void USE_WPA(char *a, int b, int c, int d, struct RastPort *e, int f, int g, int h, int i, Uint32 l) {
	WritePixelArray(a, b, c, d, e, f, g, h, i, l);
}

#endif

static void CGX_FakeUpdate(_THIS, int numrects, SDL_Rect *rects) {
}


// Apply RGB ramps to a bounded scanline buffer without modifying client pixels.
static void present_gamma( _THIS, int count, SDL_Rect *rects )
{
    SDL_Surface *screen = this->screen;
    struct RastPort source;
    InitRastPort( &source );
    source.BitMap = this->hidden->bmap;
    for ( int i = 0; i < count; ++i )
    {
        SDL_Rect rect = rects[i];
        int right = SDL_min( screen->w, rect.x + rect.w );
        int bottom = SDL_min( screen->h, rect.y + rect.h );
        for ( int y = SDL_max( rect.y, 0 ); y < bottom; ++y )
        {
            for ( int x = SDL_max( rect.x, 0 ); x < right; )
            {
                Uint8 rgb[128][3];
                int n = right - x;
                if ( n > 128 )
                {
                    n = 128;
                }
                if ( source.BitMap && !screen->hwdata->lock )
                {
                    ReadPixelArray( rgb, 0, 0, sizeof( rgb ), &source, x, y, n, 1, RECTFMT_RGB );
                }
                else
                {
                    int bytes = screen->format->BytesPerPixel;
                    Uint8 *p = (Uint8 *)screen->pixels + y * screen->pitch + x * bytes;
                    for ( int k = 0; k < n; ++k, p += bytes )
                    {
                        Uint32 pixel = 0;
                        memcpy( (Uint8 *)&pixel + sizeof( pixel ) - bytes, p, bytes );
                        SDL_GetRGB( pixel, screen->format, &rgb[k][0], &rgb[k][1], &rgb[k][2] );
                    }
                }
                for ( int k = 0; k < n; ++k )
                {
                    for ( int c = 0; c < 3; ++c )
                    {
                        rgb[k][c] = this->gamma[256*c+rgb[k][c]] >> 8;
                    }
                }
                WritePixelArray( rgb, 0, 0, sizeof( rgb ), SDL_RastPort, x, y, n, 1, RECTFMT_RGB );
                x += n;
            }
        }
    }
}

// Present native software pixels through the window layer, respecting its clipping.
static void present_native( _THIS, int count, const SDL_Rect *rects )
{
    SDL_Surface *screen = this->screen;
    struct RenderInfo source = { screen->pixels, screen->pitch, 0, this->hidden->native_rgb_format };
    for ( int i = 0; i < count; ++i )
    {
        const SDL_Rect *r = &rects[i];
        if ( !r->w || !r->h )
        {
            continue;
        }
        if ( screen->pitch <= 32767 )
        {
            p96WritePixelArray( &source, r->x, r->y, SDL_RastPort, r->x, r->y, r->w, r->h );
        }
        else
        {
            // Picasso96 uses a signed 16-bit stride. Submit wide surfaces one row at a time.
            source.BytesPerRow = 0;
            for ( int y = r->y; y < r->y + r->h; ++y )
            {
                source.Memory = (Uint8 *)screen->pixels + y * screen->pitch;
                p96WritePixelArray( &source, r->x, 0, SDL_RastPort, r->x, y, r->w, 1 );
            }
        }
    }
}

// Update the requested rectangles of the display.
static void CGX_NormalUpdate( _THIS, int numrects, SDL_Rect *rects )
{
	int i, format, customroutine = 0;
	unsigned char *bm_address;
	Uint32 destpitch;
	unsigned long handle;
#ifndef USE_CGX_WRITELUTPIXEL
	int bpp;

#endif
    if ( !SDL_Window )
    {
        return;
    }
    if ( this->hidden->gamma_active && this->screen->format->BitsPerPixel >= 15 &&
         !(this->screen->flags & (SDL_OPENGL | SDL_DOUBLEBUF)) )
    {
        present_gamma( this, numrects, rects );
        return;
    }
    if ( this->hidden->native_rgb_format )
    {
        present_native( this, numrects, rects );
        return;
    }
	if ( this->screen->flags & SDL_HWSURFACE ) {
		if ( this->screen->hwdata->lock ) // if there is a lock(only sdl_benchmark i see do this) we need release the look before call bltbitmaprastport
		{
			UnLockBitMap(this->screen->hwdata->lock);

			for ( i = 0; i < numrects; ++i ) {
				if ( !rects[i].w ) { /* Clipped? */
					continue;
				}
				BltBitMapRastPort(this->hidden->bmap, rects[i].x, rects[i].y,
								  SDL_RastPort, rects[i].x, rects[i].y,
								  rects[i].w, rects[i].h, 0xc0);
			}
			this->screen->hwdata->lock = LockBitMapTags(this->hidden->bmap, LBMI_BASEADDRESS, (ULONG) & this->screen->pixels,
														LBMI_BYTESPERROW, (ULONG) & destpitch, TAG_DONE);
			return;
		}
		for ( i = 0; i < numrects; ++i ) {
			if ( !rects[i].w ) { /* Clipped? */
				continue;
			}
			if ( this->hidden->bmap )
				BltBitMapRastPort(this->hidden->bmap, rects[i].x, rects[i].y,
								  SDL_RastPort, rects[i].x, rects[i].y,
								  rects[i].w, rects[i].h, 0xc0);
		}


		return;
	}
#ifdef APOLLO_BLITDBG
	printf("CGX_NormalUpdate: Screen Flags %x format BPP %d software swap pixels\n",this->screen->flags,this->screen->format->BytesPerPixel);
#endif

	//if(this->hidden->same_format && !use_picasso96  && !this->hidden->swap_bytes)
	//{
	//	format=RECTFMT_RAW;
	//}
	//else
	switch ( this->screen->format->BytesPerPixel ) {
		case 4:
			if ( this->screen->format->Rmask == 0xff0000 )
				format = RECTFMT_ARGB;
			else
				format = RECTFMT_RGBA;
			//customroutine=1;
			break;
		case 3:
			format = RECTFMT_RGB;
			break;
		case 2:
			//format=RECTFMT_RGBA;
			customroutine = 1;
			break;
		case 1:
//			D(bug("soft depth: 8 hardbpp: %ld\n",this->hidden->depth));
			if ( this->hidden->depth > 8 ) {
#ifndef USE_CGX_WRITELUTPIXEL
				if(this->hidden->depth>32)
					customroutine=4;
				else if(this->hidden->depth>16)
				{
					bpp=this->hidden->BytesPerPixel; // That one is the only one that needs bpp
					customroutine=2; // The slow one!
				}
				else
					customroutine=3;
#else

				customroutine = 2;
#endif

//				format=RECTFMT_LUT8;   Vecchia funzione x usare la WritePixelArray.
			} else
				customroutine = 1;
			break;
		default:
			D(bug("Unable to blit this surface!\n"));
			return;
	}

	/* Check for endian-swapped X server, swap if necessary (VERY slow!) */
	//if ( swap_pixels &&
	//     ((this->screen->format->BytesPerPixel%2) == 0) ) {
	//	D(bug("Software Swapping! SLOOOW!\n"));
	//	CGX_SwapPixels(this->screen, numrects, rects);
	//	for ( i=0; i<numrects; ++i ) {
	//		if ( ! rects[i].w ) { /* Clipped? */
	//			continue;
	//		}
	//		USE_WPA(this->screen->pixels,rects[i].x, rects[i].y,this->screen->pitch,
	//				SDL_RastPort,SDL_Window->BorderLeft+rects[i].x,SDL_Window->BorderTop+rects[i].y,
	//				rects[i].w,rects[i].h,format);
	//	}
	//	CGX_SwapPixels(this->screen, numrects, rects);
	//}
	//else
	if ( customroutine == 2 ) {
#ifdef USE_CGX_WRITELUTPIXEL
		for ( i = 0; i < numrects; ++i ) {
			if ( !rects[i].w ) { /* Clipped? */
				continue;
			}
//			WLPA(this->screen,&rects[i],SDL_RastPort,SDL_XPixels,SDL_Window);

			WLUT(this->screen->pixels, rects[i].x, rects[i].y, this->screen->pitch,
				 SDL_RastPort, SDL_XPixels,/*SDL_Window->BorderLeft+*/rects[i].x,/*SDL_Window->BorderTop+*/rects[i].y,
				 rects[i].w, rects[i].h, CTABFMT_XRGB8);

		}
#else


		if(handle=LockBitMapTags(SDL_RastPort->BitMap,LBMI_BASEADDRESS,&bm_address,
								LBMI_BYTESPERROW,&destpitch,TAG_DONE))
		{
			int srcwidth;
			unsigned char *destbase;
			register int j,k,t;
			register unsigned char *mask,*dst;
			register unsigned char *src,*dest;

// Aggiungo il bordo della finestra se sono fullscreen.
			if(currently_fullscreen)
				destbase=bm_address;
			else
				destbase=bm_address+(SDL_Window->TopEdge/*+SDL_Window->BorderTop*/)*destpitch+(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge)*this->hidden->BytesPerPixel;

			for ( i=0; i<numrects; ++i )
			{
				srcwidth=rects[i].w;

				if ( !srcwidth ) { /* Clipped? */
					continue;
				}

				dest=destbase+rects[i].x*this->hidden->BytesPerPixel;
				dest+=(rects[i].y*destpitch);
				src=((char *)(this->screen->pixels))+rects[i].x;
				src+=(rects[i].y*this->screen->pitch);

				for(j=rects[i].h;j;--j)
				{
					dst=dest;
// SLOW routine, used for 8->24 bit mapping
					for(k=0;k<srcwidth;k++)
					{
						mask=(unsigned char *)(&SDL_XPixels[src[k]]);
						for(t=0;t<bpp;t++)
						{
							dst[t]=mask[t];
						}
						dst+=bpp;
					}
					src+=this->screen->pitch;
					dest+=destpitch;
				}
			}
			UnLockBitMap(handle);
		}
	}
	else if (customroutine==3)
	{
		unsigned char *bm_address;
		Uint32	destpitch;
		APTR handle;

		if(handle=LockBitMapTags(SDL_RastPort->BitMap,LBMI_BASEADDRESS,&bm_address,
								LBMI_BYTESPERROW,&destpitch,TAG_DONE))
		{
			int srcwidth;
			unsigned char *destbase;
			register int j,k;
			register unsigned char *src,*dest;
			register Uint16 *destl,*srcl;

			if(currently_fullscreen)
				destbase=bm_address;
			else
				destbase=bm_address+(SDL_Window->TopEdge/*+SDL_Window->BorderTop*/)*destpitch+(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge)*this->hidden->BytesPerPixel;

			for ( i=0; i<numrects; ++i )
			{
				srcwidth=rects[i].w;

				if ( !srcwidth ) { /* Clipped? */
					continue;
				}

				dest=destbase+rects[i].x*this->hidden->BytesPerPixel;
				dest+=(rects[i].y*destpitch);
				src=((char *)(this->screen->pixels))+rects[i].x;
				src+=(rects[i].y*this->screen->pitch);

// This is the fast, well not too slow, remapping code for 16bit displays

				for(j=rects[i].h;j;--j)
				{
					destl=(Uint16 *)dest;

					for(k=0;k<srcwidth;k++)
					{
						srcl=(Uint16 *)&SDL_XPixels[src[k]];
						*destl=*srcl;
						destl++;
					}
					src+=this->screen->pitch;
					dest+=destpitch;
				}
			}
			UnLockBitMap(handle);
		}
	}
	else if (customroutine==4)
	{
		unsigned char *bm_address;
		Uint32	destpitch;
		APTR handle;

		if(handle=LockBitMapTags(SDL_RastPort->BitMap,LBMI_BASEADDRESS,&bm_address,
								LBMI_BYTESPERROW,&destpitch,TAG_DONE))
		{
			int srcwidth;
			unsigned char *destbase;
			register int j,k;
			register unsigned char *src,*dest;
			register Uint32 *destl,*srcl;

			if(currently_fullscreen)
				destbase=bm_address;
			else
				destbase=bm_address+(SDL_Window->TopEdge/*+SDL_Window->BorderTop*/)*destpitch+(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge)*this->hidden->BytesPerPixel;

			for ( i=0; i<numrects; ++i )
			{
				srcwidth=rects[i].w;

				if ( !srcwidth ) { /* Clipped? */
					continue;
				}

				dest=destbase+rects[i].x*this->hidden->BytesPerPixel;
				dest+=(rects[i].y*destpitch);
				src=((char *)(this->screen->pixels))+rects[i].x;
				src+=(rects[i].y*this->screen->pitch);

// This is the fast, well not too slow, remapping code for 32bit displays

				for(j=rects[i].h;j;--j)
				{
					destl=(Uint32 *)dest;

					for(k=0;k<srcwidth;k++)
					{
						srcl=(Uint32 *)&SDL_XPixels[src[k]];
						*destl=*srcl;
						destl++;
					}
					src+=this->screen->pitch;
					dest+=destpitch;
				}
			}
			UnLockBitMap(handle);
		}
#endif
	} else if ( customroutine ) {
		unsigned char *bm_address;
		Uint32 destpitch;
		APTR handle;

//		D(bug("Using customroutine!\n"));
#ifdef APOLLO_BLITDBG
		{
		 int tst1 = (this->hidden->bmap) ? 1 : 0 ;
		 int tst2 = (this->hidden->swap_bytes) ? 1 : 0;

		 printf("CGX_NormalUpdate 16 Bit hiddenbmap %d swapbytes %d\n",tst1,tst2);
		}
#endif
		if ( !this->hidden->bmap ) {
			handle = LockBitMapTags(SDL_RastPort->BitMap, LBMI_BASEADDRESS, (ULONG) & bm_address,
									LBMI_BYTESPERROW, (ULONG) & destpitch, TAG_DONE);
			if ( !handle )return;

		} else {
			for ( i = 0; i < numrects; ++i ) {
				if ( !rects[i].w ) { /* Clipped? */
					continue;
				}

				BltBitMapRastPort(this->hidden->bmap, rects[i].x, rects[i].y,
								  SDL_RastPort,/*SDL_Window->BorderLeft+*/rects[i].x,/*SDL_Window->BorderTop+*/rects[i].y,
								  rects[i].w, rects[i].h, 0xc0);
			}
			return;
		}

		{
			unsigned char *destbase;
			register int j, srcwidth;
			register unsigned char *src, *dest;
			//UnLockBitMap(handle);
// Aggiungo il bordo della finestra se sono fullscreen.
			if ( currently_fullscreen)
				destbase = bm_address;
			else
				destbase = bm_address + (SDL_Window->TopEdge + SDL_Window->BorderTop) * destpitch + (SDL_Window->BorderLeft + SDL_Window->LeftEdge) * this->screen->format->BytesPerPixel;

			for ( i = 0; i < numrects; ++i ) {
				srcwidth = rects[i].w;

				if ( !srcwidth ) { /* Clipped? */
					continue;
				}

				dest = destbase + rects[i].x * this->screen->format->BytesPerPixel;
				dest += (rects[i].y * destpitch);
				src = ((char *)(this->screen->pixels)) + rects[i].x * this->screen->format->BytesPerPixel;
				src += (rects[i].y * this->screen->pitch);

				srcwidth *= this->screen->format->BytesPerPixel;

//				D(bug("Rects: %ld,%ld %ld,%ld Src:%lx Dest:%lx\n",rects[i].x,rects[i].y,rects[i].w,rects[i].h,src,dest));

				for ( j = rects[i].h; j; --j ) {

					if ( this->hidden->swap_bytes ) {
						bcopy_swap2(dest, src, srcwidth);
					} else {
						memcpy(dest, src, srcwidth);
					}
					src += this->screen->pitch;
					dest += destpitch;
				}
			}

			UnLockBitMap(handle);

//			D(bug("Rectblit addr: %lx pitch: %ld rects:%ld srcptr: %lx srcpitch: %ld\n",bm_address,destpitch,numrects,this->screen->pixels,this->screen->pitch));
		}
	} else {
#ifdef APOLLO_BLITDBG
		{
		 printf("CGX_NormalUpdate 24/32 Bit WPA\n");
		}
#endif

		for ( i = 0; i < numrects; ++i ) {
			if ( !rects[i].w ) { /* Clipped? */
				continue;
			}
			USE_WPA(this->screen->pixels, rects[i].x, rects[i].y, this->screen->pitch,
					SDL_RastPort,/*SDL_Window->BorderLeft+*/rects[i].x,/*SDL_Window->BorderTop+*/rects[i].y,
					rects[i].w, rects[i].h, format);
		}
	}
}

// need on toggle fullscreen
void CGX_RefreshDisplay(_THIS) {
    if ( !SDL_Window )
    {
        return;
    }
    if ( this->hidden->gamma_active && this->screen->format->BitsPerPixel >= 15 &&
         !(this->screen->flags & (SDL_OPENGL | SDL_DOUBLEBUF)) )
    {
        SDL_Rect area = { 0, 0, this->screen->w, this->screen->h };
        present_gamma( this, 1, &area );
        return;
    }
	int i, format, customroutine = 0;

	unsigned char *bm_address;
	Uint32 destpitch;
	unsigned long handle;
#ifndef USE_CGX_WRITELUTPIXEL
	int bpp;
#endif
	/* Don't refresh a display that doesn't have an image (like GL) */
	if ( !SDL_Ximage) {
		return;
	}
    if ( this->hidden->native_rgb_format )
    {
        SDL_Rect area = { 0, 0, this->screen->w, this->screen->h };
        present_native( this, 1, &area );
        return;
    }
	if ( this->screen->flags & SDL_HWSURFACE ) {
		if ( this->screen->hwdata->lock ) {
			UnLockBitMap(this->screen->hwdata->lock);
			BltBitMapRastPort(this->hidden->bmap, 0, 0,
							  SDL_Window->RPort, 0, 0,
							  this->screen->w, this->screen->h, 0xc0);

			this->screen->hwdata->lock = LockBitMapTags(this->hidden->bmap, LBMI_BASEADDRESS, (ULONG) & this->screen->pixels,
														LBMI_BYTESPERROW, (ULONG) & destpitch, TAG_DONE);
			return;
		}
		if ( this->hidden->bmap )
			BltBitMapRastPort(this->hidden->bmap, 0, 0,
							  SDL_Window->RPort, 0, 0,
							  this->screen->w, this->screen->h, 0xc0);
		return;
	}
#ifdef APOLLO_BLITDBG
	printf("CGX_RefreshDisplay: Screen Flags %x format BPP %d software swap pixels\n",this->screen->flags,this->screen->format->BytesPerPixel);
#endif
	/*if(this->hidden->same_format && !use_picasso96)
	{
		format=RECTFMT_RAW;
	}
	else */switch ( this->screen->format->BytesPerPixel ) {
		case 4:
			if ( this->screen->format->Rmask == 0x00ff00 )
				format = RECTFMT_RAW; //RECTFMT_BGRA; (BGRA not supported by CGX)
			else if ( this->screen->format->Rmask == 0xff0000 )
				format = RECTFMT_ARGB;
			else
				format = RECTFMT_RGBA;
			break;
		case 3:
			format = RECTFMT_RGB;
			break;
		case 2:
			//format=RECTFMT_RGB;
			customroutine = 1;
			break;
		case 1:
//			D(bug("soft depth: 8 hardbpp: %ld\n",this->hidden->depth));
			if ( this->hidden->depth > 8 ) {
#ifndef USE_CGX_WRITELUTPIXEL
				if(this->hidden->depth>32)
					customroutine=4;
				else if(this->hidden->depth>16)
				{
					bpp=this->hidden->BytesPerPixel; // That one is the only one that needs bpp
					customroutine=2; // The slow one!
				}
				else
					customroutine=3;
#else

				customroutine = 2;
#endif
//				format=RECTFMT_LUT8;
			} else
				customroutine = 1;
			break;

	}

	/* Check for endian-swapped X server, swap if necessary */
	if ( swap_pixels &&
		 ((this->screen->format->BytesPerPixel % 2) == 0)) {
		CGX_SwapAllPixels(this->screen);
		USE_WPA(this->screen->pixels, 0, 0, this->screen->pitch,
				SDL_RastPort, 0/*SDL_Window->BorderLeft*/, 0/*SDL_Window->BorderTop*/,
				this->screen->w, this->screen->h, format);
		CGX_SwapAllPixels(this->screen);
	} else if ( customroutine == 2 ) {
#ifdef USE_CGX_WRITELUTPIXEL
		WLUT(this->screen->pixels, 0, 0, this->screen->pitch,
			 SDL_RastPort, SDL_XPixels, 0/*SDL_Window->BorderLeft*/, 0/*SDL_Window->BorderTop*/,
			 this->screen->w, this->screen->h, CTABFMT_XRGB8);
#else
		unsigned char *bm_address;
		Uint32	destpitch;
		APTR handle;

		if(handle=LockBitMapTags(SDL_RastPort->BitMap,LBMI_BASEADDRESS,(ULONG)&bm_address,
								LBMI_BYTESPERROW,(ULONG)&destpitch,TAG_DONE))
		{
			register int j,k,t;
			register unsigned char *mask,*dst;
			register unsigned char *src,*dest;

// Aggiungo il bordo della finestra se sono fullscreen.
			if(!currently_fullscreen)
				dest=bm_address+(SDL_Window->TopEdge/*+SDL_Window->BorderTop*/)*destpitch+(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge)*this->hidden->BytesPerPixel;
			else
				dest=bm_address;

			src=this->screen->pixels;

			for(j=this->screen->h;j;--j)
			{
				dst=dest;
// SLOW routine, used for 8->24 bit mapping
				for(k=0;k<this->screen->w;k++)
				{
					mask=(unsigned char *)(&SDL_XPixels[src[k]]);
					for(t=0;t<bpp;t++)
					{
						dst[t]=mask[t];
					}
					dst+=bpp;
				}
				src+=this->screen->pitch;
				dest+=destpitch;
			}
			UnLockBitMap(handle);
		}
	}
	else if (customroutine==3)
	{
		unsigned char *bm_address;
		Uint32	destpitch;
		APTR handle;

		if(handle=LockBitMapTags(SDL_RastPort->BitMap,LBMI_BASEADDRESS,(ULONG)&bm_address,
								LBMI_BYTESPERROW,(ULONG)&destpitch,TAG_DONE))
		{
			register int j,k;
			register unsigned char *src,*dest;
			register Uint16 *destl,*srcl;

			if(!currently_fullscreen)
				dest=bm_address+(SDL_Window->TopEdge/*+SDL_Window->BorderTop*/)*destpitch+(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge)*this->hidden->BytesPerPixel;
			else
				dest=bm_address;

			src=this->screen->pixels;

// This is the fast, well not too slow, remapping code for 16bit displays

			for(j=this->screen->h;j;--j)
			{
				destl=(Uint16 *)dest;

				for(k=0;k<this->screen->w;k++)
				{
					srcl=(Uint16 *)&SDL_XPixels[src[k]];
					*destl=*srcl;
					destl++;
				}
				src+=this->screen->pitch;
				dest+=destpitch;
			}
			UnLockBitMap(handle);
		}
	}
	else if (customroutine==4)
	{
		unsigned char *bm_address;
		Uint32	destpitch;
		APTR handle;

		if(handle=LockBitMapTags(SDL_RastPort->BitMap,LBMI_BASEADDRESS,(ULONG)&bm_address,
								LBMI_BYTESPERROW,(ULONG)&destpitch,TAG_DONE))
		{
			register int j,k;
			register unsigned char *src,*dest;
			register Uint32 *destl,*srcl;

			if(!currently_fullscreen)
				dest=bm_address+(SDL_Window->TopEdge/*+SDL_Window->BorderTop*/)*destpitch+(/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge)*this->hidden->BytesPerPixel;
			else
				dest=bm_address;

			src=this->screen->pixels;

// This is the fast, well not too slow, remapping code for 32bit displays

			for(j=this->screen->h;j;--j)
			{
				destl=(Uint32 *)dest;

				for(k=0;k<this->screen->w;k++)
				{
					srcl=(Uint32 *)&SDL_XPixels[src[k]];
					*destl=*srcl;
					destl++;
				}
				src+=this->screen->pitch;
				dest+=destpitch;
			}
			UnLockBitMap(handle);
		}
#endif
	} else if ( customroutine ) {
		unsigned char *bm_address;
		Uint32 destpitch;
		APTR handle;
		if ( !this->hidden->bmap ) {
			handle = LockBitMapTags(SDL_RastPort->BitMap, LBMI_BASEADDRESS, (ULONG) & bm_address,
									LBMI_BYTESPERROW, (ULONG) & destpitch, TAG_DONE);
			if ( !handle )return;

		} else {
			BltBitMapRastPort(this->hidden->bmap, 0, 0,
							  SDL_RastPort,/*SDL_Window->BorderLeft+*/0,/*SDL_Window->BorderTop+*/0,
							  this->screen->w, this->screen->h, 0xc0);

			return;
		}
		{
			register int j;
			register unsigned char *src, *dest;

			if ( !currently_fullscreen)
				dest = bm_address + (SDL_Window->TopEdge/*+SDL_Window->BorderTop*/) * destpitch + (/*SDL_Window->BorderLeft+*/SDL_Window->LeftEdge) * this->screen->format->BytesPerPixel;
			else
				dest = bm_address;

			src = this->screen->pixels;

//			D(bug("addr: %lx pitch: %ld src:%lx srcpitch: %ld\n",dest,destpitch,this->screen->pixels,this->screen->pitch));

			if ( this->screen->pitch == destpitch ) {
				memcpy(dest, src, this->screen->pitch * this->screen->h);
			} else {
				for ( j = this->screen->h; j; --j ) {
					memcpy(dest, src, this->screen->pitch);
					src += this->screen->pitch;
					dest += destpitch;
				}
			}

			UnLockBitMap(handle);
		}
	} else {
		USE_WPA(this->screen->pixels, 0, 0, this->screen->pitch,
				SDL_RastPort, 0 /*SDL_Window->BorderLeft*/, 0/*SDL_Window->BorderTop*/,
				this->screen->w, this->screen->h, format);
	}

}
