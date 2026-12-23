#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    if (openat(AT_FDCWD, argv[1], O_RDONLY) != -1 || errno != ENOENT)
        return 2;
    int fd = open(argv[1], O_CREAT | O_EXCL | O_WRONLY, 0600);
    if (fd < 0 || write(fd, "  -0x2a!", 8) != 8 || close(fd) != 0 || errno != ENOENT)
        return 3;
    struct stat info;
    if (stat(argv[1], &info) != 0 || !S_ISREG(info.st_mode) ||
        info.st_size != 8 || (info.st_mode & 0777) != 0600)
        return 14;
    if (getpid() <= 0 || sysconf(_SC_PAGESIZE) != 4096 || errno != ENOENT)
        return 15;
    char buffer[16];
    fd = openat(AT_FDCWD, argv[1], O_RDONLY);
    if (fd < 0 || read(fd, buffer, sizeof buffer) != 8 || read(fd, buffer + 8, 1) != 0)
        return 4;
    buffer[8] = '\0';
    if (close(fd) != 0 || close(fd) != -1 || errno != EBADF ||
        read(-1, buffer, 1) != -1 || errno != EBADF ||
        write(-1, buffer, 1) != -1 || errno != EBADF)
        return 5;
    char *end;
    if (strtol(buffer, &end, 0) != -42 || *end != '!' || errno != EBADF)
        return 6;
    if (strtol("-9223372036854775808", &end, 10) != LONG_MIN || *end || errno != EBADF)
        return 7;
    if (strtol("92233720368547758080x", &end, 10) != LONG_MAX || *end != 'x' || errno != ERANGE)
        return 8;
    if (strtoul("-18446744073709551616xyz", &end, 10) != ULONG_MAX || *end != 'x' || errno != ERANGE)
        return 9;
    if (strtoul("-1", &end, 10) != ULONG_MAX || *end || errno != ERANGE)
        return 10;
    const char *empty = " +?";
    if (strtol(empty, &end, 0) != 0 || end != empty)
        return 11;
    if (strtol("0x", &end, 16) != 0 || *end != 'x')
        return 12;
    if (strtol("10", NULL, 1) != 0 || errno != EINVAL)
        return 13;
    return 0;
}
