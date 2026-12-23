#include <stdint.h>
#include <string.h>

void *memcpy(void *restrict dest, const void *restrict src, size_t count)
{
    unsigned char *out = dest;
    const unsigned char *in = src;
    for (size_t i = 0; i < count; ++i)
        out[i] = in[i];
    return dest;
}

void *memmove(void *dest, const void *src, size_t count)
{
    unsigned char *out = dest;
    const unsigned char *in = src;

    if ((uintptr_t)out - (uintptr_t)in < count) {
        while (count != 0) {
            --count;
            out[count] = in[count];
        }
    } else {
        for (size_t i = 0; i < count; ++i)
            out[i] = in[i];
    }
    return dest;
}

void *memset(void *dest, int value, size_t count)
{
    unsigned char *out = dest;
    for (size_t i = 0; i < count; ++i)
        out[i] = (unsigned char)value;
    return dest;
}

int memcmp(const void *left, const void *right, size_t count)
{
    const unsigned char *a = left;
    const unsigned char *b = right;
    for (size_t i = 0; i < count; ++i) {
        if (a[i] != b[i])
            return a[i] - b[i];
    }
    return 0;
}

size_t strlen(const char *str)
{
    const char *end = str;
    while (*end != '\0')
        ++end;
    return (size_t)(end - str);
}

int strcmp(const char *left, const char *right)
{
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return *a - *b;
}
