/**
 * @file    dht11_decode.c
 * @brief   Проверка контрольной суммы и перевод значений DHT11.
 */
#include "dht11_decode.h"

/* Диапазоны из datasheet DHT11: T 0…50 °C, RH 20…90 %.
 * Верхняя граница влажности взята 100 % с запасом, чтобы не отбрасывать крайние значения. */
#define DHT11_T_MAX_C   50U
#define DHT11_RH_MAX    100U

bool dht11_decode(const uint8_t d[5], int16_t *temp_dC, uint8_t *hum_pct)
{
    uint8_t sum = (uint8_t)(d[0] + d[1] + d[2] + d[3]);

    if (sum != d[4]) {
        return false;                       /* битый пакет */
    }
    if (d[2] > DHT11_T_MAX_C || d[0] > DHT11_RH_MAX) {
        return false;                       /* вне диапазона датчика */
    }

    *hum_pct  = d[0];
    *temp_dC  = (int16_t)(d[2] * 10U);
    return true;
}
