/* Тесты разбора пакета DHT11 (запуск на ПК: make test) */
#include <stdio.h>
#include <stdint.h>
#include "dht11_decode.h"

static int fails = 0, total = 0;
#define CHECK(cond) do { total++; if (!(cond)) { fails++; \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

int main(void)
{
    int16_t t = 0; uint8_t h = 0;

    /* корректный пакет: RH 45 %, T 25 °C, сумма 45+0+25+0 = 70 */
    const uint8_t good[5] = { 45, 0, 25, 0, 70 };
    CHECK(dht11_decode(good, &t, &h) && t == 250 && h == 45);

    /* неверная контрольная сумма */
    const uint8_t bad_sum[5] = { 45, 0, 25, 0, 71 };
    CHECK(!dht11_decode(bad_sum, &t, &h));

    /* температура вне диапазона DHT11 (51 °C), сумма верная */
    const uint8_t hot[5] = { 45, 0, 51, 0, 96 };
    CHECK(!dht11_decode(hot, &t, &h));

    /* влажность больше 100 %, сумма верная */
    const uint8_t wet[5] = { 101, 0, 20, 0, 121 };
    CHECK(!dht11_decode(wet, &t, &h));

    /* сумма 200+100+30+0 = 330 -> 8 бит = 0x4A (74); пакет корректен */
    const uint8_t wrap[5] = { 200, 100, 30, 0, 74 };
    CHECK(!dht11_decode(wrap, &t, &h));          /* RH 200 > 100: отбрасывается по диапазону */

    printf("%d/%d checks passed (dht11)\n", total - fails, total);
    return fails ? 1 : 0;
}
