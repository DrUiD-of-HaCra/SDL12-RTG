/* Internal classic 68k AMMX routines, GCC stack ABI. LGPL-2.1-or-later. */
#ifndef SDL_AMIGA_AMMX_H
#define SDL_AMIGA_AMMX_H

#include <exec/execbase.h>
#include <proto/exec.h>
#ifndef AFF_68080
#define AFF_68080 (1UL<<10)
#endif

// Copy aligned 32-byte blocks.
extern void SDL_AmigaCopyAMMX( const Uint8 *src, Uint8 *dst, size_t blocks );

// Repeat a packed 32-bit pattern across aligned 32-byte blocks.
extern void SDL_AmigaFillAMMX( Uint8 *dst, Uint32 pattern, size_t blocks );

// Expand aligned groups of four RGB565 pixels to BGRX.
extern void SDL_Amiga565BGRXAMMX( const Uint8 *src, Uint32 *dst, size_t groups );

// Pack four XRGB longwords per iteration.
extern void SDL_Pack565AMMX( const Uint32 *src, Uint16 *dst, size_t groups );

// Pack from src[1], with one extra pixel available before and after the group span.
extern void SDL_PackOffset565AMMX( const Uint32 *src, Uint16 *dst, size_t groups );

// Process aligned pairs in the Left blitter.
extern void SDL_LeftAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Process aligned pairs in the Right blitter.
extern void SDL_RightAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Process aligned pairs in the Swap blitter.
extern void SDL_SwapAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Process aligned pairs in the KeyLeft blitter.
extern void SDL_KeyLeftAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Process aligned pairs in the KeyRight blitter.
extern void SDL_KeyRightAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Process aligned pairs in the KeySwap blitter.
extern void SDL_KeySwapAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Process aligned pairs in the KeyCopy blitter.
extern void SDL_KeyCopyAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 mask, Uint32 key );

// Blend two pixels per iteration in the HalfXRGB blitter.
extern void SDL_HalfXRGBAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 alpha );

// Blend two pixels per iteration in the HalfRGBX blitter.
extern void SDL_HalfRGBXAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 alpha );

// Blend two pixels per iteration in the SurfaceXRGB blitter.
extern void SDL_SurfaceXRGBAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 alpha );

// Blend two pixels per iteration in the SurfaceRGBX blitter.
extern void SDL_SurfaceRGBXAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 alpha );

// Blend two pixels per iteration in the PixelARGB blitter.
extern void SDL_PixelARGBAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 alpha );

// Blend two pixels per iteration in the PixelRGBA blitter.
extern void SDL_PixelRGBAAMMX( const Uint32 *src, Uint32 *dst, size_t pairs, Uint32 alpha );

// Return a common pixel prefix for two aligned 32-bit spans, or -1 to use scalar code.
static inline int SDL_AMMXPrefix32( const Uint32 *src, const Uint32 *dst, int width )
{
    if ( width < 32 || (((ULONG)src ^ (ULONG)dst) & 7) || ((ULONG)src & 3) ||
         !(SysBase->AttnFlags & AFF_68080) )
    {
        return -1;
    }
    return ((ULONG)src & 4) != 0;
}

#endif
