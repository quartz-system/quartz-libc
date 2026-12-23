#ifndef MICA_THREADS_H
#define MICA_THREADS_H

#include <stdatomic.h>

typedef struct mica_thread *thrd_t;
typedef int (*thrd_start_t)(void *);

enum {
    thrd_success,
    thrd_nomem,
    thrd_error,
    thrd_busy
};

int thrd_create(thrd_t *thread, thrd_start_t start, void *arg);
int thrd_join(thrd_t thread, int *result);
_Noreturn void thrd_exit(int result);

typedef struct { atomic_int state; } mtx_t;
enum { mtx_plain = 0 };

int mtx_init(mtx_t *mutex, int type);
int mtx_lock(mtx_t *mutex);
int mtx_trylock(mtx_t *mutex);
int mtx_unlock(mtx_t *mutex);
void mtx_destroy(mtx_t *mutex);

#endif
