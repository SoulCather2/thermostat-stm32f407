/** @file board.h
 *  @brief Подключения STM32F407G-DISC1 и управление GPIO.
 */
#ifndef BOARD_H  /* Проверяет, что макрос BOARD_H ещё не определён */
#define BOARD_H  /* Отмечает, что заголовок уже подключён */

#include "stm32f4xx.h"  /* Подключает определения регистров STM32 и функции CMSIS */
#include <stdbool.h>  /* Подключает тип bool и значения true и false */

/* Строб АЦП */
#define STROBE_PORT     GPIOE  /* Задаёт STROBE_PORT для конфигурации модуля */
#define STROBE_PIN      10U  /* Задаёт STROBE_PIN для конфигурации модуля */

/* Биты маски встроенных светодиодов режима */
#define MODE_LED_GREEN   (1U << 0)  /* LD4, PD12 */
#define MODE_LED_ORANGE  (1U << 1)  /* LD3, PD13 */
#define MODE_LED_RED     (1U << 2)  /* LD5, PD14 */
#define MODE_LED_BLUE    (1U << 3)  /* LD6, PD15 */

#define BTN1_PORT       GPIOA  /* Задаёт BTN1_PORT для конфигурации модуля */
#define BTN1_PIN        0U  /* Задаёт BTN1_PIN для конфигурации модуля */
#define BTN2_PORT       GPIOE  /* Задаёт BTN2_PORT для конфигурации модуля */
#define BTN2_PIN        7U  /* Задаёт BTN2_PIN для конфигурации модуля */

typedef enum {  /* Объявляет перечисление допустимых значений */
    BTN_1 = 0,      /* PA0, B1 на плате */
    BTN_2,          /* PE7, внешняя      */
    BTN_COUNT  /* Задаёт значение перечисления BTN_COUNT */
} button_t;  /* Объявляет button_t для использования в этом модуле */

typedef enum {  /* Объявляет перечисление допустимых значений */
    BTN_EVT_NONE = 0,  /* Вычисляет BTN_EVT_NONE по выражению справа */
    BTN_EVT_SHORT,  /* короткое нажатие (отпустили до BTN_LONG_MS) */
    BTN_EVT_LONG    /* удержание BTN_LONG_MS, выдаётся сразу по истечении */
} button_evt_t;  /* Объявляет button_evt_t для использования в этом модуле */

#define BTN_DEBOUNCE_MS  20U  /* Задаёт время подавления дребезга */
#define BTN_LONG_MS      2000U  /* Задаёт порог долгого нажатия */

void board_init(void);  /* Объявляет функцию — Включает тактирование GPIO и настраивает выводы стенда */

/** Вызывается из прерывания TIM6 каждую 1 мс: антидребезг и измерение удержания */
void buttons_tick_1ms(void);  /* Объявляет функцию — Обрабатывает дребезг и длительность нажатия кнопок */
/** Возвращает событие кнопки и сбрасывает его (BTN_EVT_NONE, если событий нет) */
button_evt_t button_get(button_t b);  /* Объявляет функцию — Возвращает и сбрасывает накопленное событие кнопки */

void heat_led_set(bool on);  /* Объявляет функцию — Устанавливает состояние внешнего светодиода нагрева на PB7 */
void strobe_toggle(void);  /* Объявляет функцию — Меняет уровень диагностического выхода PE10 */

/** Комбинация MODE_LED_GREEN, MODE_LED_ORANGE, MODE_LED_RED и MODE_LED_BLUE. */
void mode_leds_set(uint8_t mask);  /* Объявляет функцию — Управляет встроенными светодиодами по битовой маске */

#endif /* BOARD_H */
