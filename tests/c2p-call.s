        section code,code
        xdef    _kalms_call

; Adapt GCC stack arguments to the Kalms register ABI for 320-wide frames.
_kalms_call:
        movem.l d2-d3/d5/a2,-(sp)
        move.l  20(sp),a2
        move.l  #320,d0
        move.l  24(sp),d1
        moveq   #0,d2
        moveq   #0,d3
        move.l  #10240,d5
        move.l  28(sp),a0
        move.l  32(sp),a1
        jsr     (a2)
        movem.l (sp)+,d2-d3/d5/a2
        rts
