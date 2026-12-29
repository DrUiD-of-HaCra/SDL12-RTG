// Experimental WinUAE 6.0.2 interpreter extension for SDL pixel tests.
// GPL-2.0-or-later. Include only from newcpu.cpp.
#include <stdlib.h>

static bool sdl_ammx_enabled;
static uae_u32 sdl_ammx_high[8];
static uae_u64 sdl_ammx_loads;
static uae_u64 sdl_ammx_stores;
static uae_u64 sdl_ammx_unpacks;
static uae_u64 sdl_ammx_ands;
static uae_u64 sdl_ammx_perms;
static uae_u64 sdl_ammx_ops[64];
static uae_u64 sdl_ammx_issued;
static int sdl_ammx_cost;
static uae_u64 sdl_ammx_units;
static uae_u64 sdl_ammx_remainder;

// Keep normal Line F handling unless the host explicitly requests this test.
static void sdl_ammx_reset( void )
{
    const char *value = getenv( "WINUAE_SDL_AMMX" );
    sdl_ammx_enabled = value && value[0] == '1' && value[1] == 0;
    memset( sdl_ammx_high, 0, sizeof( sdl_ammx_high ) );
    sdl_ammx_loads = 0;
    sdl_ammx_stores = 0;
    sdl_ammx_unpacks = 0;
    sdl_ammx_ands = 0;
    sdl_ammx_perms = 0;
    memset( sdl_ammx_ops, 0, sizeof( sdl_ammx_ops ) );
    sdl_ammx_issued = 0;
    sdl_ammx_units = 0;
    sdl_ammx_remainder = 0;
    const char *cost = getenv( "WINUAE_SDL_AMMX_CYCLES" );
    sdl_ammx_cost = cost && cost[0] >= '1' && cost[0] <= '9' && !cost[1] ? cost[0] - '0' : 1;
}

// Count executed instructions independently of guest CPU feature flags.
static void sdl_ammx_report( void )
{
    if ( sdl_ammx_enabled )
    {
        write_log( _T("SDL AMMX LOAD=%llu STORE=%llu\n"),
                   (unsigned long long)sdl_ammx_loads, (unsigned long long)sdl_ammx_stores );
        write_log( _T("SDL AMMX UNPACK1632=%llu PAND=%llu VPERM=%llu\n"),
                   (unsigned long long)sdl_ammx_unpacks, (unsigned long long)sdl_ammx_ands,
                   (unsigned long long)sdl_ammx_perms );
        write_log( _T("SDL AMMX PACK3216=%llu PCMPEQW=%llu BSEL=%llu PAVGB=%llu PSUBW=%llu PMULL=%llu PADDW=%llu\n"),
                   sdl_ammx_ops[7], sdl_ammx_ops[33], sdl_ammx_ops[41], sdl_ammx_ops[12],
                   sdl_ammx_ops[19], sdl_ammx_ops[27], sdl_ammx_ops[17] );
        write_log( _T("SDL AMMX CE=%d HZ=%d UNIT=%d COST=%d ISSUED=%llu AMMX_UNITS=%llu CCK=%d\n"),
                   (int)currprefs.cpu_cycle_exact, currprefs.cpu_frequency, cpucycleunit,
                   currprefs.cpu_cycle_exact ? sdl_ammx_cost : 0, sdl_ammx_issued,
                   sdl_ammx_units, currprefs.ntscmode ? CHIPSET_CLOCK_NTSC : CHIPSET_CLOCK_PAL );
    }
}

// Add a configurable issue cost in CE mode. WinUAE handles memory delays separately.
static void sdl_ammx_finish( int length )
{
    m68k_incpc_normal( length );
    ++sdl_ammx_issued;
    if ( currprefs.cpu_cycle_exact )
    {
        int units = cpucycleunit * sdl_ammx_cost;
        if ( currprefs.cpu_frequency > 0 && !currprefs.cpu_clock_multiplier )
        {
            // 512 virtual units per chipset clock. Carry sub-unit fractions between operations.
            const int cck = currprefs.ntscmode ? CHIPSET_CLOCK_NTSC : CHIPSET_CLOCK_PAL;
            sdl_ammx_remainder += (uae_u64)CYCLE_UNIT * cck * sdl_ammx_cost;
            units = (int)(sdl_ammx_remainder / currprefs.cpu_frequency);
            sdl_ammx_remainder %= currprefs.cpu_frequency;
        }
        sdl_ammx_units += units;
        x_do_cycles( units );
    }
}

// Read the current 68k low half even after ordinary scalar writes.
static uae_u64 sdl_ammx_read( int dn )
{
    return ((uae_u64)sdl_ammx_high[dn] << 32) | m68k_dreg( regs, dn );
}

// Replace both halves of a D register.
static void sdl_ammx_write( int dn, uae_u64 value )
{
    sdl_ammx_high[dn] = (uae_u32)(value >> 32);
    m68k_dreg( regs, dn ) = (uae_u32)value;
}

// Expand RGB565 using bit replication. SDL masks the replicated bits.
static uae_u32 sdl_ammx_rgb( uae_u32 pixel )
{
    const uae_u32 r = (pixel >> 11) & 31;
    const uae_u32 g = (pixel >> 5) & 63;
    const uae_u32 b = pixel & 31;
    return ((r<<3 | r>>2) << 16) | ((g<<2 | g>>4) << 8) | (b<<3 | b>>2);
}

// Truncate two XRGB longwords to a big-endian RGB565 pair.
static uae_u32 sdl_ammx_pack( uae_u64 input )
{
    uae_u64 rgb = ((input >> 8) & 0xf8000000f800ULL) |
                  ((input >> 5) & 0x07e0000007e0ULL) |
                  ((input >> 3) & 0x001f0000001fULL);
    return (uae_u32)((rgb >> 16) | rgb);
}

// Interpret register operations on unsigned bytes or wrapping 16-bit lanes.
static bool sdl_ammx_reg( int op, int first, int second, int dest )
{
    const uae_u64 a = sdl_ammx_read( first );
    const uae_u64 b = sdl_ammx_read( second );
    uae_u64 value = 0;
    if ( op == 8 )
    {
        value = a & b;
        ++sdl_ammx_ands;
    }
    else if ( op == 0x29 )
    {
        value = (a & b) | (sdl_ammx_read( dest ) & ~b);
    }
    else if ( op == 0x0c )
    {
        value = (a | b) - (((a ^ b) >> 1) & 0x7f7f7f7f7f7f7f7fULL);
    }
    else
    {
        for ( int shift = 0; shift < 64; shift += 16 )
        {
            const unsigned x = (unsigned)(a >> shift) & 65535;
            const unsigned y = (unsigned)(b >> shift) & 65535;
            unsigned lane;
            switch ( op )
            {
                case 0x11:
                    lane = y + x;
                    break;
                case 0x13:
                    lane = y - x;
                    break;
                case 0x1b:
                    lane = y * x;
                    break;
                case 0x21:
                    lane = x == y ? 65535 : 0;
                    break;
                default:
                    return false;
            }
            value |= (uae_u64)(lane & 65535) << shift;
        }
    }
    ++sdl_ammx_ops[op];
    sdl_ammx_write( dest, value );
    return true;
}

// Accept only the D register and memory forms used by the SDL tests.
static bool sdl_ammx_execute( uae_u32 opcode )
{
    if ( !sdl_ammx_enabled || ((opcode & 0xfff0) != 0xfe10 && (opcode & 0xfff8) != 0xfe00 && opcode != 0xfe3f) ||
         currprefs.cpu_model != 68060 || currprefs.cachesize || currprefs.mmu_model ||
         (currprefs.cpu_cycle_exact != currprefs.cpu_memory_cycle_exact) ||
         (currprefs.cpu_compatible && !currprefs.cpu_cycle_exact) )
    {
        return false;
    }

    const uae_u16 ext = (uae_u16)x_get_iword( 2 );
    const int an = opcode & 7;
    const int dest = (ext >> 8) & 7;
    const int second = (ext >> 12) & 7;
    if ( opcode == 0xfe3f )
    {
        if ( ext & 0x88f8 )
        {
            return false;
        }
        const uae_u64 a = sdl_ammx_read( ext & 7 );
        const uae_u64 b = sdl_ammx_read( second );
        const uae_u32 order = ((uae_u32)x_get_iword( 4 ) << 16) | x_get_iword( 6 );
        uae_u64 value = 0;
        for ( int shift = 28; shift >= 0; shift -= 4 )
        {
            const unsigned pos = (order >> shift) & 15;
            const uae_u64 input = pos < 8 ? a : b;
            value = (value << 8) | ((input >> (56-8*(pos&7))) & 255);
        }
        sdl_ammx_write( dest, value );
        ++sdl_ammx_perms;
        sdl_ammx_finish( 8 );
        return true;
    }
    if ( (opcode & 0xfff8) == 0xfe00 )
    {
        if ( (ext & 0x8800) || !sdl_ammx_reg( ext & 255, an, second, dest ) )
        {
            return false;
        }
        sdl_ammx_finish( 4 );
        return true;
    }
    const uaecptr address = m68k_areg( regs, an );
    if ( (ext & 0xf8ff) == 0x0001 )
    {
        const int dn = (ext >> 8) & 7;
        const uae_u32 high = x_get_long( address );
        const uae_u32 low = x_get_long( address + 4 );
        sdl_ammx_high[dn] = high;
        m68k_dreg( regs, dn ) = low;
        ++sdl_ammx_loads;
    }
    else if ( (ext & 0x8fff) == 0x0004 )
    {
        const int dn = (ext >> 12) & 7;
        x_put_long( address, sdl_ammx_high[dn] );
        x_put_long( address + 4, m68k_dreg( regs, dn ) );
        ++sdl_ammx_stores;
    }
    else if ( (ext & 0x88ff) == 7 && (opcode & 8) )
    {
        x_put_long( address, sdl_ammx_pack( sdl_ammx_read( second ) ) );
        x_put_long( address + 4, sdl_ammx_pack( sdl_ammx_read( dest ) ) );
        ++sdl_ammx_ops[7];
    }
    else if ( (ext & 0xf9ff) == 0x001e && (opcode & 8) )
    {
        const uae_u32 first = x_get_long( address );
        const uae_u32 last = x_get_long( address + 4 );
        sdl_ammx_write( dest, ((uae_u64)sdl_ammx_rgb( first >> 16 ) << 32) | sdl_ammx_rgb( first ) );
        sdl_ammx_write( dest + 1, ((uae_u64)sdl_ammx_rgb( last >> 16 ) << 32) | sdl_ammx_rgb( last ) );
        ++sdl_ammx_unpacks;
    }
    else
    {
        return false;
    }

    if ( opcode & 8 )
    {
        m68k_areg( regs, an ) += 8;
    }
    sdl_ammx_finish( 4 );
    return true;
}
