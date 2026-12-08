        .text
        .even
        .globl _SDL_RTGThreadEntry

| Recover the opening process's A4, then pass the remaining string in A0.
_SDL_RTGThreadEntry:
        move.l  a4,-(sp)
        moveq   #0,d0
1:
        moveq   #0,d1
        move.b  (a0)+,d1
        cmp.b   #32,d1
        beq.s   2f
        sub.b   #48,d1
        mulu.l  #10,d0
        add.l   d1,d0
        bra.s   1b
2:
        move.l  d0,a4
        jsr     _RunThread
        move.l  (sp)+,a4
        rts
