.text
.globl _Exit
.type _Exit, @function
_Exit:
    movl $231, %eax  /* Linux x86-64 exit_group */
    syscall
    ud2
.size _Exit, .-_Exit

.section .note.GNU-stack,"",@progbits
