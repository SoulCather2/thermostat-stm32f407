/**
 * @file    dht11_decode.h
 * @brief   Разбор 5 байт ответа DHT11. Без зависимости от железа — тестируется на ПК.
 */
#ifndef DHT11_DECODE_H
#define DHT11_DECODE_H

#include <stdint.h>
#include <stdbool.h>

/**
 * Разбор пакета DHT11: байты RH_int, RH_dec, T_int, T_dec, checksum.
 * Контрольная сумма — младшие 8 бит суммы первых четырёх байтов.
 * DHT11 даёт целые градусы и проценты, поэтому *_dec игнорируется.
 * @param temp_dC  результат в десятых долях градуса (23 °C -> 230)
 * @param hum_pct  влажность в процентах
 * @return true — контрольная сумма верна и значения в диапазоне датчика
 */
bool dht11_decode(const uint8_t d[5], int16_t *temp_dC, uint8_t *hum_pct);

#endif /* DHT11_DECODE_H */
