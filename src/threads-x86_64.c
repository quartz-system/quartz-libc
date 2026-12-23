#include <errno.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <threads.h>

#include "mapping-x86_64.h"
#include "syscall-x86_64.h"
#include "tls.h"

#define STACK_SIZE (1024 * 1024)
#define GUARD_SIZE 4096

struct mica_thread {
    _Atomic int tid;
    _Atomic int result;
    thrd_start_t start;
    void *arg;
    void *stack;
    struct tls_allocation tls;
};

static _Thread_local thrd_t self;

long __mica_clone(void *stack, _Atomic int *tid, void *tls);

_Noreturn void thrd_exit(int result)
{
    if (self != NULL)
        atomic_store_explicit(&self->result, result, memory_order_release);
    syscall4(60, result, 0, 0, 0);
    __builtin_trap();
}

_Noreturn void __mica_thread_start(thrd_t thread)
{
    self = thread;
    thrd_exit(thread->start(thread->arg));
}

static void destroy_thread(thrd_t thread)
{
    if (thread->stack != NULL)
        unmap_pages(thread->stack, STACK_SIZE);
    if (thread->tls.mapping != NULL)
        unmap_pages(thread->tls.mapping, thread->tls.length);
    free(thread);
}

int thrd_create(thrd_t *thread, thrd_start_t start, void *arg)
{
    thrd_t state = calloc(1, sizeof(*state));
    if (state == NULL)
        return thrd_nomem;

    atomic_init(&state->tid, 0);
    atomic_init(&state->result, 0);
    state->start = start;
    state->arg = arg;
    state->stack = map_pages(STACK_SIZE);
    state->tls = __mica_tls_allocate();
    if (state->stack == NULL || state->tls.mapping == NULL ||
        syscall4(10, (intptr_t)state->stack, GUARD_SIZE, 0, 0) != 0) {
        destroy_thread(state);
        return thrd_nomem;
    }

    void **stack = (void **)((unsigned char *)state->stack + STACK_SIZE - 16);
    *stack = state;
    long result = __mica_clone(stack, &state->tid, state->tls.thread_pointer);
    if (result < 0) {
        destroy_thread(state);
        return result == -ENOMEM ? thrd_nomem : thrd_error;
    }
    *thread = state;
    return thrd_success;
}

int thrd_join(thrd_t thread, int *result)
{
    if (thread == self)
        return thrd_error;

    int tid;
    while ((tid = atomic_load_explicit(&thread->tid, memory_order_acquire)) != 0) {
        /* The kernel clears the child TID and wakes a shared futex on exit. */
        long status = syscall4(202, (intptr_t)&thread->tid, 0, tid, 0);
        if (status < 0 && status != -EINTR && status != -EAGAIN)
            return thrd_error;
    }
    int value = atomic_load_explicit(&thread->result, memory_order_acquire);
    if (result != NULL)
        *result = value;
    destroy_thread(thread);
    return thrd_success;
}
