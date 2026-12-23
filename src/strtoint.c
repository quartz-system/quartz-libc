#include <errno.h>
#include <limits.h>
#include <stdlib.h>

static unsigned digit_value(unsigned char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'z')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'Z')
        return c - 'A' + 10;
    return 36;
}

static unsigned long parse(const char *text, char **end, int base,
                           unsigned long positive_limit, unsigned long negative_limit,
                           int *negative, int *overflow)
{
    if (end != NULL)
        *end = (char *)text;
    if (base != 0 && (base < 2 || base > 36)) {
        errno = EINVAL;
        return 0;
    }

    const char *p = text;
    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        ++p;
    *negative = *p == '-';
    if (*p == '-' || *p == '+')
        ++p;

    if ((base == 0 || base == 16) && p[0] == '0' &&
        (p[1] == 'x' || p[1] == 'X') && digit_value(p[2]) < 16) {
        p += 2;
        base = 16;
    } else if (base == 0) {
        base = *p == '0' ? 8 : 10;
    }

    unsigned long limit = *negative ? negative_limit : positive_limit;
    unsigned long cutoff = limit / (unsigned)base;
    unsigned long remainder = limit % (unsigned)base;
    unsigned long value = 0;
    const char *first = p;
    for (unsigned digit; (digit = digit_value(*p)) < (unsigned)base; ++p) {
        if (value > cutoff || (value == cutoff && digit > remainder)) {
            *overflow = 1;
            break;
        }
        value = value * (unsigned)base + digit;
    }
    if (*overflow) {
        while (digit_value(*p) < (unsigned)base)
            ++p;
        errno = ERANGE;
        value = limit;
    }
    if (end != NULL && p != first)
        *end = (char *)p;
    return value;
}

long strtol(const char *restrict text, char **restrict end, int base)
{
    int negative = 0;
    int overflow = 0;
    const unsigned long negative_limit = (unsigned long)LONG_MAX + 1;
    unsigned long value = parse(text, end, base, LONG_MAX, negative_limit, &negative, &overflow);
    if (value == negative_limit)
        return LONG_MIN;
    return negative ? -(long)value : (long)value;
}

unsigned long strtoul(const char *restrict text, char **restrict end, int base)
{
    int negative = 0;
    int overflow = 0;
    unsigned long value = parse(text, end, base, ULONG_MAX, ULONG_MAX, &negative, &overflow);
    return negative && !overflow ? -value : value;
}
