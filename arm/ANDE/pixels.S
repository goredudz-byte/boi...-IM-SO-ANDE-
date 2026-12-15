// Nearest-neighbour scanline, 16.16 source step. AAPCS64.
.text
.global scale_row
.type scale_row,%function
scale_row:
    mov w4,wzr
.global scale_span
.type scale_span,%function
scale_span:
    cbz w2,2f
1:  lsr w5,w4,#16
    ldr w6,[x1,w5,uxtw #2]
    orr w6,w6,#0xff000000
    str w6,[x0],#4
    add w4,w4,w3
    subs w2,w2,#1
    b.ne 1b
2:  ret
.section .note.GNU-stack,"",%progbits
