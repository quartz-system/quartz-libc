#ifndef MICA_UNISTD_H
#define MICA_UNISTD_H

#include <sys/types.h>


ssize_t read(int fd, void *buffer, size_t count);
ssize_t write(int fd, const void *buffer, size_t count);
int close(int fd);
pid_t getpid(void);

#define _SC_PAGESIZE 30
#define _SC_PAGE_SIZE _SC_PAGESIZE
long sysconf(int name);

extern char **environ;

#endif
