// Optional stack ABI client archive. LGPL-2.1-or-later.
#include <SDL/SDL.h>
#include <SDL/SDL_opengl.h>

struct GLBindings
{
#define SDL_GL_PROC( result, name, params, args, member, call ) result (*name) params;
#include <SDL/SDL_glprocs.h>
#undef SDL_GL_PROC
};

static struct GLBindings bound;

// Resolve addresses once for the lifetime of the new context.
int SDL_MiniGL_Bind( void )
{
    struct GLBindings next;
#define SDL_GL_PROC( result, name, params, args, member, call ) \
    next.name = SDL_GL_GetProcAddress( #name ); \
    if ( !next.name ) \
    { \
        return -1; \
    }
#include <SDL/SDL_glprocs.h>
#undef SDL_GL_PROC
    bound = next;
    return 0;
}

// Call through the current client's cached table without reopening MiniGL.
#define SDL_GL_PROC( result, name, params, args, member, call ) \
result name params \
{ \
    return bound.name args; \
}
#include <SDL/SDL_glprocs.h>
#undef SDL_GL_PROC
