; Optional AC68080 AMMX blitters, GCC stack ABI. LGPL-2.1-or-later.
        section code,code
        xdef    _SDL_AmigaCopyAMMX
        xdef    _SDL_AmigaFillAMMX
        xdef    _SDL_Amiga565BGRXAMMX

; Copy aligned spans using only the two caller-saved data registers for vectors.
_SDL_AmigaCopyAMMX:
        move.l  d2,-(sp)
        move.l  8(sp),a0
        move.l  12(sp),a1
        move.l  16(sp),d2
        beq.s   .done
.loop:
        load    (a0)+,d0
        load    (a0)+,d1
        store   d0,(a1)+
        store   d1,(a1)+
        load    (a0)+,d0
        load    (a0)+,d1
        store   d0,(a1)+
        store   d1,(a1)+
        subq.l  #1,d2
        bne.s   .loop
.done:
        move.l  (sp)+,d2
        rts

; Duplicate one packed longword and fill aligned 32-byte blocks.
_SDL_AmigaFillAMMX:
        move.l  4(sp),a0
        move.l  8(sp),d0
        move.l  12(sp),d1
        beq.s   .done
        vperm   #$45674567,d0,d0,d0
.loop:
        store   d0,(a0)+
        store   d0,(a0)+
        store   d0,(a0)+
        store   d0,(a0)+
        subq.l  #1,d1
        bne.s   .loop
.done:
        rts

; Expand four RGB565 pixels to BGRX with SDL's zero-filled low bits.
_SDL_Amiga565BGRXAMMX:
        movem.l d2-d3,-(sp)
        move.l  12(sp),a0
        move.l  16(sp),a1
        move.l  20(sp),d3
        beq.s   .done
        move.l  #$00f8fcf8,d2
        vperm   #$45674567,d2,d2,d2
.loop:
        unpack1632 (a0)+,d0:d1
        pand    d2,d0,d0
        pand    d2,d1,d1
        vperm   #$32107654,d0,d0,d0
        vperm   #$32107654,d1,d1,d1
        store   d0,(a1)+
        store   d1,(a1)+
        subq.l  #1,d3
        bne.s   .loop
.done:
        movem.l (sp)+,d2-d3
        rts
