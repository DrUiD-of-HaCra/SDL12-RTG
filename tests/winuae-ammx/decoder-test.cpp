// Standalone interpreter contract test. Keep assertions enabled.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>

using uae_u16 = uint16_t;
using uae_u32 = uint32_t;
using uae_u64 = uint64_t;
using uaecptr = uint32_t;

struct
{
    int cpu_model = 68060;
    int cpu_clock_multiplier, ntscmode;
    int cpu_frequency = 50000000;
    int cachesize, mmu_model, cpu_compatible, cpu_cycle_exact, cpu_memory_cycle_exact;
} currprefs;

static uae_u32 areg[8], data[8], memory[32], pc, extension;
static unsigned fetches;
static const int CYCLE_UNIT = 512, CHIPSET_CLOCK_PAL = 3546895, CHIPSET_CLOCK_NTSC = 3579545;
static int cpucycleunit = 36;
static int elapsed;

// Record the CE timing requests issued by the decoder.
static void x_do_cycles( int units )
{
    elapsed += units;
}
static uae_u32 test_order;
#define m68k_areg( regs, n ) areg[n]
#define m68k_dreg( regs, n ) data[n]
#define _T( text ) text
#define write_log printf

// Count extension reads to detect decoding outside the reserved range.
static uae_u32 x_get_iword( int offset )
{
    if ( offset == 4 || offset == 6 )
    {
        return offset == 4 ? test_order >> 16 : test_order & 65535;
    }
    assert( offset == 2 );
    ++fetches;
    return extension;
}

// Read one longword from the test RAM.
static uae_u32 x_get_long( uaecptr pos )
{
    assert( pos < sizeof( memory ) && pos % 4 == 0 );
    return memory[pos/4];
}

// Write one longword to the test RAM.
static void x_put_long( uaecptr pos, uae_u32 value )
{
    assert( pos < sizeof( memory ) && pos % 4 == 0 );
    memory[pos/4] = value;
}

// Track the number of bytes consumed by the interpreter.
static void m68k_incpc_normal( int length )
{
    pc += length;
}

#include "sdl_ammx.h"

// Check rejection before the second word is fetched.
static void check_disabled( )
{
    extension = 1;
    assert( !sdl_ammx_execute( 0xfe18 ) );
    assert( !pc && !fetches && !sdl_ammx_loads && !sdl_ammx_stores );
}

// Test all register pairs and both supported address modes.
static void check_pair( unsigned an, unsigned dn, unsigned increment )
{
    const unsigned opcode = 0xfe10 + an + increment;
    const unsigned high = 0x11220000 + an * 16 + dn;
    const unsigned low = 0x8899aabb + dn;
    memory[0] = high;
    memory[1] = low;
    areg[an] = 0;
    pc = 0;
    extension = 1 + (dn << 8);
    assert( sdl_ammx_execute( opcode ) );
    assert( pc == 4 && areg[an] == increment && data[dn] == low );
    memory[2] = 0;
    memory[3] = 0;
    areg[an] = 8;
    extension = 4 + (dn << 12);
    assert( sdl_ammx_execute( opcode ) );
    assert( pc == 8 && areg[an] == 8 + increment );
    assert( memory[2] == high && memory[3] == low );
}

// Sweep all primary words and all extension values for a representative mode.
int main( )
{
    _putenv_s( "WINUAE_SDL_AMMX", "0" );
    sdl_ammx_reset( );
    check_disabled( );
    _putenv_s( "WINUAE_SDL_AMMX", "1" );
    sdl_ammx_reset( );
    currprefs.cpu_model = 68040;
    check_disabled( );
    currprefs.cpu_model = 68060;
    int *blocked[] = { &currprefs.cachesize, &currprefs.mmu_model, &currprefs.cpu_compatible,
                       &currprefs.cpu_cycle_exact, &currprefs.cpu_memory_cycle_exact };
    for ( auto field : blocked )
    {
        *field = 1;
        check_disabled( );
        *field = 0;
    }
    for ( unsigned word = 0; word < 65536; ++word )
    {
        if ( (word < 0xfe10 || word > 0xfe1f) && (word < 0xfe00 || word > 0xfe07) && word != 0xfe3f )
        {
            assert( !sdl_ammx_execute( word ) );
        }
    }
    assert( fetches == 0 );
    bool valid[65536] = {};
    for ( unsigned dn = 0; dn < 8; ++dn )
    {
        valid[1+(dn<<8)] = valid[4+(dn<<12)] = true;
        for ( unsigned an = 0; an < 8; ++an )
        {
            check_pair( an, dn, 0 );
            check_pair( an, dn, 8 );
        }
    }
    assert( sdl_ammx_loads == 128 && sdl_ammx_stores == 128 );
    for ( unsigned dn = 0; dn < 8; dn += 2 )
    {
        valid[0x1e+(dn<<8)] = true;
    }
    for ( unsigned a = 0; a < 8; ++a )
    {
        for ( unsigned b = 0; b < 8; ++b )
        {
            valid[(a<<12)+(b<<8)+7] = true;
        }
    }
    for ( extension = 0; extension < 65536; ++extension )
    {
        if ( !valid[extension] )
        {
            assert( !sdl_ammx_execute( 0xfe18 ) );
        }
    }
    assert( pc == 8 && areg[7] == 16 && fetches == 256 + 65452 );
    assert( sdl_ammx_loads == 128 && sdl_ammx_stores == 128 );
    // VASM encodings and primary colours from the AC68080 manual.
    areg[0] = 0;
    memory[0] = 0xf80007e0;
    memory[1] = 0xf81f001f;
    extension = 0x001e;
    assert( sdl_ammx_execute( 0xfe18 ) );
    assert( areg[0] == 8 && pc == 12 );
    assert( sdl_ammx_read( 0 ) == 0x00ff00000000ff00ULL );
    assert( sdl_ammx_read( 1 ) == 0x00ff00ff000000ffULL );
    data[2] = 0x00f8fcf8;
    test_order = 0x45674567;
    extension = 0x2202;
    assert( sdl_ammx_execute( 0xfe3f ) );
    assert( sdl_ammx_read( 2 ) == 0x00f8fcf800f8fcf8ULL );
    extension = 0x0008;
    assert( sdl_ammx_execute( 0xfe02 ) );
    assert( sdl_ammx_read( 0 ) == 0x00f800000000fc00ULL );
    extension = 0;
    test_order = 0x32107654;
    assert( sdl_ammx_execute( 0xfe3f ) );
    assert( sdl_ammx_read( 0 ) == 0x0000f80000fc0000ULL && pc == 32 );
    sdl_ammx_write( 3, 0x0011223344556677ULL );
    sdl_ammx_write( 1, 0x8899aabbccddeeffULL );
    extension = 0x1203;
    test_order = 0x3210ab78;
    assert( sdl_ammx_execute( 0xfe3f ) );
    assert( sdl_ammx_read( 2 ) == 0x33221100aabb7788ULL );
    for ( extension = 0; extension < 65536; ++extension )
    {
        unsigned op = extension & 255;
        if ( (extension & 0x8800) || (op != 8 && op != 12 && op != 17 && op != 19 &&
             op != 27 && op != 33 && op != 41) )
        {
            assert( !sdl_ammx_execute( 0xfe02 ) );
        }
        if ( extension & 0x88f8 )
        {
            assert( !sdl_ammx_execute( 0xfe3f ) );
        }
    }
    assert( pc == 40 && sdl_ammx_unpacks == 1 && sdl_ammx_ands == 1 && sdl_ammx_perms == 3 );
    assert( !elapsed );
    currprefs.cpu_cycle_exact = currprefs.cpu_memory_cycle_exact = currprefs.cpu_compatible = 1;
    _putenv_s( "WINUAE_SDL_AMMX_CYCLES", "2" );
    sdl_ammx_reset( );
    areg[1] = 8;
    sdl_ammx_write( 0, 0x00ff00000000ff00ULL );
    sdl_ammx_write( 1, 0x00ff00ff000000ffULL );
    extension = 0x0107;
    assert( sdl_ammx_execute( 0xfe19 ) && memory[2] == 0xf80007e0 && memory[3] == 0xf81f001f );
    assert( areg[1] == 16 && elapsed == 72 );
    sdl_ammx_write( 3, 0x0011223344556677ULL );
    sdl_ammx_write( 0, 0x0001ffff000000ffULL );
    sdl_ammx_write( 1, 0x0002ffff0000ffffULL );
    extension = 0x1221;
    assert( sdl_ammx_execute( 0xfe00 ) && sdl_ammx_read( 2 ) == 0x0000ffffffff0000ULL );
    extension = 0x2300 + 0x29;
    assert( sdl_ammx_execute( 0xfe00 ) && sdl_ammx_read( 3 ) == 0x0011ffff00006677ULL );
    extension = 0x1213;
    assert( sdl_ammx_execute( 0xfe00 ) && sdl_ammx_read( 2 ) == 0x000100000000ff00ULL );
    extension = 0x1211;
    assert( sdl_ammx_execute( 0xfe00 ) && sdl_ammx_read( 2 ) == 0x0003fffe000000feULL );
    extension = 0x121b;
    assert( sdl_ammx_execute( 0xfe00 ) && sdl_ammx_read( 2 ) == 0x000200010000ff01ULL );
    extension = 0x120c;
    assert( sdl_ammx_execute( 0xfe00 ) && sdl_ammx_read( 2 ) == 0x0002ffff000080ffULL );
    assert( elapsed == 508 && sdl_ammx_issued == 7 );
    sdl_ammx_report( );
    puts( "PASS 12 AMMX operations, CE accounting, rejected encodings and 7 disabled configurations" );
    return 0;
}
