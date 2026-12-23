#ifndef MICA_ERRNO_H
#define MICA_ERRNO_H

#define EINTR 4
#define ENOENT 2
#define EIO 5
#define EBADF 9
#define EAGAIN 11
#define ENOMEM 12
#define EBUSY 16
#define EINVAL 22
#define ERANGE 34
#define EOVERFLOW 75

int *__errno_location(void);
#define errno (*__errno_location())

#endif
