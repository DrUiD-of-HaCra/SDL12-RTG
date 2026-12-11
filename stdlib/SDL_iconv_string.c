/*
    SDL - Simple DirectMedia Layer
    Copyright (C) 1997-2006 Sam Lantinga

    This library is free software; you can redistribute it and/or
    modify it under the terms of the GNU Lesser General Public
    License as published by the Free Software Foundation; either
    version 2.1 of the License, or (at your option) any later version.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Lesser General Public License for more details.

    You should have received a copy of the GNU Lesser General Public
    License along with this library; if not, write to the Free Software
    Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA

    Sam Lantinga
    slouken@libsdl.org
*/
#include "SDL_config.h"

#include "SDL_stdinc.h"

// Convert a complete string into storage owned by the calling runtime.
char *SDL_iconv_string( const char *tocode, const char *fromcode, const char *inbuf, size_t inbytesleft )
{
    const size_t max_capacity = (size_t)-1 - 4;
    size_t capacity = inbytesleft > 4 ? inbytesleft : 4;
    SDL_iconv_t cd;
    char *string;
    char *out;
    size_t available = capacity;

    if ( capacity > max_capacity || (!inbuf && inbytesleft) )
    {
        return NULL;
    }
    cd = SDL_iconv_open( tocode, fromcode );
    if ( cd == (SDL_iconv_t)-1 )
    {
        cd = SDL_iconv_open( tocode && *tocode ? tocode : "UTF-8",
                             fromcode && *fromcode ? fromcode : "UTF-8" );
    }
    if ( cd == (SDL_iconv_t)-1 )
    {
        return NULL;
    }

    string = SDL_malloc( capacity + 4 );
    out = string;
    while ( string && inbytesleft )
    {
        size_t rc = SDL_iconv( cd, &inbuf, &inbytesleft, &out, &available );
        if ( rc == SDL_ICONV_E2BIG )
        {
            size_t used = capacity - available;
            char *larger = NULL;
            if ( capacity < max_capacity )
            {
                capacity = capacity <= max_capacity / 2 ? capacity * 2 : max_capacity;
                larger = SDL_realloc( string, capacity + 4 );
            }
            if ( !larger )
            {
                SDL_free( string );
                string = NULL;
                break;
            }
            string = larger;
            out = string + used;
            available = capacity - used;
        }
        else if ( rc == SDL_ICONV_EILSEQ )
        {
            ++inbuf;
            --inbytesleft;
        }
        else if ( rc == SDL_ICONV_EINVAL || rc == SDL_ICONV_ERROR )
        {
            break;
        }
    }
    if ( string )
    {
        SDL_memset( out, 0, 4 );
    }
    SDL_iconv_close( cd );
    return string;
}
