#include <stdint.h>
#include <sys/mman.h>

#include "syscall-x86_64.h"

void *mmap(void *address, size_t length, int prot, int flags, int fd, off_t offset)
{
    return (void *)(intptr_t)syscall_result(syscall6(9, (intptr_t)address, (long)length,
                                                  prot, flags, fd, offset));
}

int munmap(void *address, size_t length)
{
    return (int)syscall_result(syscall4(11, (intptr_t)address, (long)length, 0, 0));
}

int mprotect(void *address, size_t length, int prot)
{
    return (int)syscall_result(syscall4(10, (intptr_t)address, (long)length, prot, 0));
}
