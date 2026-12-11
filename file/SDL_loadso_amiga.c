/* SDL12-RTG, LGPL-2.1-or-later. Classic AmigaOS libnix shared modules. */
#include "SDL_loadso.h"
#include <dlfcn.h>
#include <exec/libraries.h>
#include <inline/macros.h>

// Let libnix open the library and validate its named-export ABI.
void *SDL_LoadObject( const char *path )
{
    void *handle = path && *path ? dlopen( path, RTLD_NOW ) : NULL;
    if ( !handle )
    {
        SDL_SetError( "Could not open libnix module '%s'", path ? path : "(null)" );
    }
    return handle;
}

// Resolve a stack-ABI export with a per-call, terminated libnix resolver table.
void *SDL_LoadFunction( void *handle, const char *name )
{
    void *address = NULL;
    if ( handle && name && *name )
    {
        const void *table[] = { name, &address, NULL };
        // libnix dlsym leaves the output undefined for a missing export.
        const char *missing = LP1( 0x1e, const char *, ResolveSymbols,
                                  const void **, table, a0, , (struct Library *)handle );
        if ( !missing && address )
        {
            return address;
        }
    }
    SDL_SetError( "Could not resolve libnix symbol '%s'", name ? name : "(null)" );
    return NULL;
}

// Release the module reference acquired by SDL_LoadObject.
void SDL_UnloadObject( void *handle )
{
    if ( handle )
    {
        dlclose( handle );
    }
}
