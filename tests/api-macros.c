// Exercise the 26 SDL_stdinc libc aliases on AmigaOS. LGPL-2.1-or-later.
#include <SDL/SDL.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Sort three unsigned bytes in increasing order.
static int compare_bytes( const void *left, const void *right )
{
    return *( const Uint8 * )left - *( const Uint8 * )right;
}

// Check the va_list form of the SDL formatting alias.
static int format_number( char *out, size_t size, const char *fmt, ... )
{
    va_list args;
    va_start( args, fmt );
    int written = SDL_vsnprintf( out, size, fmt, args );
    va_end( args );
    return written;
}

// Check zero fill, resizing, overlapping moves and comparison.
static int memory( void )
{
    Uint8 *a = SDL_calloc( 3, 1 );
    Uint8 *b = SDL_malloc( 6 );
    int ok = a && b && !a[0] && !a[1] && !a[2];
    if ( ok )
    {
        a[0] = 3;
        a[1] = 1;
        a[2] = 2;
        SDL_qsort( a, 3, 1, compare_bytes );
        Uint8 *grown = SDL_realloc( a, 6 );
        if ( grown )
        {
            a = grown;
            SDL_memset( b, 0, 6 );
            SDL_memcpy( b, a, 3 );
            SDL_revcpy( b + 1, b, 3 );
            const Uint8 expected[] = { 1, 1, 2, 3, 0, 0 };
            ok = !SDL_memcmp( b, expected, sizeof( expected ) );
        }
        else
        {
            ok = 0;
        }
    }
    SDL_free( b );
    SDL_free( a );
    return ok;
}

// Verify searching, appending, parsing and both formatting interfaces.
static int strings( void )
{
    char text[32] = "Ac";
    if ( SDL_strlcat( text, "ca", sizeof( text ) ) != 4 )
    {
        return 0;
    }
    char *copy = SDL_strdup( text );
    int ok = copy && SDL_strlen( copy ) == 4 && !SDL_strcmp( copy, "Acca" ) &&
             !SDL_strncmp( copy, "Ac!", 2 ) && !SDL_strcasecmp( copy, "acCA" ) &&
             SDL_strchr( copy, 'c' ) == copy + 1 && SDL_strrchr( copy, 'c' ) == copy + 2 &&
             SDL_strstr( copy, "ca" ) == copy + 2;
    SDL_free( copy );
    int number = 0;
    return ok && SDL_strtod( "1.5", NULL ) == 1.5 && SDL_strtol( "-32", NULL, 10 ) == -32 &&
           SDL_strtoll( "4294967297", NULL, 10 ) == 4294967297LL &&
           SDL_snprintf( text, sizeof( text ), "%d", 123 ) == 3 &&
           SDL_sscanf( text, "%d", &number ) == 1 && number == 123 &&
           format_number( text, sizeof( text ), "%d", 321 ) == 3 && !SDL_strcmp( text, "321" );
}

// Leave an existing environment variable untouched on the test machine.
static int environment( void )
{
    static char assignment[] = "SDL12_API_TEST_R12=probe";
    const char *name = "SDL12_API_TEST_R12";
    if ( SDL_getenv( name ) || SDL_putenv( assignment ) )
    {
        return 0;
    }
    const char *value = SDL_getenv( name );
    int ok = value && !SDL_strcmp( value, "probe" );
    return !unsetenv( name ) && ok;
}

// Report each group independently for the regression runner.
int main( void )
{
    int mem = memory( );
    int str = strings( );
    int env = environment( );
    printf( "memory=%d strings=%d environment=%d\n", mem, str, env );
    int ok = mem && str && env;
    puts( ok ? "PASS API macros" : "FAIL API macros" );
    return ok ? 0 : 1;
}
