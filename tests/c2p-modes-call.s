        section code,code
        xdef    _clock_probe,_call_bitmap
        xref    _c2p1x1_8_c5_bm,_c2p1x1_8_c5_bm_040

; Repeat 262144 dependent integer additions with a small instruction footprint.
_clock_probe:
        move.l  #8191,d1
        moveq   #1,d0
.loop:
        rept    32
        add.l   d0,d0
        endr
        dbra    d1,.loop
        rts

; Pass arbitrary full screen dimensions and zero offsets to either bitmap routine.
_call_bitmap:
        movem.l d2-d3,-(sp)
        move.l  12(sp),d0
        move.l  16(sp),d1
        move.l  20(sp),a0
        move.l  24(sp),a1
        moveq   #0,d2
        moveq   #0,d3
        tst.l   28(sp)
        bne.s   .tuned
        jsr     _c2p1x1_8_c5_bm
        bra.s   .done
.tuned:
        jsr     _c2p1x1_8_c5_bm_040
.done:
        movem.l (sp)+,d2-d3
        rts
