; Optional AC68080 row operations. GCC stack ABI, positive counts only.
; LGPL-2.1-or-later.
        section code,code

; Reduce four XRGB pixels to big-endian RGB565.
        xdef    _SDL_Pack565AMMX
_SDL_Pack565AMMX:
        move.l  d2,-(sp)
        move.l  8(sp),a0
        move.l  12(sp),a1
        move.l  16(sp),d2
.loop:
        load    (a0)+,d0
        load    (a0)+,d1
        pack3216 d0,d1,(a1)+
        subq.l  #1,d2
        bne.s   .loop
        move.l  (sp)+,d2
        rts

; Form two aligned pairs from three overlapping loads. The caller guarantees
; one extra readable pixel at each end, inside the same source row.
        xdef    _SDL_PackOffset565AMMX
_SDL_PackOffset565AMMX:
        movem.l d2-d3,-(sp)
        move.l  12(sp),a0
        move.l  16(sp),a1
        move.l  20(sp),d3
.loop:
        load    (a0)+,d0
        load    (a0)+,d1
        load    (a0),d2
        vperm   #$456789ab,d0,d1,d0
        vperm   #$456789ab,d1,d2,d1
        pack3216 d0,d1,(a1)+
        subq.l  #1,d3
        bne.s   .loop
        movem.l (sp)+,d2-d3
        rts

; Permute two pixels per iteration. Compare both words of each original key.
blit32  macro
        xdef    \1
\1:
        movem.l d2-d5,-(sp)
        move.l  20(sp),a0
        move.l  24(sp),a1
        move.l  28(sp),d1
        move.l  32(sp),d5
        vperm   #$45674567,d5,d5,d5
        ifne    \3
        move.l  36(sp),d2
        vperm   #$45674567,d2,d2,d2
        endc
.loop:
        load    (a0)+,d0
        ifne    \3
        pcmpeqw d2,d0,d3
        vperm   #$23016745,d3,d3,d4
        pand    d4,d3,d3
        endc
        pand    d5,d0,d0
        ifne    \2
        vperm   #\2,d0,d0,d0
        endc
        ifne    \3
        load    (a1),d4
        bsel    d4,d3,d0
        endc
        store   d0,(a1)+
        subq.l  #1,d1
        bne.s   .loop
        movem.l (sp)+,d2-d5
        rts
        endm

        blit32  _SDL_LeftAMMX,$12305674,0
        blit32  _SDL_RightAMMX,$30127456,0
        blit32  _SDL_SwapAMMX,$32107654,0
        blit32  _SDL_KeyLeftAMMX,$12305674,1
        blit32  _SDL_KeyRightAMMX,$30127456,1
        blit32  _SDL_KeySwapAMMX,$32107654,1
        blit32  _SDL_KeyCopyAMMX,0,1

; Average two RGBX pixels, rounding up and clearing both X bytes.
half32  macro
        xdef    \1
\1:
        movem.l d2-d3,-(sp)
        move.l  12(sp),a0
        move.l  16(sp),a1
        move.l  20(sp),d2
        move.l  #$ffffff00,d3
        vperm   #$45674567,d3,d3,d3
.loop:
        load    (a0)+,d0
        load    (a1),d1
        ifne    \2
        vperm   #$12305674,d0,d0,d0
        endc
        pavgb   d0,d1,d0
        pand    d3,d0,d0
        store   d0,(a1)+
        subq.l  #1,d2
        bne.s   .loop
        movem.l (sp)+,d2-d3
        rts
        endm

        half32  _SDL_HalfXRGBAMMX,1
        half32  _SDL_HalfRGBXAMMX,0

; Blend two pixels. Each word computes (src-dst)*alpha + (dst<<8) + 255.
; Use lanes R0,B0,R1,B1 and G0,0,G1,0. Preserve the entire old pixel at alpha zero.
alpha32 macro
        xdef    \1
\1:
        movem.l d2-d7/a2,-(sp)
        move.l  32(sp),a0
        move.l  36(sp),a1
        move.l  40(sp),a2
        moveq   #0,d7
        vperm   #$45674567,d7,d7,d7
        move.l  #$00ff00ff,d6
        vperm   #$45674567,d6,d6,d6
        ifeq    \4
        move.l  44(sp),d5
        vperm   #$87878787,d5,d7,d5
        endc
.loop:
        load    (a0)+,d0
        load    (a1),d1
        ifne    \4
        vperm   #\4,d0,d7,d5
        endc
        vperm   #\2,d0,d7,d2
        vperm   #\3,d0,d7,d3
        vperm   #$80828486,d1,d7,d4
        psubw   d4,d2,d2
        pmull   d5,d2,d2
        paddw   d6,d2,d2
        vperm   #$08284868,d1,d7,d4
        paddw   d4,d2,d2
        vperm   #$81888588,d1,d7,d4
        psubw   d4,d3,d3
        pmull   d5,d3,d3
        paddw   d6,d3,d3
        vperm   #$18885888,d1,d7,d4
        paddw   d4,d3,d3
        vperm   #$082a4c6e,d2,d3,d2
        ifne    \4
        pcmpeqw d7,d5,d4
        bsel    d1,d4,d2
        endc
        store   d2,(a1)+
        subq.l  #1,a2
        move.l  a2,d0
        bne.w   .loop
        movem.l (sp)+,d2-d7/a2
        rts
        endm

        alpha32 _SDL_SurfaceXRGBAMMX,$81838587,$82888688,0
        alpha32 _SDL_SurfaceRGBXAMMX,$80828486,$81888588,0
        alpha32 _SDL_PixelARGBAMMX,$81838587,$82888688,$80808484
        alpha32 _SDL_PixelRGBAAMMX,$80828486,$81888588,$83838787
