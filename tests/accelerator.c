/* RTG board checks for PiStorm/Emu68 and Vampire. LGPL-2.1-or-later. */
#include <SDL/SDL.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <proto/cybergraphics.h>
#include <cybergraphx/cybergraphics.h>
#include <intuition/intuition.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Time RAM, RTG submission and a whole copy/present loop independently.
static int measure( SDL_Surface *src, SDL_Surface *screen, int operation )
{
    const char *names[] = { "ram", "present", "copy+present" };
    Uint32 start = SDL_GetTicks( );
    Uint32 elapsed;
    int frames = 0;
    do
    {
        if ( operation != 1 && SDL_BlitSurface( src, NULL, screen, NULL ) )
        {
            return 0;
        }
        if ( operation != 0 && SDL_Flip( screen ) )
        {
            return 0;
        }
        ++frames;
        elapsed = SDL_GetTicks( ) - start;
    }
    while ( elapsed < 400 );
    printf( "%s frames=%d ms=%lu\n", names[operation], frames, (unsigned long)elapsed );
    return 1;
}

// Check the copy threshold, vector tails and unaligned starts.
static int check_copy( void )
{
    const int widths[] = { 31, 32, 33, 39, 40, 65, 257 };
    Uint8 input[1104], output[1104];
    Uint8 *src = input + 16 - ((ULONG)input & 7);
    Uint8 *dst = output + 16 - ((ULONG)output & 7);
    for ( int i = 0; i < sizeof( input ); ++i )
    {
        input[i] = (i * 73 + i / 17) & 255;
    }
    for ( int i = 0; i < SDL_arraysize( widths ); ++i )
    {
        int bytes = widths[i] * 4;
        for ( int offset = 0; offset <= 4; offset += 4 )
        {
            memset( output, 0xa5, sizeof( output ) );
            SDL_Surface *a = SDL_CreateRGBSurfaceFrom( src + offset, widths[i], 1, 32, bytes,
                                                       0xff0000, 0xff00, 0xff, 0 );
            SDL_Surface *b = SDL_CreateRGBSurfaceFrom( dst + offset, widths[i], 1, 32, bytes,
                                                       0xff0000, 0xff00, 0xff, 0 );
            int ok = a && b && !SDL_BlitSurface( a, NULL, b, NULL );
            SDL_FreeSurface( a );
            SDL_FreeSurface( b );
            int first = dst + offset - output;
            for ( int k = 0; k < sizeof( output ); ++k )
            {
                Uint8 expected = k >= first && k < first + bytes ? src[offset+k-first] : 0xa5;
                if ( !ok || output[k] != expected )
                {
                    printf( "FAIL copy width=%d offset=%d byte=%d\n", widths[i], offset, k );
                    return 0;
                }
            }
        }
    }
    puts( "PASS 14 packed copies with guards" );
    return 1;
}

// Use an aligned and deterministic payload for board-to-board comparisons.
static int measure_aligned( void )
{
    const int bytes = 320 * 200 * 4;
    Uint8 *input = malloc( bytes + 8 );
    Uint8 *output = malloc( bytes + 8 );
    int ok = 0;
    if ( input && output )
    {
        Uint8 *src = input + (-(ULONG)input & 7);
        Uint8 *dst = output + (-(ULONG)output & 7);
        for ( int i = 0; i < bytes; ++i )
        {
            src[i] = (i * 29 + i / 11) & 255;
        }
        SDL_Surface *a = SDL_CreateRGBSurfaceFrom( src, 320, 200, 32, 1280, 0xff0000, 0xff00, 0xff, 0 );
        SDL_Surface *b = SDL_CreateRGBSurfaceFrom( dst, 320, 200, 32, 1280, 0xff0000, 0xff00, 0xff, 0 );
        printf( "aligned 320x200x32 attn080=%d\n", !!(SysBase->AttnFlags & (1UL<<10)) );
        ok = a && b && measure( a, b, 0 ) && !memcmp( src, dst, bytes );
        SDL_FreeSurface( a );
        SDL_FreeSurface( b );
    }
    free( output );
    free( input );
    return ok;
}

// Check the submitted colour and borders on the actual RTG bitmap.
static int probe( struct Library *CyberGfxBase, int bits )
{
    SDL_Surface *s = SDL_SetVideoMode( 320, 200, bits, SDL_SWSURFACE );
    struct Window *w = SDL_AmigaWindowAddr( );
    if ( !s || !w || !s->pixels || s->format->BitsPerPixel != bits ||
         s->pitch < 320 * (bits/8) || (s->flags & SDL_HWSURFACE) )
    {
        return 0;
    }
    SDL_ShowCursor( SDL_DISABLE );
    SDL_PumpEvents( );
    SDL_PixelFormat *f = s->format;
    printf( "320x200x%d pitch=%d masks=%08lx,%08lx,%08lx format=%lu\n", bits, s->pitch,
            (ULONG)f->Rmask, (ULONG)f->Gmask, (ULONG)f->Bmask,
            GetCyberMapAttr( w->RPort->BitMap, CYBRMATTR_PIXFMT ) );
    SDL_Surface *src = SDL_CreateRGBSurface( 0, s->w, s->h, bits, f->Rmask, f->Gmask, f->Bmask, 0 );
    SDL_Rect tile = { 7, 9, 17, 3 };
    int ok = src && !SDL_FillRect( src, NULL, 0 ) &&
             !SDL_FillRect( src, &tile, SDL_MapRGB( f, 255, 0, 0 ) );
    for ( int operation = 0; ok && operation < 3; ++operation )
    {
        ok = measure( src, s, operation );
    }
    SDL_FreeSurface( src );
    Uint8 rgb[19 * 3];
    if ( !ok || ReadPixelArray( rgb, 0, 0, sizeof( rgb ), w->RPort, 6, 10, 19, 1, RECTFMT_RGB ) != 19 )
    {
        return 0;
    }
    for ( int x = 0; x < 19; ++x )
    {
        Uint8 *p = rgb + 3 * x;
        if ( p[1] || p[2] || (x > 0 && x < 18 ? p[0] < 248 : p[0] != 0) )
        {
            printf( "FAIL pixel x=%d rgb=%d,%d,%d\n", x + 6, p[0], p[1], p[2] );
            return 0;
        }
    }
    return 1;
}

// Record the machine flags and exercise the floating-point audio conversion setup.
int main( int argc, char **argv )
{
    unsigned flags = SysBase->AttnFlags;
    setvbuf( stdout, NULL, _IONBF, 0 );
    printf( "AttnFlags=%04x\n", flags );
    if ( argc == 2 && !strcmp( argv[1], "--no-fpu" ) &&
         (flags & (AFF_68881 | AFF_68882 | AFF_FPU40)) )
    {
        puts( "FAIL FPU enabled" );
        return 10;
    }
    struct Library *cgx = OpenLibrary( "cybergraphics.library", 40 );
    SDL_AudioCVT cvt;
    int ok = cgx && SDL_Init( SDL_INIT_VIDEO | SDL_INIT_TIMER ) == 0 &&
             SDL_BuildAudioCVT( &cvt, AUDIO_U8, 1, 11025, AUDIO_U8, 1, 22050 ) == 1 &&
             cvt.len_ratio == 2.0 && probe( cgx, 16 ) && probe( cgx, 32 ) &&
             check_copy( ) && measure_aligned( );
    if ( !ok )
    {
        printf( "FAIL accelerator %s\n", SDL_GetError( ) );
    }
    SDL_Quit( );
    if ( cgx )
    {
        CloseLibrary( cgx );
    }
    if ( ok )
    {
        puts( "PASS accelerator" );
    }
    return ok ? 0 : 10;
}
