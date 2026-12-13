/**
 * @file    uart.c
 * @brief   USART2: 115200 8N1, PA2 (AF7). Блокирующая передача без printf,
 *          чтобы не тянуть в прошивку стандартную библиотеку форматирования.
 */
#include "uart.h"
#include "stm32f4xx.h"

#define PCLK1_HZ   16000000UL
#define BAUD       115200UL

void uart_init(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_USART2EN);

    /* PA2 -> AF7 (USART2_TX) */
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODER2, GPIO_MODER_MODER2_1);
    MODIFY_REG(GPIOA->AFR[0], GPIO_AFRL_AFSEL2, 7U << GPIO_AFRL_AFSEL2_Pos);

    USART2->BRR = (PCLK1_HZ + BAUD / 2U) / BAUD;     /* 139 -> 115108 бод, ошибка 0.08 % */
    USART2->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void uart_putc(char c)
{
    while (!(USART2->SR & USART_SR_TXE)) { }
    USART2->DR = (uint8_t)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

void uart_put_int(int32_t v)
{
    char buf[12];
    int  i = 0;
    uint32_t u;

    if (v < 0) {
        uart_putc('-');
        u = (uint32_t)(-v);
    } else {
        u = (uint32_t)v;
    }
    do {
        buf[i++] = (char)('0' + u % 10U);
        u /= 10U;
    } while (u);
    while (i) {
        uart_putc(buf[--i]);
    }
}

void uart_put_dC(int32_t v)
{
    if (v < 0) {
        uart_putc('-');
        v = -v;
    }
    uart_put_int(v / 10);
    uart_putc('.');
    uart_putc((char)('0' + v % 10));
}
