#include <stdarg.h>

// Forward a counted argument-list pointer through the import stub.
extern void SDL_RTGSetErrorV( const char *fmt, va_list ap );

// Pass variadic arguments from the client's stack to SDL.
void SDL_SetError( const char *fmt, ... )
{
    va_list ap;
    va_start( ap, fmt );
    SDL_RTGSetErrorV( fmt, ap );
    va_end( ap );
}
