#ifndef MICA_ELF_X86_64_H
#define MICA_ELF_X86_64_H

#include <stdint.h>

/* Linux x86-64 initial stack and ELF program header layout. */
enum { AT_NULL = 0, AT_PHDR = 3, AT_PHNUM = 5, AT_PAGESZ = 6, PT_LOAD = 1, PT_TLS = 7, PT_GNU_RELRO = 0x6474e552 };

struct mica_auxv {
    uint64_t type;
    uint64_t value;
};

struct mica_phdr {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
};

#endif
