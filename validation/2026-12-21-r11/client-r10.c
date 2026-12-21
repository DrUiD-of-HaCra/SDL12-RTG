// Build with r10 headers and link only the released r10 import archive.
#include <SDL/SDL.h>
#include <SDL/SDL_syswm.h>
#include <stdio.h>
#if SDL_COMPILEDVERSION != 1214
#error Expected the previous SDK
#endif

// Check the linked version and the native handle with the old structure.
int main( void )
{
    const SDL_version *v = SDL_Linked_Version( );
    printf( "headers=%d runtime=%d.%d.%d\n", SDL_COMPILEDVERSION, v->major, v->minor, v->patch );
    SDL_SysWMinfo info = { 0 };
    SDL_VERSION( &info.version );
    int ok = v->major == 1 && v->minor == 2 && v->patch == 15 &&
             !SDL_Init( SDL_INIT_VIDEO ) && SDL_SetVideoMode( 320, 200, 32, 0 ) &&
             SDL_GetWMInfo( &info ) == 1 && info.data == (int)SDL_AmigaWindowAddr( );
    SDL_Quit( );
    puts( ok ? "PASS" : "FAIL" );
    return !ok;
}
