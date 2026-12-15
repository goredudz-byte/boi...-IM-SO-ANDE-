.text
.globl scale_row
.type scale_row,@function
# SysV x86-64: rdi dst, rsi src, edx width, ecx 16.16 step
scale_row:
    test %edx,%edx
    jle 2f
    xor %r8d,%r8d
.globl scale_span
.type scale_span,@function
scale_span:
    test %edx,%edx
    jle 2f
1:  mov %r8d,%eax
    shr $16,%eax
    mov (%rsi,%rax,4),%eax
    or $0xff000000,%eax
    mov %eax,(%rdi)
    add $4,%rdi
    add %ecx,%r8d
    dec %edx
    jne 1b
2:  ret
.size scale_row,.-scale_row
.section .note.GNU-stack,"",@progbits
