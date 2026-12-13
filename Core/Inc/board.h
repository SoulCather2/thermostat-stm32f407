/** @file board.h
 *  @brief Подключения STM32F407G-DISC1 и управление GPIO.
 */
#ifndef BOARD_H
#define BOARD_H

#include "stm32f4xx.h"
#include <stdbool.h>

/* Строб АЦП */
#define STROBE_PORT     GPIOE
#define STROBE_PIN      10U

/* Биты маски встроенных светодиодов режима */
#define MODE_LED_GREEN   (1U << 0)  /* LD4, PD12 */
#define MODE_LED_ORANGE  (1U << 1)  /* LD3, PD13 */
#define MODE_LED_RED     (1U << 2)  /* LD5, PD14 */
#define MODE_LED_BLUE    (1U << 3)  /* LD6, PD15 */

#define BTN1_PORT       GPIOA
#define BTN1_PIN        0U
#define BTN2_PORT       GPIOE
#define BTN2_PIN        7U

typedef enum {
    BTN_1 = 0,      /* PA0, B1 на плате */
    BTN_2,          /* PE7, внешняя      */
    BTN_COUNT
} button_t;

typedef enum {
    BTN_EVT_NONE = 0,
    BTN_EVT_SHORT,  /* короткое нажатие (отпустили до BTN_LONG_MS) */
    BTN_EVT_LONG    /* удержание BTN_LONG_MS, выдаётся сразу по истечении */
} button_evt_t;

#define BTN_DEBOUNCE_MS  20U
#define BTN_LONG_MS      2000U

void board_init(void);

/** Вызывается из прерывания TIM6 каждую 1 мс: антидребезг и измерение удержания */
void buttons_tick_1ms(void);
/** Возвращает событие кнопки и сбрасывает его (BTN_EVT_NONE, если событий нет) */
button_evt_t button_get(button_t b);

void heat_led_set(bool on);
void strobe_toggle(void);

/** Комбинация MODE_LED_GREEN, MODE_LED_ORANGE, MODE_LED_RED и MODE_LED_BLUE. */
void mode_leds_set(uint8_t mask);

#endif /* BOARD_H */
