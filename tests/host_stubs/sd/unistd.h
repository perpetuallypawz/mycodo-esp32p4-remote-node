#pragma once
#include <stddef.h>

typedef ptrdiff_t ssize_t;
#define write sd_test_write
#define fsync sd_test_fsync
#define close sd_test_close
ssize_t sd_test_write(int fd, const void *data, size_t length);
int sd_test_fsync(int fd);
int sd_test_close(int fd);
