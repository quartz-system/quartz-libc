#ifndef MICA_TLS_H
#define MICA_TLS_H

#include <stddef.h>

struct tls_allocation {
    void *mapping;
    size_t length;
    void *thread_pointer;
};

struct tls_allocation __mica_tls_allocate(void);

#endif
