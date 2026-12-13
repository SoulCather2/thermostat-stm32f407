/**
 * @file    dht11.h
 * @brief   Драйвер DHT11 на одном проводе, без HAL.
 *
 *  DATA -> PE8 (P1-26, FT), VCC -> 5V, GND -> GND.
 *  Подтяжка DATA к 5V: 4.7 кОм, если её нет на модуле.
 *
 *  Тайминги берутся из счётчика DWT->CYCCNT (SYSCLK = 16 МГц, 16 тактов = 1 мкс).
 *  Во время приёма 40 бит прерывания запрещены на ~5 мс: иначе битовые окна
 *  (26…70 мкс) могут сорваться.
 */
#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>
#include <stdbool.h>

#define DHT11_PORT      GPIOE
#define DHT11_PIN       8U          /* PE8, P1-26 */

/** Включить DWT и настроить линию. Вызывать после board_init(). */
void dht11_init(void);

/**
 * Одно измерение. Занимает около 25 мс.
 * @return true — пакет принят и проверен, значения записаны
 */
bool dht11_read(int16_t *temp_dC, uint8_t *hum_pct);

#endif /* DHT11_H */
