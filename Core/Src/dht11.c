/**
 * @file    dht11.c
 * @brief   Протокол DHT11 на одном проводе.
 *
 *  Последовательность (datasheet DHT11):
 *   1. МК тянет линию в 0 на ≥18 мс (здесь 20 мс), затем отпускает (вход с подтяжкой).
 *   2. Датчик отвечает: 0 на 80 мкс, 1 на 80 мкс.
 *   3. 40 бит, каждый начинается с 0 на 50 мкс, затем 1:
 *        Высокий уровень 26…28 мкс — ноль, около 70 мкс — единица.  Порог: 40 мкс.
 *   4. 40 бит = 5 байт: RH_int, RH_dec, T_int, T_dec, checksum.
 */
#include "dht11.h"
#include "dht11_decode.h"
#include "stm32f4xx.h"

#define CYC_PER_US      16U                 /* SYSCLK 16 МГц */
#define BIT_THRESH_CYC  (40U * CYC_PER_US)  /* высокий уровень дольше 40 мкс = единица */

static void delay_us(uint32_t us)
{
    uint32_t t0 = DWT->CYCCNT;
    uint32_t n  = us * CYC_PER_US;
    while ((DWT->CYCCNT - t0) < n) { }
}

/* Линия как выход с низким уровнем */
static void line_drive_low(void)
{
    DHT11_PORT->BSRR = 1U << (DHT11_PIN + 16U);
    MODIFY_REG(DHT11_PORT->MODER, 3U << (DHT11_PIN * 2U), 1U << (DHT11_PIN * 2U));
}

/* Линия как вход: уровень задаёт датчик или подтяжка */
static void line_release(void)
{
    MODIFY_REG(DHT11_PORT->MODER, 3U << (DHT11_PIN * 2U), 0U);
}

static uint8_t line_level(void)
{
    return (uint8_t)((DHT11_PORT->IDR >> DHT11_PIN) & 1U);
}

/**
 * Ждёт уровня `level` не дольше timeout_us.
 * @return длительность ожидания в тактах, либо UINT32_MAX при таймауте
 */
static uint32_t wait_level(uint8_t level, uint32_t timeout_us)
{
    uint32_t t0  = DWT->CYCCNT;
    uint32_t lim = timeout_us * CYC_PER_US;

    while (line_level() != level) {
        if ((DWT->CYCCNT - t0) > lim) {
            return UINT32_MAX;
        }
    }
    return DWT->CYCCNT - t0;
}

void dht11_init(void)
{
    SET_BIT(CoreDebug->DEMCR, CoreDebug_DEMCR_TRCENA_Msk);   /* включить блок DWT */
    DWT->CYCCNT = 0;
    SET_BIT(DWT->CTRL, DWT_CTRL_CYCCNTENA_Msk);              /* запустить счётчик тактов */

    /* PE8 допускает 5 В при выключенных внутренних подтяжках.
     * МК только тянет линию вниз. Высокий уровень задаёт внешняя подтяжка. */
    CLEAR_BIT(DHT11_PORT->PUPDR, 3U << (DHT11_PIN * 2U));
    SET_BIT(DHT11_PORT->OTYPER, 1U << DHT11_PIN);
    line_release();
}

bool dht11_read(int16_t *temp_dC, uint8_t *hum_pct)
{
    uint8_t d[5] = { 0, 0, 0, 0, 0 };
    bool    ok   = true;

    /* Старт: 20 мс низкого уровня, прерывания пока разрешены */
    line_drive_low();
    delay_us(20000U);
    line_release();

    /* Битовый приём — прерывания запрещены, иначе окна сорвутся */
    __disable_irq();

    if (wait_level(0, 60U)  == UINT32_MAX ||   /* датчик начал ответ        */
        wait_level(1, 100U) == UINT32_MAX ||   /* 80 мкс низкого уровня     */
        wait_level(0, 100U) == UINT32_MAX) {   /* 80 мкс высокого уровня    */
        ok = false;
    }

    for (uint32_t i = 0; ok && (i < 40U); i++) {
        if (wait_level(1, 100U) == UINT32_MAX) {    /* конец стартовых 50 мкс 0 */
            ok = false;
            break;
        }
        uint32_t hi = wait_level(0, 100U);          /* длительность единицы/нуля */
        if (hi == UINT32_MAX) {
            ok = false;
            break;
        }
        d[i >> 3] = (uint8_t)((d[i >> 3] << 1) | ((hi > BIT_THRESH_CYC) ? 1U : 0U));
    }

    __enable_irq();

    return ok && dht11_decode(d, temp_dC, hum_pct);
}
