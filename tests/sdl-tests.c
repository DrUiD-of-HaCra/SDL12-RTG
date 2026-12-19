/* SDL12-RTG public-API regression and microbenchmark harness.
 * LGPL-2.1-or-later, like the library. Runs on classic Amiga 68k. */
#include <SDL/SDL.h>
#include "../video/SDL_blit.h"
#include <exec/types.h>
#include <devices/timer.h>
#include <devices/inputevent.h>
#include <proto/timer.h>
#include <proto/exec.h>
#include <proto/intuition.h>
#include <proto/cybergraphics.h>
#include <proto/Picasso96.h>
#include <cybergraphx/cybergraphics.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
unsigned long __stack = 1048576;

// Copy the buffer while swapping bytes in each word.
extern void bcopy_swap2( void *, void *, int );

// Return the Intuition window associated with the SDL display.
extern struct Window *SDL_AmigaWindowAddr( void );
extern int skipframe;
struct Library *P96Base;
extern struct SDL_VideoDevice *current_video;

// Repaint the backing surface outside Intuition's damage-region clip.
extern void CGX_RefreshDisplay( struct SDL_VideoDevice *device );

// Mix U8 samples at the requested volume.
extern void SDL_MixAudio_m68k_U8( char *, char *, long, long, char * );

// Mix S8 samples at the requested volume.
extern void SDL_MixAudio_m68k_S8( char *, char *, long, long );

// Mix S16MSB samples at the requested volume.
extern void SDL_MixAudio_m68k_S16MSB( short *, short *, long, long );

// Mix S16LSB samples at the requested volume.
extern void SDL_MixAudio_m68k_S16LSB( short *, short *, long, long );
static unsigned checks = 0;
static const Uint32 layouts[4][3] = {
    { 0x00ff0000, 0x0000ff00, 0x000000ff }, /* XRGB */
    { 0xff000000, 0x00ff0000, 0x0000ff00 }, /* RGBX */
    { 0x000000ff, 0x0000ff00, 0x00ff0000 }, /* XBGR */
    { 0x0000ff00, 0x00ff0000, 0xff000000 }  /* BGRX */
};

// Read the clock used to time the workload.
static double now( void )
{
    struct EClockVal t;
    ULONG hz = ReadEClock( &t );
    return ((double)t.ev_hi*4294967296.0+t.ev_lo) / hz;
}

// Compute the checksum of a byte buffer.
static unsigned hash_bytes( const void *v, unsigned n )
{
    const unsigned char *p = v;
    unsigned h = 2166136261U;
    while ( n-- )
        h = (h^*p++) * 16777619U;
    return h;
}

// Read a 32-bit pixel from the test surface.
static Uint32 get32( SDL_Surface *s, int x, int y )
{
    Uint32 p;
    memcpy( &p, (Uint8 *)s->pixels + y * s->pitch + x * 4, 4 );
    return p;
}

// Write a 32-bit pixel to the test surface.
static void put32( SDL_Surface *s, int x, int y, Uint32 p )
{
    memcpy( (Uint8 *)s->pixels + y * s->pitch + x * 4, &p, 4 );
}

// Create a 32-bit SDL surface with the requested masks.
static SDL_Surface *surface32( int w, int h, int layout, Uint32 alpha )
{
    return SDL_CreateRGBSurface( 0, w, h, 32, layouts[layout][0], layouts[layout][1], layouts[layout][2],
                                  alpha );
}

// Generate the deterministic test pattern.
static void pattern( SDL_Surface *s )
{
    int x, y;
    Uint32 unused = ~(s->format->Rmask|s->format->Gmask|s->format->Bmask|s->format->Amask);
    for ( y = 0; y < s->h; y++ )
        for ( x = 0; x < s->w; x++ )
            put32( s, x, y,
                    SDL_MapRGBA( s->format, (x*31+y*13) & 255, (x*17+y*91) & 255,
                                  (x*7+y*43) & 255, (x*53+y*7) & 255 ) |
                        (unused&0xa5a5a5a5) );
}

// Check blitting with the supplied source and destination rectangles.
static int rectangle_case( int sf, int df, int w, int clipcase, int key )
{
    int h = 7, dw = w + 6, dh = 10, spitch = w * 4 + 6, dpitch = dw * 4 + 10, x, y, ok = 1;
    unsigned sn = spitch * h + 68, dn = dpitch * dh + 68;
    Uint8 *sb = malloc( sn ), *db = malloc( dn ), *expected = malloc( dn );
    SDL_Surface *s, *d;
    SDL_Rect sr = { 0, 0, w, h }, dr = { 0, 0, 0, 0 }, clip = { 0, 0, dw, dh }, original_s, original_d;
    Uint32 ckey, mask;
    unsigned source_hash;
    if ( !sb || !db || !expected )
        return 0;
    memset( sb, 0x6b, sn );
    memset( db, 0xa5, dn );
    /* +34 and row pitches exercise word-aligned but non-long-aligned addresses. */
    s = SDL_CreateRGBSurfaceFrom( sb + 34, w, h, 32, spitch, layouts[sf][0], layouts[sf][1], layouts[sf][2],
                                   0 );
    d = SDL_CreateRGBSurfaceFrom( db + 34, dw, dh, 32, dpitch, layouts[df][0], layouts[df][1],
                                   layouts[df][2], 0 );
    if ( !s || !d )
        return 0;
    pattern( s );
    ckey = get32( s, 0, 0 );
    if ( key )
    {
        for ( y = 0; y < h; y++ )
            for ( x = 0; x < w; x++ )
                if ( (x+y) % 4 == 0 )
                    put32( s, x, y, ckey );
        SDL_SetColorKey( s, SDL_SRCCOLORKEY, ckey );
    }
    if ( clipcase == 1 )
    {
        sr.x = 1;
        sr.y = 1;
        sr.w = w > 1 ? w - 1 : 0;
        sr.h = 5;
        dr.x = -1;
        dr.y = 1;
        clip.x = 2;
        clip.y = 2;
        clip.w = w;
        clip.h = 4;
    }
    if ( clipcase == 2 )
    {
        sr.x = -2;
        sr.y = -1;
        sr.w = w + 4;
        sr.h = 9;
        dr.x = 1;
        dr.y = -1;
        clip.x = 1;
        clip.y = 1;
        clip.w = w + 2;
        clip.h = 4;
    }
    original_s = sr;
    original_d = dr;
    SDL_SetClipRect( d, &clip );
    memcpy( expected, db, dn );
    source_hash = hash_bytes( sb, sn );
    mask = d->format->Rmask | d->format->Gmask | d->format->Bmask;
    for ( y = 0; y < dh; y++ )
        for ( x = 0; x < dw; x++ )
        {
            int sx = x - original_d.x + original_s.x, sy = y - original_d.y + original_s.y;
            if ( x >= original_d.x && x < original_d.x + original_s.w && y >= original_d.y &&
                 y < original_d.y + original_s.h && sx >= 0 && sx < w && sy >= 0 && sy < h && x >= clip.x &&
                 x < clip.x + clip.w && y >= clip.y && y < clip.y + clip.h )
            {
                Uint32 p = get32( s, sx, sy ), out;
                Uint8 r, g, b;
                if ( key && p == ckey )
                    continue;
                SDL_GetRGB( p, s->format, &r, &g, &b );
                out = SDL_MapRGB( d->format, r, g, b );
                /* Unused destination bits are unspecified. Only compare RGB there below. */
                memcpy( expected + 34 + y * dpitch + x * 4, &out, 4 );
            }
        }
    if ( SDL_BlitSurface( s, &sr, d, &dr ) < 0 )
        ok = 0;
    for ( y = 0; y < dh; y++ )
        for ( x = 0; x < dw; x++ )
        {
            Uint32 wanted, actual = get32( d, x, y );
            int offset = 34 + y * dpitch + x * 4;
            memcpy( &wanted, expected + offset, 4 );
            if ( ((actual^wanted)&mask) != 0 )
                ok = 0;
            /* Remove unspecified unused bits before byte-for-byte guard/padding check. */
            actual = (actual&mask) | (wanted&~mask);
            memcpy( db + offset, &actual, 4 );
        }
    if ( memcmp( db, expected, dn ) || source_hash != hash_bytes( sb, sn ) )
        ok = 0;
    if ( !ok )
        printf( "FAIL rectangle src=%d dst=%d width=%d clip=%d key=%d\n", sf, df, w, clipcase, key );
    SDL_FreeSurface( s );
    SDL_FreeSurface( d );
    free( sb );
    free( db );
    free( expected );
    checks++;
    return ok;
}

// Verify copying alpha between source and destination layouts.
static int alpha_copy( void )
{
    Uint32 masks[] = { 0, 0xff000000, 0x0f000000 };
    int a, b, x, ok = 1;
    for ( a = 0; a < 3; a++ )
        for ( b = 0; b < 3; b++ )
        {
            SDL_Surface *s = surface32( 19, 3, 0, masks[a] ), *d = surface32( 19, 3, 0, masks[b] );
            if ( !s || !d )
                return 0;
            pattern( s );
            SDL_SetAlpha( s, 0, 255 );
            if ( SDL_BlitSurface( s, 0, d, 0 ) < 0 )
                ok = 0;
            for ( x = 0; x < 19; x++ )
            {
                Uint32 p = get32( s, x, 0 ), got = get32( d, x, 0 ), want = p & 0xffffff;
                unsigned alpha =
                    masks[a] ? ((p&masks[a])>>s->format->Ashift) << s->format->Aloss : 255;
                if ( masks[b] )
                    want |= (alpha>>d->format->Aloss) << d->format->Ashift;
                if ( ((got^want)&(0xffffff|masks[b])) != 0 )
                {
                    printf( "FAIL alpha copy srcMask=%08lx dstMask=%08lx pixel=%d got=%08lx want=%08lx\n",
                             (ULONG)masks[a], (ULONG)masks[b], x, (ULONG)got, (ULONG)want );
                    ok = 0;
                    break;
                }
            }
            SDL_FreeSurface( s );
            SDL_FreeSurface( d );
            checks++;
        }
    return ok;
}

// Verify source and surface alpha blending.
static int alpha_blend( void )
{
    int sf, df, alpha, x, ok = 1;
    for ( sf = 0; sf < 4; sf++ )
        for ( df = 0; df < 4; df++ )
            for ( alpha = 0; alpha <= 255; alpha += 255 )
            {
                SDL_Surface *s = surface32( 17, 2, sf, 0 ), *d = surface32( 17, 2, df, 0 );
                if ( !s || !d )
                    return 0;
                pattern( s );
                SDL_FillRect( d, 0, SDL_MapRGB( d->format, 20, 40, 60 ) );
                SDL_SetAlpha( s, SDL_SRCALPHA, alpha );
                if ( SDL_BlitSurface( s, 0, d, 0 ) < 0 )
                    ok = 0;
                for ( x = 0; x < 17; x++ )
                {
                    Uint8 r, g, b;
                    Uint32 wanted;
                    SDL_GetRGB( get32( s, x, 0 ), s->format, &r, &g, &b );
                    wanted = alpha ? SDL_MapRGB( d->format, r, g, b ) : SDL_MapRGB( d->format, 20, 40, 60 );
                    if ( (get32( d, x, 0 )^wanted) &
                         (d->format->Rmask|d->format->Gmask|d->format->Bmask) )
                        ok = 0;
                }
                SDL_FreeSurface( s );
                SDL_FreeSurface( d );
                checks++;
            }
    if ( !ok )
        puts( "FAIL alpha blending endpoints" );
    return ok;
}

// Check blitting between overlapping regions.
static int overlapping_copy( void )
{
    int dx, dy, x, y, ok = 1;
    Uint32 before[19 * 11];
    for ( dx = -2; dx <= 2; dx += 4 )
        for ( dy = -2; dy <= 2; dy += 4 )
        {
            SDL_Surface *s = surface32( 19, 11, 0, 0 );
            SDL_Rect from = { 3, 3, 13, 5 }, to = { 3 + dx, 3 + dy, 0, 0 };
            pattern( s );
            for ( y = 0; y < 11; y++ )
                for ( x = 0; x < 19; x++ )
                    before[y * 19 + x] = get32( s, x, y );
            if ( SDL_BlitSurface( s, &from, s, &to ) < 0 )
                ok = 0;
            for ( y = 0; y < 11; y++ )
                for ( x = 0; x < 19; x++ )
                {
                    Uint32 expected = before[y * 19 + x];
                    if ( x >= 3 + dx && x < 16 + dx && y >= 3 + dy && y < 8 + dy )
                        expected = before[(y-dy) * 19 + x - dx];
                    if ( get32( s, x, y ) != expected )
                        ok = 0;
                }
            SDL_FreeSurface( s );
            checks++;
        }
    if ( !ok )
        puts( "FAIL overlapping self-copy" );
    return ok;
}

// Verify byte swapping for buffer lengths with a partial final block.
static int swap_tail( void )
{
    Uint16 src[40], dst[40];
    unsigned n, i;
    for ( i = 0; i < 40; i++ )
        src[i] = 0x1200 + i * 37;
    for ( n = 0; n <= 32; n++ )
    {
        for ( i = 0; i < 40; i++ )
            dst[i] = 0xbeef;
        bcopy_swap2( dst + 1, src + 1, n * 2 );
        for ( i = 0; i < 40; i++ )
        {
            Uint16 wanted = (i>=1&&i<n+1) ? SDL_Swap16( src[i] ) : 0xbeef;
            if ( dst[i] != wanted )
            {
                puts( "FAIL 16-bit swap/tail guard" );
                return 0;
            }
        }
        checks++;
    }
    return 1;
}

// Check alpha blending across the test pixel layouts.
static int alpha_matrix( void )
{
    const int widths[] = { 1, 3, 17, 65 }, alphas[] = { 0, 1, 127, 128, 254, 255 };
    int sf, type, wi, ai;
    for ( sf = 0; sf < 2; sf++ )
        for ( type = 0; type < 3; type++ )
            for ( wi = 0; wi < 4; wi++ )
                for ( ai = 0; ai < 6; ai++ )
                {
                    int w = widths[wi], h = 3, sp = w * 4 + 6, dp = (w+4) * 4 + 10, x, y, ok = 1;
                    unsigned dn = dp * 5 + 68, sn = sp * h + 68;
                    Uint8 *sm = malloc( sn ), *dm = malloc( dn ), *expected = malloc( dn );
                    SDL_Surface *s, *d;
                    SDL_Rect dest = { 1, 1, 0, 0 }, clip = { 2, 1, w, 3 };
                    Uint32 am = type == 2 ? (sf == 0 ? 0xff000000 : 0xff) : 0, key, mask = 0xffffff00;
                    unsigned sh;
                    if ( !sm || !dm || !expected )
                        return 0;
                    memset( sm, 0x6b, sn );
                    memset( dm, 0xa5, dn );
                    s = SDL_CreateRGBSurfaceFrom( sm + 34, w, h, 32, sp, layouts[sf][0], layouts[sf][1],
                                                   layouts[sf][2], am );
                    d = SDL_CreateRGBSurfaceFrom( dm + 34, w + 4, 5, 32, dp, 0xff000000, 0xff0000, 0xff00,
                                                   0 );
                    if ( !s || !d )
                        return 0;
                    pattern( s );
                    pattern( d );
                    key = get32( s, 0, 0 );
                    if ( type == 1 )
                    {
                        for ( y = 0; y < h; y++ )
                            for ( x = 0; x < w; x++ )
                                if ( (x+y) % 3 == 0 )
                                    put32( s, x, y, key );
                        SDL_SetColorKey( s, SDL_SRCCOLORKEY, key );
                    }
                    if ( type == 2 )
                        for ( y = 0; y < h; y++ )
                            for ( x = 0; x < w; x++ )
                            {
                                Uint32 p = get32( s, x, y );
                                put32( s, x, y,
                                        (p&~am) |
                                            ((Uint32)alphas[(x+y+ai) % 6]<<s->format->Ashift) );
                            }
                    SDL_SetAlpha( s, SDL_SRCALPHA, alphas[ai] );
                    SDL_SetClipRect( d, &clip );
                    memcpy( expected, dm, dn );
                    sh = hash_bytes( sm, sn );
                    for ( y = 0; y < h; y++ )
                        for ( x = 1; x < w; x++ )
                        {
                            Uint8 sr, sg, sb, sa, dr, dg, db;
                            Uint32 p = get32( s, x, y ), out;
                            unsigned a;
                            if ( type == 1 && p == key )
                                continue;
                            SDL_GetRGBA( p, s->format, &sr, &sg, &sb, &sa );
                            SDL_GetRGB( get32( d, x + 1, y + 1 ), d->format, &dr, &dg, &db );
                            a = type == 2 ? sa : alphas[ai];
                            if ( !a )
                                continue;
                            if ( type != 2 && a == 255 )
                            {
                                dr = sr;
                                dg = sg;
                                db = sb;
                            }
                            else
                            {
                                /* SDL 1.2 generic rounding: ceil((src-dst)*alpha / 256). */
                                {
                                    int delta = ((int)sr-dr) * (int)a + 255;
                                    dr += delta >= 0 ? delta / 256 : -((-delta+255)/256);
                                }
                                {
                                    int delta = ((int)sg-dg) * (int)a + 255;
                                    dg += delta >= 0 ? delta / 256 : -((-delta+255)/256);
                                }
                                {
                                    int delta = ((int)sb-db) * (int)a + 255;
                                    db += delta >= 0 ? delta / 256 : -((-delta+255)/256);
                                }
                            }
                            out = SDL_MapRGB( d->format, dr, dg, db );
                            memcpy( expected + 34 + (y+1) * dp + (x+1) * 4, &out, 4 );
                        }
                    if ( SDL_BlitSurface( s, 0, d, &dest ) < 0 )
                        ok = 0;
                    for ( y = 0; y < 5; y++ )
                        for ( x = 0; x < w + 4; x++ )
                        {
                            Uint32 want, p = get32( d, x, y );
                            int off = 34 + y * dp + x * 4;
                            memcpy( &want, expected + off, 4 );
                            if ( (p^want) & mask )
                                ok = 0;
                            p = (p&mask) | (want&~mask);
                            memcpy( dm + off, &p, 4 );
                        }
                    if ( memcmp( dm, expected, dn ) || sh != hash_bytes( sm, sn ) )
                        ok = 0;
                    if ( !ok )
                    {
                        printf( "FAIL alpha matrix sf=%d type=%d width=%d alpha=%d\n", sf, type, w,
                                 alphas[ai] );
                        return 0;
                    }
                    SDL_FreeSurface( s );
                    SDL_FreeSurface( d );
                    free( sm );
                    free( dm );
                    free( expected );
                    checks++;
                }
    puts( "PASS padded/clipped alpha matrix: surface, key+alpha, pixel alpha" );
    return 1;
}

// Check event coordinates and modifiers in the native window.
static int native_window_events( void )
{
    struct Window *w = SDL_AmigaWindowAddr( );
    struct MsgPort *reply = CreateMsgPort( );
    SDL_Event event;
    int i, j, seen, oldskip = skipframe;
    const int positions[3][2] = { { 0, 0 }, { 19, 23 }, { 319, 255 } };
    if ( !w || !reply )
        return 0;
    SDL_Surface *screen = SDL_GetVideoSurface( );
    P96Base = OpenLibrary( "Picasso96API.library", 2 );
    int nativeBGRA = P96Base && p96GetBitMapAttr( w->WScreen->RastPort.BitMap, P96BMA_ISP96 ) &&
                     p96GetBitMapAttr( w->WScreen->RastPort.BitMap, P96BMA_RGBFORMAT ) == RGBFB_B8G8R8A8;
    if ( P96Base )
    {
        CloseLibrary( P96Base );
        P96Base = NULL;
    }
    if ( nativeBGRA && (screen->format->Rmask != 0xff00 || screen->format->Gmask != 0xff0000 ||
                        screen->format->Bmask != 0xff000000) )
    {
        puts( "FAIL native BGRA channel masks" );
        return 0;
    }
    while ( SDL_PollEvent( &event ) )
    {
    }
    for ( i = 0; i < 3; i++ )
    {
        struct IntuiMessage msgs[3];
        memset( msgs, 0, sizeof( msgs ) );
        for ( j = 0; j < 3; j++ )
        {
            msgs[j].ExecMessage.mn_Node.ln_Type = NT_MESSAGE;
            msgs[j].ExecMessage.mn_Length = sizeof( msgs[j] );
            msgs[j].ExecMessage.mn_ReplyPort = reply;
            msgs[j].IDCMPWindow = w;
            msgs[j].Class = j ? IDCMP_MOUSEBUTTONS : IDCMP_MOUSEMOVE;
            msgs[j].Code = j == 2 ? IECODE_LBUTTON | IECODE_UP_PREFIX : IECODE_LBUTTON;
            msgs[j].MouseX = w->BorderLeft + (j ? positions[i][0] : 150);
            msgs[j].MouseY = w->BorderTop + (j ? positions[i][1] : 150);
            PutMsg( w->UserPort, (struct Message *)&msgs[j] );
        }
        seen = 0;
        while ( SDL_PollEvent( &event ) )
            if ( event.type == SDL_MOUSEBUTTONDOWN || event.type == SDL_MOUSEBUTTONUP )
            {
                if ( event.button.x != positions[i][0] || event.button.y != positions[i][1] )
                {
                    puts( "FAIL native click coordinates" );
                    return 0;
                }
                seen++;
            }
        if ( seen != 2 )
            return 0;
        for ( j = 0; j < 3; j++ )
            if ( !GetMsg( reply ) )
                return 0;
        checks++;
    }
    {
        struct IntuiMessage msg;
        memset( &msg, 0, sizeof( msg ) );
        msg.ExecMessage.mn_ReplyPort = reply;
        msg.ExecMessage.mn_Length = sizeof( msg );
        msg.IDCMPWindow = w;
        msg.Class = IDCMP_RAWKEY;
        msg.Qualifier = IEQUALIFIER_LSHIFT;
        msg.Code = 0x25;
        PutMsg( w->UserPort, (struct Message *)&msg );
        while ( SDL_PollEvent( &event ) )
        {
        }
        if ( !GetMsg( reply ) || skipframe != oldskip )
        {
            puts( "FAIL Shift triggered Ctrl+Alt shortcut" );
            return 0;
        }
        checks++;
        if ( nativeBGRA )
        {
            SDL_FillRect( screen, NULL, 0 );
            SDL_UpdateRect( screen, 0, 0, 0, 0 );
            SDL_FillRect( screen, NULL, SDL_MapRGB( screen->format, 0xe7, 0x45, 0x26 ) );
            SDL_UpdateRect( screen, 23, 19, 3, 2 );
            if ( (ReadRGBPixel( w->RPort, 25, 20 )&0xffffff) != 0xe74526 ||
                 (ReadRGBPixel( w->RPort, 22, 20 )&0xffffff) != 0 )
            {
                puts( "FAIL native BGRA partial update" );
                return 0;
            }
            CGX_RefreshDisplay( current_video );
            if ( (ReadRGBPixel( w->RPort, 22, 20 )&0xffffff) != 0xe74526 )
            {
                puts( "FAIL native BGRA repaint" );
                return 0;
            }
        }
        msg.Class = IDCMP_REFRESHWINDOW;
        PutMsg( w->UserPort, (struct Message *)&msg );
        seen = 0;
        while ( SDL_PollEvent( &event ) )
            if ( event.type == SDL_VIDEOEXPOSE )
                seen = 1;
        if ( !GetMsg( reply ) || !seen )
        {
            puts( "FAIL native window expose" );
            return 0;
        }
        checks++;
    }
    DeleteMsgPort( reply );
    puts( "PASS native click coordinates, modifier mask and window expose" );
    return 1;
}

// Exercise the audio mixer formats and boundary cases.
static int mixer_cases( void )
{
    unsigned char src[48], dst[48], expected[48], copy[48], table[512];
    const int volumes[] = { 0, 1, 63, 64, 127, 128 };
    int type, len, vi, i;
    for ( i = 0; i < 512; i++ )
        table[i] = i < 128 ? 0 : i - 128 > 254 ? 254 : i - 128;
    for ( type = 0; type < 4; type++ )
        for ( len = 0; len <= 33; len++ )
            for ( vi = 0; vi < 6; vi++ )
            {
                int vol = volumes[vi];
                for ( i = 0; i < 48; i++ )
                {
                    src[i] = (i*73+131) & 255;
                    dst[i] = (i*97+181) & 255;
                }
                memcpy( expected, dst, 48 );
                memcpy( copy, src, 48 );
                for ( i = 0; vol && i < len; i += type < 2 ? 1 : 2 )
                {
                    int a, b, v;
                    if ( type < 2 )
                    {
                        a = src[4 + i];
                        b = expected[4 + i];
                        if ( type == 0 )
                            expected[4 + i] = table[b + (a-128) * vol / 128 + 128];
                        else
                        {
                            if ( a >= 128 )
                                a -= 256;
                            if ( b >= 128 )
                                b -= 256;
                            v = b + a * vol / 128;
                            expected[4 + i] = v > 127 ? 127 : v < -128 ? -128 : v;
                        }
                    }
                    else if ( i + 1 < len )
                    {
                        int lo = type == 3 ? 0 : 1, hi = 1 - lo;
                        a = src[4 + i + lo] + 256 * src[4 + i + hi];
                        b = expected[4 + i + lo] + 256 * expected[4 + i + hi];
                        if ( a >= 32768 )
                            a -= 65536;
                        if ( b >= 32768 )
                            b -= 65536;
                        v = b + a * vol / 128;
                        if ( v > 32767 )
                            v = 32767;
                        if ( v < -32768 )
                            v = -32768;
                        expected[4 + i + lo] = (unsigned)v;
                        expected[4 + i + hi] = (unsigned)v / 256;
                    }
                }
                if ( type == 0 )
                    SDL_MixAudio_m68k_U8( (char *)dst + 4, (char *)src + 4, len, vol, (char *)table );
                if ( type == 1 )
                    SDL_MixAudio_m68k_S8( (char *)dst + 4, (char *)src + 4, len, vol );
                if ( type == 2 )
                    SDL_MixAudio_m68k_S16MSB( (short *)(dst+4), (short *)(src+4), len, vol );
                if ( type == 3 )
                    SDL_MixAudio_m68k_S16LSB( (short *)(dst+4), (short *)(src+4), len, vol );
                if ( memcmp( dst, expected, 48 ) || memcmp( src, copy, 48 ) )
                {
                    printf( "FAIL mixer type=%d len=%d volume=%d\n", type, len, vol );
                    return 0;
                }
                checks++;
            }
    puts( "PASS 816 mixer cases: signed samples, endian order, odd/zero lengths and guards" );
    return 1;
}

// Verify the window state after switching display flags.
static int window_flags( void )
{
    int resize;
    for ( resize = 1; resize >= 0; resize-- )
    {
        SDL_Surface *s = SDL_SetVideoMode( 320, 256, 32, resize ? SDL_RESIZABLE : 0 );
        struct Window *w = SDL_AmigaWindowAddr( );
        if ( !s || !w || !!(s->flags&SDL_RESIZABLE) != resize ||
             !!(w->Flags&WFLG_SIZEGADGET) != resize )
        {
            puts( "FAIL SDL/native resizable flags" );
            return 0;
        }
        checks++;
    }
    {
        SDL_Surface *s = SDL_SetVideoMode( 319, 239, 32, 0 );
        struct Window *w = SDL_AmigaWindowAddr( );
        SDL_Delay( 20 );
        if ( !s || !w || w->Width - w->BorderLeft - w->BorderRight != 319 ||
             w->Height - w->BorderTop - w->BorderBottom != 239 )
        {
            puts( "FAIL SDL/native fixed-window client size" );
            return 0;
        }
        checks++;
    }
    SDL_SetVideoMode( 320, 256, 32, SDL_HWSURFACE );
    SDL_Surface *software = SDL_SetVideoMode( 320, 256, 32, SDL_SWSURFACE );
    if ( !software || !software->pixels || (software->flags&(SDL_HWSURFACE|SDL_DOUBLEBUF)) )
    {
        puts( "FAIL software window after a hardware mode request" );
        return 0;
    }
    SDL_FillRect( software, NULL, SDL_MapRGB( software->format, 0x80, 0x40, 0x20 ) );
    SDL_UpdateRect( software, 0, 0, 0, 0 );
    puts( "PASS SDL/native resizable flags, client geometry and software mode restoration" );
    return 1;
}

static SDL_blit palette_blit;
static int palette_expansions;

// Count full-frame palette expansions while delegating to the selected blitter.
static int count_palette_blit( SDL_Surface *src, SDL_Rect *area, SDL_Surface *dst, SDL_Rect *target )
{
    if ( area->w == src->w && area->h == src->h && dst->format->BitsPerPixel == 32 )
    {
        ++palette_expansions;
    }
    return palette_blit( src, area, dst, target );
}

// Check that presenting an indexed shadow expands it exactly once per frame.
static int indexed_flip( void )
{
    SDL_Surface *screen = SDL_SetVideoMode( 320, 200, 8, SDL_SWSURFACE );
    if ( !screen || screen->format->BitsPerPixel != 8 )
    {
        return 0;
    }
    if ( SDL_GetVideoInfo( )->vfmt->BitsPerPixel != 32 )
    {
        puts( "SKIP indexed flip requires a 32-bit video surface" );
        return 1;
    }
    SDL_UpdateRect( screen, 0, 0, 0, 0 );
    palette_blit = screen->map->sw_blit;
    if ( !palette_blit )
    {
        return 0;
    }
    screen->map->sw_blit = count_palette_blit;
    palette_expansions = 0;
    int result = SDL_Flip( screen );
    int flips = palette_expansions;
    palette_expansions = 0;
    SDL_UpdateRect( screen, 0, 0, 0, 0 );
    int single = palette_expansions;
    SDL_Rect tiles[200];
    for ( int i = 0; i < 200; ++i )
    {
        tiles[i] = (SDL_Rect){ (i%20) * 16, (i/20) * 20, 16, 20 };
    }
    palette_expansions = 0;
    SDL_UpdateRects( screen, SDL_arraysize( tiles ), tiles );
    screen->map->sw_blit = palette_blit;
    int ok = result == 0 && flips == 1 && single == 1 && palette_expansions == 1;
    printf( "%s 320x200 palette expansions: Flip=%d UpdateRect=%d tiles=%d\n",
            ok ? "PASS" : "FAIL", flips, single, palette_expansions );
    return ok;
}

// Check every RGB565 value and the untouched BGRX border around an offset blit.
static int rgb565_bgrx( void )
{
    SDL_Surface *src = SDL_CreateRGBSurface( 0, 259, 256, 16, 0xf800, 0x07e0, 0x001f, 0 );
    SDL_Surface *dst = SDL_CreateRGBSurface( 0, 261, 256, 32, 0xff00, 0xff0000, 0xff000000, 0 );
    SDL_Rect from = { 1, 0, 256, 256 }, to = { 3, 0, 0, 0 };
    int x, y, ok = 0;
    if ( src && dst )
    {
        SDL_FillRect( dst, NULL, 0x12345678 );
        for ( y = 0; y < 256; ++y )
        {
            Uint16 *row = (Uint16 *)((Uint8 *)src->pixels + y * src->pitch);
            for ( x = 0; x < 256; ++x )
            {
                row[x + 1] = y * 256 + x;
            }
        }
        ok = SDL_BlitSurface( src, &from, dst, &to ) == 0;
        for ( y = 0; ok && y < 256; ++y )
        {
            for ( x = 0; x < dst->w; ++x )
            {
                Uint32 expected = 0x12345678;
                if ( x >= 3 && x < 259 )
                {
                    unsigned p = y * 256 + x - 3;
                    expected = SDL_MapRGB( dst->format, (p >> 11) * 8, ((p >> 5) & 63) * 4, (p & 31) * 8 );
                }
                if ( get32( dst, x, y ) != expected )
                {
                    ok = 0;
                    break;
                }
            }
        }
    }
    SDL_FreeSurface( dst );
    SDL_FreeSurface( src );
    printf( "%s RGB565 to BGRX: 65536 colours and offset rows\n", ok ? "PASS" : "FAIL" );
    return ok;
}

// Run the native SDL regression checks.
static int correctness( void )
{
    const int widths[] = { 1, 2, 3, 7, 16, 17, 31, 65, 641 };
    int s, d, w, c, k;
    for ( s = 0; s < 4; s++ )
        for ( d = 0; d < 4; d++ )
            for ( w = 0; w < 9; w++ )
                for ( c = 0; c < 3; c++ )
                    for ( k = 0; k < 2; k++ )
                        if ( !rectangle_case( s, d, widths[w], c, k ) )
                            return 0;
    puts( "PASS format matrix, clipping, empty rectangles, pitches, guards, colorkey" );
    if ( !alpha_copy( ) || !alpha_blend( ) || !overlapping_copy( ) || !swap_tail( ) || !alpha_matrix( ) ||
         !native_window_events( ) || !mixer_cases( ) || !window_flags( ) || !indexed_flip( ) || !rgb565_bgrx( ) )
        return 0;
    printf( "PASS %u regression cases\n", checks );
    return 1;
}

// Measure the SDL blit workload.
static int benchmark( FILE *out, const char *name, int sf, int df, int type )
{
    SDL_Surface *s =
        surface32( 640, 480, sf, type == 2 ? ~(layouts[sf][0]|layouts[sf][1]|layouts[sf][2]) : 0 );
    SDL_Surface *d = type == 4 ? SDL_CreateRGBSurface( 0, 640, 480, 16, 0xf800, 0x7e0, 0x1f, 0 )
                               : surface32( 640, 480, df, 0 );
    double start, elapsed;
    unsigned frames = 0, digest;
    if ( !s || !d )
        return 0;
    pattern( s );
    SDL_SetAlpha( s, type == 2 ? SDL_SRCALPHA : 0, 255 );
    if ( type == 1 )
        SDL_SetColorKey( s, SDL_SRCCOLORKEY, get32( s, 0, 0 ) );
    if ( type == 3 )
        SDL_SetAlpha( s, SDL_SRCALPHA, 128 );
    SDL_FillRect( d, 0, 0 );
    SDL_BlitSurface( s, 0, d, 0 );
    start = now( );
    do
    {
        if ( SDL_BlitSurface( s, 0, d, 0 ) < 0 )
            return 0;
        frames++;
    }
    while ( now( ) - start < .4 );
    elapsed = now( ) - start;
    /* Deterministic digest: one blit onto a reset destination, independent of speed. */
    SDL_FillRect( d, 0, 0 );
    SDL_BlitSurface( s, 0, d, 0 );
    digest = hash_bytes( d->pixels, d->pitch * d->h );
    fprintf( out, "%s,%u,%.9f,%.6f,%u\n", name, frames, elapsed, elapsed * 1000 / frames, digest );
    fflush( out );
    printf( "BENCH %s %.3f ms/blit\n", name, elapsed * 1000 / frames );
    SDL_FreeSurface( s );
    SDL_FreeSurface( d );
    return 1;
}

// Run the sdl tests checks.
int main( int argc, char **argv )
{
    int benchOnly = argc > 1 && !strcmp( argv[1], "--bench" );
    const char *path = argc > 2 ? argv[2] : "results.csv";
    FILE *out;
    int ok = 1;
    setvbuf( stdout, 0, _IONBF, 0 );
    if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) < 0 )
    {
        puts( SDL_GetError( ) );
        return 20;
    }
    if ( !SDL_SetVideoMode( 320, 256, 32, SDL_SWSURFACE ) )
    {
        puts( SDL_GetError( ) );
        return 20;
    }
    SDL_WM_SetCaption( benchOnly ? "SDL12 baseline tests" : "SDL12-RTG fork tests", 0 );
    if ( !benchOnly )
        ok = correctness( );
    out = fopen( path, "w" );
    if ( !out )
        ok = 0;
    if ( ok )
    {
        fputs( "test,iterations,seconds,ms_per_blit,checksum\n", out );
        ok = benchmark( out, "XRGB-to-RGBX", 0, 1, 0 ) && benchmark( out, "RGBX-to-XRGB", 1, 0, 0 ) &&
             benchmark( out, "XRGB-to-BGRX", 0, 3, 0 ) && benchmark( out, "RGBX-to-XBGR", 1, 2, 0 ) &&
             benchmark( out, "XRGB-copy", 0, 0, 0 ) && benchmark( out, "32-to-565", 0, 0, 4 ) &&
             benchmark( out, "colorkey-32", 0, 1, 1 ) && benchmark( out, "per-pixel-alpha", 0, 1, 2 ) &&
             benchmark( out, "surface-alpha", 0, 1, 3 );
    }
    if ( out )
        fclose( out );
    SDL_Quit( );
    puts( ok ? "PASS: SDL tests completed" : "FAIL: SDL tests" );
    return ok ? 0 : 20;
}
