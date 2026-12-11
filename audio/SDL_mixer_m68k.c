/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997-2009 Sam Lantinga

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
#include "SDL_config.h"

/*
	m68k assembly mix routines

	Patrice Mandin
*/

/* Correctness-first replacement for the old inline assembly. The old S8
 * path did not sign-extend destination samples, modified input-only asm
 * operands, and 16-bit paths touched a sample for a one-byte buffer.
 * Match the scalar SDL mixer (division truncates toward zero). */
#if (defined(__m68k__) && !defined(__mcoldfire__)) && defined(__GNUC__)

// Mix U8 samples at the requested volume.
void SDL_MixAudio_m68k_U8( char *dst, char *src, long len, long volume, char *mix8 )
{
    long i;
    if ( !volume )
        return;
    for ( i = 0; i < len; i++ )
    {
        int sample = (((unsigned char)src[i]-128)*volume) / 128 + 128;
        dst[i] = mix8[(unsigned char)dst[i] + sample];
    }
}

// Mix S8 samples at the requested volume.
void SDL_MixAudio_m68k_S8( char *dst, char *src, long len, long volume )
{
    long i;
    if ( !volume )
        return;
    for ( i = 0; i < len; i++ )
    {
        int sample = (signed char)dst[i] + ((signed char)src[i]*volume) / 128;
        if ( sample > 127 )
            sample = 127;
        if ( sample < -128 )
            sample = -128;
        dst[i] = (signed char)sample;
    }
}

// Mix signed 16-bit samples with the requested byte order.
static void Mix16( unsigned char *dst, const unsigned char *src, long len, long volume, int little )
{
    long i;
    if ( !volume )
        return;
    for ( i = 0; i + 1 < len; i += 2 )
    {
        int s = little ? (src[i]|(src[i + 1]<<8)) : ((src[i]<<8)|src[i + 1]);
        int d = little ? (dst[i]|(dst[i + 1]<<8)) : ((dst[i]<<8)|dst[i + 1]);
        int sample;
        if ( s >= 32768 )
            s -= 65536;
        if ( d >= 32768 )
            d -= 65536;
        sample = d + s * volume / 128;
        if ( sample > 32767 )
            sample = 32767;
        if ( sample < -32768 )
            sample = -32768;
        if ( little )
        {
            dst[i] = (unsigned)sample;
            dst[i + 1] = (unsigned)sample >> 8;
        }
        else
        {
            dst[i] = (unsigned)sample >> 8;
            dst[i + 1] = (unsigned)sample;
        }
    }
}

// Mix S16MSB samples at the requested volume.
void SDL_MixAudio_m68k_S16MSB( short *dst, short *src, long len, long volume )
{
    Mix16( (unsigned char *)dst, (unsigned char *)src, len, volume, 0 );
}

// Mix S16LSB samples at the requested volume.
void SDL_MixAudio_m68k_S16LSB( short *dst, short *src, long len, long volume )
{
    Mix16( (unsigned char *)dst, (unsigned char *)src, len, volume, 1 );
}
#endif
