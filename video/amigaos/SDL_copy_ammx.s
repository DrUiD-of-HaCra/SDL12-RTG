; Optional AC68080 AMMX copy, GCC stack ABI. LGPL-2.1-or-later.
        section code,code
        xdef    _SDL_AmigaCopyAMMX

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
