#ifndef MICA_MAPPING_X86_64_H
#define MICA_MAPPING_X86_64_H

#include <stddef.h>

#include "syscall-x86_64.h"

static inline void *map_pages(size_t length)
{
    /* Linux x86-64 mmap: anonymous, private, read/write. */
    unsigned long result = (unsigned long)syscall6(9, 0, (long)length, 3, 0x22, -1, 0);
    return result >= (unsigned long)-4095 ? NULL : (void *)result;
}

static inline void unmap_pages(void *address, size_t length)
{
    syscall4(11, (long)address, (long)length, 0, 0);
}

#endif
