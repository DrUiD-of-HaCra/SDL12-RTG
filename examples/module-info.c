/* SDL12-RTG, LGPL-2.1-or-later. Resolve a named export with the libnix ABI. */
#include <SDL/SDL.h>
#include <stdio.h>

// Call the module's version function while the library handle is open.
int main( void )
{
    void *module = SDL_LoadObject( "SDL12RTG.library" );
    if ( !module )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        return 1;
    }
    const SDL_version *(*get_version)( void ) = SDL_LoadFunction( module, "SDL_Linked_Version" );
    if ( !get_version )
    {
        fprintf( stderr, "%s\n", SDL_GetError( ) );
        SDL_UnloadObject( module );
        return 1;
    }
    const SDL_version *v = get_version( );
    printf( "Linked SDL %u.%u.%u\n", (unsigned)v->major, (unsigned)v->minor, (unsigned)v->patch );
    SDL_UnloadObject( module );
    printf( "SSE2 %s, AltiVec %s\n", SDL_HasSSE2( ) ? "yes" : "no", SDL_HasAltiVec( ) ? "yes" : "no" );
    return 0;
}
