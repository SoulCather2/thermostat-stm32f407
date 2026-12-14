/**
 * @file    syscalls.c
 * @brief   Заглушки системных вызовов newlib. printf в проекте не используется,
 *          заглушки нужны только чтобы компоновщик не выдавал предупреждений.
 */
#include <errno.h>  /* Подключает объявления из errno.h */

int _close(int fd)                         { (void)fd; errno = EBADF; return -1; }  /* Определяет функцию _close */
int _lseek(int fd, int ptr, int dir)       { (void)fd; (void)ptr; (void)dir; return 0; }  /* Определяет функцию _lseek */
int _read(int fd, char *p, int len)        { (void)fd; (void)p; (void)len; return 0; }  /* Определяет функцию _read */
int _write(int fd, const char *p, int len) { (void)fd; (void)p; return len; }  /* Определяет функцию _write */
