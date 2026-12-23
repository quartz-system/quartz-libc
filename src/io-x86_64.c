#include <fcntl.h>
#include <stdarg.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/stat.h>

#include "syscall-x86_64.h"

static unsigned int open_mode(int flags, va_list args)
{
    if ((flags & O_CREAT) || (flags & O_TMPFILE) == O_TMPFILE)
        return va_arg(args, unsigned int);
    return 0;
}

int openat(int dirfd, const char *path, int flags, ...)
{
    va_list args;
    va_start(args, flags);
    unsigned int mode = open_mode(flags, args);
    va_end(args);
    return (int)syscall_result(syscall4(257, dirfd, (intptr_t)path, flags, mode));
}

int open(const char *path, int flags, ...)
{
    va_list args;
    va_start(args, flags);
    unsigned int mode = open_mode(flags, args);
    va_end(args);
    return openat(AT_FDCWD, path, flags, mode);
}

pid_t getpid(void)
{
    return (pid_t)syscall4(39, 0, 0, 0, 0);
}

ssize_t read(int fd, void *buffer, size_t count)
{
    return syscall_result(syscall4(0, fd, (intptr_t)buffer, (long)count, 0));
}

ssize_t write(int fd, const void *buffer, size_t count)
{
    return syscall_result(syscall4(1, fd, (intptr_t)buffer, (long)count, 0));
}

int close(int fd)
{
    return (int)syscall_result(syscall4(3, fd, 0, 0, 0));
}

int fstatat(int dirfd, const char *restrict path, struct stat *restrict result, int flags)
{
    return (int)syscall_result(syscall4(262, dirfd, (intptr_t)path, (intptr_t)result, flags));
}

int stat(const char *restrict path, struct stat *restrict result)
{
    return fstatat(AT_FDCWD, path, result, 0);
}

int lstat(const char *restrict path, struct stat *restrict result)
{
    return fstatat(AT_FDCWD, path, result, AT_SYMLINK_NOFOLLOW);
}

int fstat(int fd, struct stat *result)
{
    return (int)syscall_result(syscall4(5, fd, (intptr_t)result, 0, 0));
}
