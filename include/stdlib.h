#ifndef MICA_STDLIB_H
#define MICA_STDLIB_H
#include <stddef.h>

void *malloc(size_t size);
void *calloc(size_t count, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);

long strtol(const char *restrict text, char **restrict end, int base);
unsigned long strtoul(const char *restrict text, char **restrict end, int base);

_Noreturn void _Exit(int status);
_Noreturn void abort(void);

#endif
