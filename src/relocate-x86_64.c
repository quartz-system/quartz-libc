#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

enum {
    DT_NULL = 0, DT_NEEDED = 1, DT_RELA = 7, DT_RELASZ = 8, DT_RELAENT = 9,
    DT_REL = 17, DT_JMPREL = 23, DT_RELR = 36, R_X86_64_RELATIVE = 8
};

struct dynamic_entry {
    int64_t tag;
    uint64_t value;
};

struct relocation {
    uint64_t offset;
    uint64_t info;
    int64_t addend;
};

__attribute__((visibility("hidden")))
void __mica_relocate(uintptr_t base, const struct dynamic_entry *entry)
{
    const struct relocation *rela = NULL;
    size_t bytes = 0;
    for (; entry->tag != DT_NULL; ++entry) {
        switch (entry->tag) {
        case DT_RELA:
            rela = (const void *)(base + entry->value);
            break;
        case DT_RELASZ:
            bytes = entry->value;
            break;
        case DT_RELAENT:
            if (entry->value != sizeof(*rela))
                _Exit(127);
            break;
        case DT_NEEDED:
        case DT_REL:
        case DT_JMPREL:
        case DT_RELR:
            _Exit(127);
        }
    }
    if (bytes % sizeof(*rela) || (bytes && rela == NULL))
        _Exit(127);

    for (size_t i = 0; i < bytes / sizeof(*rela); ++i) {
        if (rela[i].info != R_X86_64_RELATIVE)
            _Exit(127);
        *(uintptr_t *)(base + rela[i].offset) = base + (uintptr_t)rela[i].addend;
    }
}
