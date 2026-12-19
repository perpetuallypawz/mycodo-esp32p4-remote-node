#pragma once

/* Keep the worker's POSIX calls out of the Windows runtime. */
#define O_WRONLY 1
#define O_CREAT  2
#define O_EXCL   4
#define open sd_test_open
int sd_test_open(const char *path, int flags, int mode);
