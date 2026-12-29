/* Private WinUAE test client. Never install on a normal Amiga system. */
#include <exec/execbase.h>
#include <proto/exec.h>
#include <proto/dos.h>
#include <dos/dostags.h>
#include <stdio.h>
#include <string.h>

// Test the actual VASM encodings before advertising the synthetic CPU flag.
extern int CheckAMMX( const ULONG *source, ULONG *target );

// Start the supplied SDL probes synchronously on the private test volume.
static int run_clients( void )
{
    LONG a = SystemTags( "SYS:AMMX/accelerator-static >SYS:AMMX/static.log",
                         NP_StackSize, 1048576, TAG_DONE );
    LONG b = SystemTags( "SYS:AMMX/accelerator-shared >SYS:AMMX/shared.log",
                         NP_StackSize, 1048576, TAG_DONE );
    printf( "static=%ld shared=%ld\n", a, b );
    return a == 0 && b == 0;
}

// Scope the simulated AttnFlags bit to the two test clients.
int main( int argc, char **argv )
{
    const ULONG input[] = { 0x01234567, 0x89abcdef, 0xfedcba98, 0x10203040, 0x11223344, 0xaabbccdd };
    const ULONG expected[] = { 0, 0xfedcba98, 0x10203040, 0x01234567, 0x89abcdef, 0x11223344, 0xaabbccdd, 0 };
    ULONG output[8] = { 0 };
    const UWORD flag = 1U << 10;
    setvbuf( stdout, NULL, _IONBF, 0 );
    if ( argc != 2 || strcmp( argv[1], "private-uae-test" ) || (SysBase->AttnFlags & flag) )
    {
        return 10;
    }
    puts( "Testing guest LOAD and STORE" );
    if ( !CheckAMMX( input, output + 1 ) || memcmp( output, expected, sizeof( output ) ) )
    {
        puts( "FAIL AMMX instruction probe" );
        return 10;
    }
    puts( "PASS AMMX instructions, byte order, CCR and address registers" );
    UWORD original = SysBase->AttnFlags;
    Forbid( );
    SysBase->AttnFlags |= flag;
    Permit( );
    int ok = run_clients( );
    Forbid( );
    SysBase->AttnFlags &= ~flag;
    Permit( );
    printf( "AttnFlags before=%04x after=%04x\n", original, SysBase->AttnFlags );
    ok = ok && SysBase->AttnFlags == original;
    puts( ok ? "PASS AMMX guest" : "FAIL AMMX guest" );
    return ok ? 0 : 10;
}
