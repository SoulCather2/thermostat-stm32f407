/**
 * @file    uart.h
 * @brief   USART3 (PD8 -> виртуальный COM-порт ST-LINK), только передача.
 */
#ifndef UART_H
#define UART_H

#include <stdint.h>

void uart_init(void);
void uart_puts(const char *s);
void uart_put_int(int32_t v);
/** Печать значения в десятых долях: 234 -> "23.4", -5 -> "-0.5" */
void uart_put_dC(int32_t v);

#endif /* UART_H */
