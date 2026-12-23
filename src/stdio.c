#include <errno.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

struct mica_file {
    int fd;
    atomic_flag lock;
    int error;
    int eof;
    int readable;
    int writable;
    struct mica_file *next;
    size_t used;
    size_t capacity;
    unsigned char buffer[1024];
};

static FILE input = {.fd = 0, .lock = ATOMIC_FLAG_INIT, .readable = 1};
static FILE output = {.fd = 1, .lock = ATOMIC_FLAG_INIT, .writable = 1, .capacity = 1024};
static FILE errors = {.fd = 2, .lock = ATOMIC_FLAG_INIT, .writable = 1};
static atomic_flag streams_lock = ATOMIC_FLAG_INIT;
static FILE *streams;
FILE *stdin = &input;
FILE *stdout = &output;
FILE *stderr = &errors;

static void lock(atomic_flag *flag)
{
    while (atomic_flag_test_and_set_explicit(flag, memory_order_acquire))
        ;
}

static void unlock(atomic_flag *flag)
{
    atomic_flag_clear_explicit(flag, memory_order_release);
}

FILE *fopen(const char *restrict path, const char *restrict mode)
{
    int access;
    switch (*mode) {
    case 'r': access = O_RDONLY; break;
    case 'w': access = O_WRONLY | O_CREAT | O_TRUNC; break;
    case 'a': access = O_WRONLY | O_CREAT | O_APPEND; break;
    default: errno = EINVAL; return NULL;
    }

    int update = 0;
    for (const char *p = mode + 1; *p; ++p) {
        switch (*p) {
        case '+': update = 1; break;
        case 'b': break;
        case 'e': access |= O_CLOEXEC; break;
        case 'x':
            if (*mode == 'w') {
                access |= O_EXCL;
                break;
            }
            /* fall through */
        default: errno = EINVAL; return NULL;
        }
    }
    if (update)
        access = (access & ~O_WRONLY) | O_RDWR;

    FILE *stream = malloc(sizeof(*stream));
    if (stream == NULL)
        return NULL;
    int fd = openat(AT_FDCWD, path, access, 0666);
    if (fd < 0) {
        free(stream);
        return NULL;
    }

    *stream = (FILE){
        .fd = fd,
        .lock = ATOMIC_FLAG_INIT,
        .readable = *mode == 'r' || update,
        .writable = *mode != 'r' || update,
        .capacity = sizeof(stream->buffer),
    };
    lock(&streams_lock);
    stream->next = streams;
    streams = stream;
    unlock(&streams_lock);
    return stream;
}

static size_t write_bytes(FILE *stream, const unsigned char *data, size_t length)
{
    size_t written = 0;
    while (written < length) {
        ssize_t n = write(stream->fd, data + written, length - written);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (n == 0)
                errno = EIO;
            stream->error = 1;
            break;
        }
        written += (size_t)n;
    }
    return written;
}

static int flush(FILE *stream)
{
    size_t written = write_bytes(stream, stream->buffer, stream->used);
    stream->used -= written;
    if (stream->used != 0) {
        memmove(stream->buffer, stream->buffer + written, stream->used);
        return EOF;
    }
    return 0;
}

size_t fwrite(const void *restrict data, size_t size, size_t count, FILE *restrict stream)
{
    if (size == 0 || count == 0)
        return 0;

    lock(&stream->lock);
    if (!stream->writable || count > SIZE_MAX / size) {
        stream->error = 1;
        errno = stream->writable ? EOVERFLOW : EBADF;
        unlock(&stream->lock);
        return 0;
    }

    const unsigned char *bytes = data;
    size_t length = size * count;
    size_t copied = 0;
    if (stream->capacity == 0) {
        copied = write_bytes(stream, bytes, length);
    } else {
        while (copied < length) {
            if (stream->used == stream->capacity && flush(stream) == EOF)
                break;
            size_t chunk = stream->capacity - stream->used;
            if (chunk > length - copied)
                chunk = length - copied;
            memcpy(stream->buffer + stream->used, bytes + copied, chunk);
            copied += chunk;
            stream->used += chunk;
        }
    }
    unlock(&stream->lock);
    return copied / size;
}

size_t fread(void *restrict data, size_t size, size_t count, FILE *restrict stream)
{
    if (size == 0 || count == 0)
        return 0;
    lock(&stream->lock);
    if (!stream->readable || count > SIZE_MAX / size) {
        stream->error = 1;
        errno = stream->readable ? EOVERFLOW : EBADF;
        unlock(&stream->lock);
        return 0;
    }
    size_t received = 0;
    size_t length = size * count;
    while (!stream->eof && received < length) {
        ssize_t n = read(stream->fd, (unsigned char *)data + received, length - received);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            if (n == 0)
                stream->eof = 1;
            else
                stream->error = 1;
            break;
        }
        received += (size_t)n;
    }
    unlock(&stream->lock);
    return received / size;
}

int fclose(FILE *stream)
{
    int saved_errno = 0;
    int result = 0;
    int dynamic = stream != &input && stream != &output && stream != &errors;
    if (dynamic) {
        lock(&streams_lock);
        FILE **link = &streams;
        while (*link != stream)
            link = &(*link)->next;
        *link = stream->next;
        unlock(&streams_lock);
    }

    if (fflush(stream) == EOF) {
        result = EOF;
        saved_errno = errno;
    }
    if (close(stream->fd) < 0 && result == 0) {
        result = EOF;
        saved_errno = errno;
    }
    if (dynamic) {
        free(stream);
    } else {
        stream->fd = -1;
        stream->used = 0;
    }
    if (result == EOF)
        errno = saved_errno;
    return result;
}

int fflush(FILE *stream)
{
    if (stream == NULL) {
        int out = fflush(stdout);
        int err = fflush(stderr);
        int result = out == EOF || err == EOF ? EOF : 0;
        lock(&streams_lock);
        for (FILE *file = streams; file != NULL; file = file->next) {
            if (fflush(file) == EOF)
                result = EOF;
        }
        unlock(&streams_lock);
        return result;
    }
    lock(&stream->lock);
    int result = flush(stream);
    unlock(&stream->lock);
    return result;
}

int ferror(FILE *stream)
{
    lock(&stream->lock);
    int result = stream->error;
    unlock(&stream->lock);
    return result;
}

int feof(FILE *stream)
{
    lock(&stream->lock);
    int result = stream->eof;
    unlock(&stream->lock);
    return result;
}

void clearerr(FILE *stream)
{
    lock(&stream->lock);
    stream->error = 0;
    stream->eof = 0;
    unlock(&stream->lock);
}
