#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "elf-x86_64.h"
#include "mapping-x86_64.h"
#include "syscall-x86_64.h"
#include "tls.h"

extern int main(int argc, char **argv);

char **environ;
static _Thread_local int error_number;

int *__errno_location(void)
{
    return &error_number;
}

extern const unsigned char __ehdr_start[] __attribute__((visibility("hidden")));
static const struct mica_phdr *tls_header;
static uintptr_t load_bias;
static size_t page_size;

long sysconf(int name)
{
    if (name == _SC_PAGESIZE)
        return (long)page_size;
    errno = EINVAL;
    return -1;
}

struct tls_allocation __mica_tls_allocate(void)
{
    const struct mica_phdr *tls = tls_header;
    size_t align = tls->p_align < sizeof(void *) ? sizeof(void *) : tls->p_align;
    size_t bias = tls->p_vaddr & (align - 1);
    size_t span = (tls->p_memsz + bias + align - 1) & ~(align - 1);
    size_t length = span + align + sizeof(void *);
    void *mapping = map_pages(length);
    if (mapping == NULL)
        return (struct tls_allocation){0};

    uintptr_t base = ((uintptr_t)mapping + align - 1) & ~(align - 1);
    memcpy((void *)(base + bias), (const void *)(load_bias + tls->p_vaddr), tls->p_filesz);
    void **thread = (void **)(base + span);
    *thread = thread;
    return (struct tls_allocation){mapping, length, thread};
}

static void init_tls(char **envp)
{
    while (*envp++ != NULL)
        ;

    const struct mica_auxv *aux = (const void *)envp;
    const struct mica_phdr *headers = NULL;
    size_t count = 0;
    for (; aux->type != AT_NULL; ++aux) {
        if (aux->type == AT_PHDR)
            headers = (const void *)(uintptr_t)aux->value;
        if (aux->type == AT_PHNUM)
            count = aux->value;
        if (aux->type == AT_PAGESZ)
            page_size = aux->value;
    }

    /* The first load segment contains the ELF header. */
    for (size_t i = 0; headers && i < count; ++i) {
        if (headers[i].p_type == PT_LOAD && headers[i].p_offset == 0) {
            load_bias = (uintptr_t)__ehdr_start - headers[i].p_vaddr;
            break;
        }
    }

    /* Relocations are complete. Protect full pages in the ELF RELRO range. */
    if (page_size != 0) {
        uintptr_t page_mask = ~(uintptr_t)(page_size - 1);
        for (size_t i = 0; headers && i < count; ++i) {
            if (headers[i].p_type != PT_GNU_RELRO)
                continue;
            uintptr_t address = load_bias + headers[i].p_vaddr;
            uintptr_t begin = address & page_mask;
            uintptr_t end = (address + headers[i].p_memsz) & page_mask;
            if (end > begin && syscall4(10, (intptr_t)begin, end - begin, 1, 0) != 0)
                _Exit(127);
        }
    }

    /* x86-64 local-exec TLS lives below the thread pointer. */
    for (size_t i = 0; headers && i < count; ++i) {
        const struct mica_phdr *tls = &headers[i];
        if (tls->p_type != PT_TLS)
            continue;
        tls_header = tls;
        struct tls_allocation initial = __mica_tls_allocate();
        if (initial.mapping != NULL &&
            syscall4(158, 0x1002, (intptr_t)initial.thread_pointer, 0, 0) == 0)
            return;
        break;
    }
    _Exit(127);
}

__attribute__((visibility("hidden")))
_Noreturn void __mica_start(int argc, char **argv, char **envp)
{
    environ = envp;
    init_tls(envp);
    int status = main(argc, argv);
    fflush(NULL);
    _Exit(status);
}

_Noreturn void abort(void)
{
    enum { SIGABRT_NUMBER = 6 };
    unsigned long mask = 1UL << (SIGABRT_NUMBER - 1);
    long pid = getpid();
    long tid = syscall4(186, 0, 0, 0, 0);

    /* Unblock SIGABRT and give an installed handler one chance to run. */
    syscall4(14, 1, (intptr_t)&mask, 0, sizeof mask);
    syscall4(234, pid, tid, SIGABRT_NUMBER, 0);

    /* A returning handler or ignored signal still terminates the process. */
    unsigned long default_action[4] = {0};
    syscall4(13, SIGABRT_NUMBER, (intptr_t)default_action, 0, sizeof mask);
    syscall4(14, 1, (intptr_t)&mask, 0, sizeof mask);
    syscall4(234, pid, tid, SIGABRT_NUMBER, 0);
    _Exit(128 + SIGABRT_NUMBER);
}
