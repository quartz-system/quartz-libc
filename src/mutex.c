#include <errno.h>
#include <stdint.h>
#include <pthread.h>
#include <stddef.h>
#include <threads.h>

#include "syscall-x86_64.h"

int mtx_init(mtx_t *mutex, int type)
{
    if (type != mtx_plain)
        return thrd_error;
    atomic_init(&mutex->state, 0);
    return thrd_success;
}

int mtx_lock(mtx_t *mutex)
{
    int expected = 0;
    if (atomic_compare_exchange_strong_explicit(&mutex->state, &expected, 1,
                                                memory_order_acquire, memory_order_relaxed))
        return thrd_success;

    /* State 2 tells the owner that unlocking may need to wake a waiter. */
    while (atomic_exchange_explicit(&mutex->state, 2, memory_order_acquire) != 0) {
        long status = syscall4(202, (intptr_t)&mutex->state, 128, 2, 0);
        if (status < 0 && status != -EINTR && status != -EAGAIN)
            return thrd_error;
    }
    return thrd_success;
}

int mtx_trylock(mtx_t *mutex)
{
    int expected = 0;
    return atomic_compare_exchange_strong_explicit(&mutex->state, &expected, 1,
                                                   memory_order_acquire, memory_order_relaxed)
        ? thrd_success : thrd_busy;
}

int mtx_unlock(mtx_t *mutex)
{
    if (atomic_exchange_explicit(&mutex->state, 0, memory_order_release) == 2)
        syscall4(202, (intptr_t)&mutex->state, 129, 1, 0);
    return thrd_success;
}

void mtx_destroy(mtx_t *mutex)
{
    (void)mutex;
}

int pthread_mutex_init(pthread_mutex_t *restrict mutex,
                       const pthread_mutexattr_t *restrict attributes)
{
    if (attributes != NULL)
        return EINVAL;
    mtx_init(mutex, mtx_plain);
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t *mutex)
{
    return mtx_lock(mutex) == thrd_success ? 0 : EINVAL;
}

int pthread_mutex_trylock(pthread_mutex_t *mutex)
{
    return mtx_trylock(mutex) == thrd_success ? 0 : EBUSY;
}

int pthread_mutex_unlock(pthread_mutex_t *mutex)
{
    mtx_unlock(mutex);
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *mutex)
{
    mtx_destroy(mutex);
    return 0;
}
