#include <SDL/SDL.h>
#include <SDL/SDL_syswm.h>
static_assert( SDL_COMPILEDVERSION == 1215, "SDL headers" );

// Exercise all widths through the C++ declarations.
Uint64 swap_values( Uint16 x, Uint32 y, Uint64 z )
{
    return SDL_Swap16( x ) ^ SDL_Swap32( y ) ^ SDL_Swap64( z );
}
