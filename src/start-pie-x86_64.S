.text
.globl _start
.type _start, @function
_start:
    xorl %ebp, %ebp
    cld
    movq %rsp, %r12
    andq $-16, %rsp
    leaq __ehdr_start(%rip), %rdi
    leaq _DYNAMIC(%rip), %rsi
    call __mica_relocate
    movq (%r12), %rdi
    leaq 8(%r12), %rsi
    leaq 16(%r12,%rdi,8), %rdx
    call __mica_start
.size _start, .-_start
.section .note.GNU-stack,"",@progbits
