.text
.globl __mica_clone
.hidden __mica_clone
.type __mica_clone, @function
# stack, tid address, thread pointer
__mica_clone:
    movq %rdx, %r8
    movq %rsi, %r10
    movq %rsi, %rdx
    movq %rdi, %rsi
    # CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND | CLONE_THREAD |
    # CLONE_SYSVSEM | CLONE_SETTLS | CLONE_PARENT_SETTID | CLONE_CHILD_CLEARTID
    movl $0x3d0f00, %edi
    movl $56, %eax
    syscall
    testq %rax, %rax
    jne .Lparent
    xorl %ebp, %ebp
    movq (%rsp), %rdi
    call __mica_thread_start
    ud2
.Lparent:
    ret
.size __mica_clone, .-__mica_clone
.section .note.GNU-stack,"",@progbits
