; SDL test only. Run inside the experimental interpreter.
        section code,code
        xdef    _CheckAMMX

; Check both addressing modes, register halves, CCR and address increments.
_CheckAMMX:
        movem.l d2-d3/a2-a3,-(sp)
        move.l  20(sp),a0
        move.l  24(sp),a1
        lea     16(a0),a2
        lea     16(a1),a3
        moveq   #-1,d2
        move.w  ccr,d2
        load    (a0)+,d0
        load    (a0)+,d1
        store   d1,(a1)+
        store   d0,(a1)+
        move.w  ccr,d3
        cmp.b   d2,d3
        bne.s   .failed
        cmpa.l  a2,a0
        bne.s   .failed
        cmpa.l  a3,a1
        bne.s   .failed
        cmp.l   #$89abcdef,d0
        bne.s   .failed
        cmp.l   #$10203040,d1
        bne.s   .failed
        load    (a0),d2
        store   d2,(a1)
        cmpa.l  a2,a0
        bne.s   .failed
        cmpa.l  a3,a1
        bne.s   .failed
        moveq   #1,d0
        bra.s   .exit
.failed:
        moveq   #0,d0
.exit:
        movem.l (sp)+,d2-d3/a2-a3
        rts
