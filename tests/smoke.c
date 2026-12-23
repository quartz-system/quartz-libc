#include <stdlib.h>
#include <string.h>
#include <unistd.h>


int main(int argc, char **argv)
{
    char buffer[8];

    if (argc != 2 || argv[2] != NULL || environ[0] == NULL ||
        strcmp(environ[0], "MICA_TEST=present") != 0 || environ[1] != NULL)
        return 1;
    if (strcmp(argv[1], "exit") == 0)
        _Exit(37);
    if (strcmp(argv[1], "argument") != 0 || strlen(argv[1]) != 8)
        return 2;
    if (memset(buffer, 0x1ff, sizeof buffer) != buffer ||
        (unsigned char)buffer[7] != 255)
        return 3;
    if (memcpy(buffer, "abcd", 5) != buffer || memcmp(buffer, "abcd", 5) != 0)
        return 4;
    if (memmove(buffer + 1, buffer, 5) != buffer + 1 ||
        memcmp(buffer, "aabcd", 6) != 0)
        return 5;
    if (memmove(buffer, buffer + 1, 5) != buffer ||
        strcmp(buffer, "abcd") != 0)
        return 6;
    if (memcmp("\xff", "\0", 1) <= 0 || strcmp("\xff", "\0") <= 0 ||
        memcmp("x", "y", 0) != 0 || strlen("") != 0)
        return 7;
    return 0;
}
