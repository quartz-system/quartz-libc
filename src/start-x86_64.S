.text
.globl _start
.type _start, @function
_start:
    xorl %ebp, %ebp
    cld
    movq (%rsp), %rdi
    leaq 8(%rsp), %rsi
    leaq 16(%rsp,%rdi,8), %rdx
    andq $-16, %rsp
    call __mica_start
.size _start, .-_start

.section .note.GNU-stack,"",@progbits
