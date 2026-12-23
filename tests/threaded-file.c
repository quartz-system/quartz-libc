#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <threads.h>
#include <unistd.h>
#include <fcntl.h>

struct job {
    int fd;
    long value;
};

static _Thread_local int worker_marker = 29;

static int process_file(void *arg)
{
    struct job *job = arg;
    char data[64];
    size_t used = 0;

    if (errno || worker_marker != 29)
        return 1;
    worker_marker = 30;
    while (used < sizeof(data) - 1) {
        ssize_t count = read(job->fd, data + used, sizeof(data) - 1 - used);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0)
            return 2;
        if (!count)
            break;
        used += (size_t)count;
    }
    data[used] = '\0';
    char *end;
    errno = 0;
    long value = strtol(data, &end, 10);
    if (errno || end == data || *end != '\n' || end[1] || value > LONG_MAX / 2 ||
        value < LONG_MIN / 2)
        return 3;
    job->value = value * 2;
    if (close(-1) != -1 || errno != EBADF)
        return 4;
    thrd_exit(7);
}

static int print_result(long value)
{
    char result[32];
    char *end = result + sizeof result;
    char *p = end;
    unsigned long magnitude = value < 0 ? -(unsigned long)value : (unsigned long)value;
    *--p = '\n';
    do {
        *--p = (char)('0' + magnitude % 10);
        magnitude /= 10;
    } while (magnitude);
    if (value < 0)
        *--p = '-';
    size_t length = (size_t)(end - p);
    return fwrite(p, 1, length, stdout) == length ? 0 : 1;
}

static mtx_t counter_lock;
static pthread_mutex_t posix_lock = PTHREAD_MUTEX_INITIALIZER;
static int counter;

static int count_updates(void *unused)
{
    (void)unused;
    for (int i = 0; i < 20000; ++i) {
        if (mtx_lock(&counter_lock) != thrd_success)
            return 1;
        ++counter;
        if (mtx_unlock(&counter_lock) != thrd_success)
            return 2;
    }
    return 0;
}

static int check_mutex(void)
{
    thrd_t workers[4];
    if (pthread_mutex_lock(&posix_lock) != 0 ||
        pthread_mutex_trylock(&posix_lock) != EBUSY ||
        pthread_mutex_unlock(&posix_lock) != 0)
        return 1;
    if (mtx_init(&counter_lock, mtx_plain) != thrd_success ||
        mtx_lock(&counter_lock) != thrd_success ||
        mtx_trylock(&counter_lock) != thrd_busy ||
        mtx_unlock(&counter_lock) != thrd_success)
        return 1;

    for (size_t i = 0; i < 4; ++i)
        if (thrd_create(&workers[i], count_updates, NULL) != thrd_success)
            return 2;

    for (size_t i = 0; i < 4; ++i) {
        int result;
        if (thrd_join(workers[i], &result) != thrd_success || result != 0)
            return 3;
    }

    mtx_destroy(&counter_lock);
    return counter == 80000 ? 0 : 4;
}

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    int dir = openat(AT_FDCWD, argv[1], O_RDONLY);
    if (dir < 0)
        return 2;

    struct job job = {0};
    for (int i = 0; i < 200; ++i) {
        job.fd = openat(dir, "input", O_RDONLY);
        if (job.fd < 0)
            return 3;
        errno = EINVAL;
        thrd_t worker;
        int result;
        if (thrd_create(&worker, process_file, &job) != thrd_success ||
            thrd_join(worker, &result) != thrd_success || result != 7 ||
            errno != EINVAL || worker_marker != 29)
            return 4;
        if (close(job.fd) != 0)
            return 5;
    }
    if (close(dir) != 0)
        return 6;
    if (check_mutex() != 0)
        return 7;
    return print_result(job.value);
}
