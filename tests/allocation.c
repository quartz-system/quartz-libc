#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

static _Thread_local volatile int initialized = 17;
_Alignas(64) static _Thread_local volatile unsigned char zero_initialized;

static int check_small_allocations(void)
{
    enum { count = 2000 };
    void *blocks[count];
    uintptr_t first, last;

    for (size_t i = 0; i < count; ++i) {
        blocks[i] = malloc(24);
        if (blocks[i] == NULL)
            return 1;
        memset(blocks[i], (int)(i % 251), 24);
    }
    first = (uintptr_t)blocks[0];
    last = (uintptr_t)blocks[1];
    if (last <= first || last - first >= 4096)
        return 2;

    /* Exercise slabs becoming available again after filling up. */
    void *reused = blocks[0];
    free(blocks[0]);
    blocks[0] = calloc(24, 1);
    if (blocks[0] != reused)
        return 3;
    for (size_t i = 0; i < 24; ++i) {
        if (((unsigned char *)blocks[0])[i] != 0)
            return 4;
    }
    for (size_t i = 1; i < count; ++i) {
        if (((unsigned char *)blocks[i])[15] != i % 251)
            return 5;
        free(blocks[i]);
    }
    free(blocks[0]);
    return 0;
}

int main(void)
{
    if (errno != 0 || initialized != 17 || zero_initialized != 0 ||
        (uintptr_t)&zero_initialized % 64 != 0)
        return 10;
    zero_initialized = 1;
    errno = 123;
    free(NULL);
    void *empty = malloc(0);
    void *other = calloc(0, 32);
    if (!empty || !other || empty == other)
        return 1;
    free(empty);
    free(other);

    if (errno != 123)
        return 11;
    if (malloc(SIZE_MAX) != NULL || errno != ENOMEM)
        return 2;
    errno = 0;
    if (calloc(SIZE_MAX / 2 + 1, 2) != NULL || errno != ENOMEM)
        return 12;
    errno = 0;
    if (malloc(PTRDIFF_MAX / 2) != NULL || errno != ENOMEM)
        return 13;

    const size_t length = 8193;
    unsigned char *data = calloc(length, 1);
    if (!data || (uintptr_t)data % _Alignof(max_align_t) != 0)
        return 3;
    for (size_t i = 0; i < length; ++i) {
        if (data[i] != 0)
            return 4;
    }
    memcpy(data, "mica", 5);
    errno = 0;
    if (realloc(data, SIZE_MAX) != NULL || errno != ENOMEM || memcmp(data, "mica", 5) != 0)
        return 5;

    data = realloc(data, 5);
    if (!data || memcmp(data, "mica", 5) != 0)
        return 6;
    data = realloc(data, length * 2);
    if (!data || memcmp(data, "mica", 5) != 0)
        return 7;
    if (realloc(data, 0) != NULL)
        return 8;
    data = realloc(NULL, 1);
    if (!data)
        return 9;
    free(data);
    int small = check_small_allocations();
    if (small != 0)
        return 20 + small;
    if (mmap(NULL, 0, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0) != MAP_FAILED ||
        errno != EINVAL)
        return 30;
    unsigned char *mapping = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
                                 MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mapping == MAP_FAILED)
        return 31;
    *mapping = 42;
    if (mprotect(mapping, 4096, PROT_READ) != 0 || *mapping != 42 ||
        munmap(mapping, 4096) != 0)
        return 32;
    return 0;
}
