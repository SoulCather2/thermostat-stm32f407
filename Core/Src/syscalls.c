/**
 * @file    syscalls.c
 * @brief   Заглушки системных вызовов newlib. printf в проекте не используется,
 *          заглушки нужны только чтобы компоновщик не выдавал предупреждений.
 */
#include <errno.h>

int _close(int fd)                         { (void)fd; errno = EBADF; return -1; }
int _lseek(int fd, int ptr, int dir)       { (void)fd; (void)ptr; (void)dir; return 0; }
int _read(int fd, char *p, int len)        { (void)fd; (void)p; (void)len; return 0; }
int _write(int fd, const char *p, int len) { (void)fd; (void)p; return len; }
