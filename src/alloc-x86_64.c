#include <errno.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "mapping-x86_64.h"

#define SLAB_SIZE (64 * 1024)

struct slab;
union allocation {
    struct {
        size_t size;
        size_t capacity;
        struct slab *slab;
    } info;
    max_align_t alignment;
    union allocation *next;
};

struct slab {
    struct slab *prev;
    struct slab *next;
    union allocation *free_blocks;
    size_t offset;
    size_t live;
};

static const size_t capacities[] = {16, 32, 64, 128, 256, 512, 1024};
#define CLASS_COUNT (sizeof(capacities) / sizeof(capacities[0]))
static struct slab *available[CLASS_COUNT];
static atomic_flag heap_lock = ATOMIC_FLAG_INIT;

static size_t size_class(size_t size)
{
    size_t index = 0;
    while (index < CLASS_COUNT && capacities[index] < size)
        ++index;
    return index;
}

static void lock_heap(void)
{
    while (atomic_flag_test_and_set_explicit(&heap_lock, memory_order_acquire))
        __asm__ volatile ("pause");
}

static void unlock_heap(void)
{
    atomic_flag_clear_explicit(&heap_lock, memory_order_release);
}

static void link_slab(size_t index, struct slab *slab)
{
    slab->prev = NULL;
    slab->next = available[index];
    if (slab->next != NULL)
        slab->next->prev = slab;
    available[index] = slab;
}

static void unlink_slab(size_t index, struct slab *slab)
{
    if (slab->prev != NULL)
        slab->prev->next = slab->next;
    else
        available[index] = slab->next;
    if (slab->next != NULL)
        slab->next->prev = slab->prev;
    slab->prev = NULL;
    slab->next = NULL;
}

static size_t block_stride(size_t index)
{
    size_t align = _Alignof(max_align_t);
    return (sizeof(union allocation) + capacities[index] + align - 1) & ~(align - 1);
}

static int slab_full(const struct slab *slab, size_t stride)
{
    return slab->free_blocks == NULL && slab->offset + stride > SLAB_SIZE;
}

static union allocation *allocate_small(size_t index)
{
    size_t stride = block_stride(index);
    lock_heap();
    struct slab *slab = available[index];
    if (slab == NULL) {
        slab = map_pages(SLAB_SIZE);
        if (slab == NULL) {
            unlock_heap();
            return NULL;
        }
        size_t align = _Alignof(max_align_t);
        slab->offset = (sizeof(*slab) + align - 1) & ~(align - 1);
        link_slab(index, slab);
    }

    union allocation *block = slab->free_blocks;
    if (block != NULL) {
        slab->free_blocks = block->next;
    } else {
        block = (void *)((unsigned char *)slab + slab->offset);
        slab->offset += stride;
    }
    ++slab->live;
    if (slab_full(slab, stride))
        unlink_slab(index, slab);
    unlock_heap();

    block->info.capacity = capacities[index];
    block->info.slab = slab;
    return block;
}

void *malloc(size_t size)
{
    if (size > PTRDIFF_MAX - sizeof(union allocation)) {
        errno = ENOMEM;
        return NULL;
    }

    size_t index = size_class(size);
    union allocation *block;
    if (index < CLASS_COUNT) {
        block = allocate_small(index);
    } else {
        block = map_pages(sizeof(*block) + size);
        if (block != NULL) {
            block->info.capacity = size;
            block->info.slab = NULL;
        }
    }
    if (block == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    block->info.size = size;
    return block + 1;
}

void free(void *ptr)
{
    if (ptr == NULL)
        return;

    union allocation *block = (union allocation *)ptr - 1;
    struct slab *slab = block->info.slab;
    if (slab == NULL) {
        unmap_pages(block, sizeof(*block) + block->info.capacity);
        return;
    }

    size_t index = size_class(block->info.capacity);
    lock_heap();
    if (slab_full(slab, block_stride(index)))
        link_slab(index, slab);
    block->next = slab->free_blocks;
    slab->free_blocks = block;
    if (--slab->live == 0 && (slab->prev != NULL || slab->next != NULL)) {
        unlink_slab(index, slab);
        unmap_pages(slab, SLAB_SIZE);
    }
    unlock_heap();
}

void *calloc(size_t count, size_t size)
{
    if (size != 0 && count > SIZE_MAX / size) {
        errno = ENOMEM;
        return NULL;
    }

    size_t length = count * size;
    void *ptr = malloc(length);
    if (ptr != NULL && length <= capacities[CLASS_COUNT - 1])
        memset(ptr, 0, length);
    return ptr;
}

void *realloc(void *ptr, size_t size)
{
    if (ptr == NULL)
        return malloc(size);
    if (size == 0) {
        free(ptr);
        return NULL;
    }

    union allocation *block = (union allocation *)ptr - 1;
    if (size <= block->info.capacity) {
        block->info.size = size;
        return ptr;
    }

    void *next = malloc(size);
    if (next == NULL)
        return NULL;

    memcpy(next, ptr, block->info.size);
    free(ptr);
    return next;
}
