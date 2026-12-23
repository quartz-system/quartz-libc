#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;
    if (strcmp(argv[1], "error") == 0) {
        if (fwrite("mica", 1, 4, stdout) != 4 || fflush(stdout) != EOF ||
            errno != EBADF || !ferror(stdout))
            return 2;
        clearerr(stdout);
        return ferror(stdout) ? 3 : 0;
    }

    if (strcmp(argv[1], "file") == 0) {
        FILE *file = fopen("stdio-file", "w+");
        if (!file || fwrite("mica", 2, 2, file) != 2 || fflush(NULL) != 0 ||
            fclose(file) != 0)
            return 9;
        file = fopen("stdio-file", "rb");
        char text[8];
        if (!file || fread(text, 2, 3, file) != 2 || memcmp(text, "mica", 4) ||
            !feof(file) || ferror(file))
            return 10;
        clearerr(file);
        if (feof(file) || fwrite("x", 1, 1, file) != 0 || errno != EBADF ||
            !ferror(file) || fclose(file) != 0)
            return 11;
        return 0;
    }

    char data[1536];
    memset(data, 'a', sizeof data);
    if (fwrite(data, sizeof data, 1, stdout) != 1 || ferror(stdout) ||
        fflush(NULL) != 0)
        return 4;

    int fd = openat(AT_FDCWD, argv[1], O_RDONLY);
    if (fd < 0)
        return 5;
    size_t length = 0;
    for (;;) {
        ssize_t n = read(fd, data, sizeof data);
        if (n < 0)
            return 6;
        if (n == 0)
            break;
        for (ssize_t i = 0; i < n; ++i) {
            if (data[i] != 'a')
                return 7;
        }
        length += (size_t)n;
    }
    return close(fd) == 0 && length == sizeof data ? 0 : 8;
}
