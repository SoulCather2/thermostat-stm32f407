/**
 * @file    board.c
 * @brief   Инициализация GPIO, светодиоды, кнопки: короткое и длинное нажатие.
 */
#include "board.h"  /* Подключает объявления из board.h */

/* Перевод вывода в режим «выход push-pull» */
static void gpio_output(GPIO_TypeDef *port, uint32_t pin)  /* Настраивает выбранный вывод как цифровой выход */
{  /* Открывает тело блока */
    MODIFY_REG(port->MODER, 3U << (pin * 2U), 1U << (pin * 2U));   /* 01: output */
    CLEAR_BIT(port->OTYPER, 1U << pin);                            /* push-pull  */
    CLEAR_BIT(port->PUPDR, 3U << (pin * 2U));  /* Сбрасывает указанные биты в port->PUPDR */
    port->BSRR = 1U << (pin + 16U);                                /* лог. 0     */
}  /* Закрывает функции gpio_output */

/* Перевод вывода в режим «вход» с подтяжкой (0 — нет, 1 — вверх, 2 — вниз) */
static void gpio_input(GPIO_TypeDef *port, uint32_t pin, uint32_t pull)  /* Настраивает выбранный вывод как цифровой вход с заданной подтяжкой */
{  /* Открывает тело блока */
    CLEAR_BIT(port->MODER, 3U << (pin * 2U));                      /* 00: input */
    MODIFY_REG(port->PUPDR, 3U << (pin * 2U), pull << (pin * 2U));  /* Обновляет выбранное битовое поле в port->PUPDR */
}  /* Закрывает функции gpio_input */

static const uint8_t s_mode_led[] = { 12U, 13U, 14U, 15U };  /* Инициализирует s_mode_led[] указанным значением */
#define MODE_LED_COUNT (sizeof(s_mode_led) / sizeof(s_mode_led[0]))  /* Задаёт MODE_LED_COUNT для конфигурации модуля */
#define EXT_HEAT_LED_PIN  7U  /* PB7, P2-24, внешний HL1 */

void board_init(void)  /* Включает тактирование GPIO и настраивает выводы стенда */
{  /* Открывает тело блока */
    /* Отладка во сне: без этого после WFI отладчик теряет ядро («Examination failed») */
    SET_BIT(DBGMCU->CR, DBGMCU_CR_DBG_SLEEP | DBGMCU_CR_DBG_STOP | DBGMCU_CR_DBG_STANDBY);  /* Устанавливает указанные биты в DBGMCU->CR */

    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN |  /* Устанавливает указанные биты в RCC->AHB1ENR */
                          RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOEEN);  /* Объявляет RCC_AHB1ENR_GPIOEEN) для использования в этом модуле */
    (void)RCC->AHB1ENR;                                            /* задержка после включения тактирования */

    gpio_output(GPIOB, EXT_HEAT_LED_PIN);  /* Настраивает выбранный вывод как цифровой выход */
    gpio_output(STROBE_PORT, STROBE_PIN);  /* Настраивает выбранный вывод как цифровой выход */

    for (uint32_t i = 0; i < MODE_LED_COUNT; i++) {  /* Повторяет блок с заданным счётчиком и условием: (uint32_t i = 0; i < MODE_LED_COUNT; i++) */
        gpio_output(GPIOD, s_mode_led[i]);  /* Настраивает выбранный вывод как цифровой выход */
    }  /* Закрывает блок */

    gpio_input(BTN1_PORT, BTN1_PIN, 0U);  /* B1: подтяжка вниз на плате */
    gpio_input(BTN2_PORT, BTN2_PIN, 1U);  /* внешняя кнопка замыкает на GND */
}  /* Закрывает функции board_init */

/* ------------------------------------------------------------------ */
/*        Кнопки: антидребезг и распознавание короткого/длинного        */
/* ------------------------------------------------------------------ */
typedef struct {  /* Объявляет структуру связанных данных */
    uint8_t  pressed;       /* устойчивое состояние: 1 — нажата             */
    uint8_t  dbc;           /* счётчик дребезга: мс подряд сырое != pressed  */
    uint16_t hold_ms;       /* сколько мс кнопка удерживается                */
    uint8_t  long_fired;    /* длинное нажатие уже выдано                    */
} btn_state_t;  /* Объявляет btn_state_t для использования в этом модуле */

static btn_state_t       s_btn[BTN_COUNT];  /* Объявляет s_btn[BTN_COUNT] для использования в этом модуле */
static volatile button_evt_t s_evt[BTN_COUNT];  /* Объявляет s_evt[BTN_COUNT] для использования в этом модуле */

static uint8_t button_raw(button_t b)  /* Читает физический уровень кнопки и учитывает её полярность */
{  /* Открывает тело блока */
    switch (b) {  /* Выбирает ветку по значению выражения: (b) */
    case BTN_1: return (BTN1_PORT->IDR & (1U << BTN1_PIN)) ? 1U : 0U;    /* активная 1 */
    case BTN_2: return (BTN2_PORT->IDR & (1U << BTN2_PIN))  ? 0U : 1U;    /* активный 0 */
    default:    return 0U;  /* Обрабатывает значение, для которого нет отдельной ветки */
    }  /* Закрывает блок */
}  /* Закрывает функции button_raw */

void buttons_tick_1ms(void)  /* Обрабатывает дребезг и длительность нажатия кнопок */
{  /* Открывает тело блока */
    for (uint32_t i = 0; i < BTN_COUNT; i++) {  /* Повторяет блок с заданным счётчиком и условием: (uint32_t i = 0; i < BTN_COUNT; i++) */
        btn_state_t *st = &s_btn[i];  /* Инициализирует st указанным значением */
        uint8_t raw = button_raw((button_t)i);  /* Инициализирует raw указанным значением */

        if (raw != st->pressed) {  /* Выполняет блок, если истинно условие: (raw != st->pressed) */
            /* состояние меняется — ждём, пока оно устоится BTN_DEBOUNCE_MS */
            if (++st->dbc >= BTN_DEBOUNCE_MS) {  /* Выполняет блок, если истинно условие: (++st->dbc >= BTN_DEBOUNCE_MS) */
                st->dbc     = 0;  /* Обновляет регистр st->dbc указанным значением или маской */
                st->pressed = raw;  /* Обновляет регистр st->pressed указанным значением или маской */
                if (raw) {  /* Выполняет блок, если истинно условие: (raw) */
                    st->hold_ms   = 0;  /* Обновляет регистр st->hold_ms указанным значением или маской */
                    st->long_fired = 0;  /* Обновляет регистр st->long_fired указанным значением или маской */
                } else if (!st->long_fired) {  /* При ложности предыдущей ветки проверяет (!st->long_fired) */
                    s_evt[i] = BTN_EVT_SHORT;          /* отпустили до таймаута */
                }  /* Закрывает блок */
            }  /* Закрывает ветку if */
        } else {  /* Выполняется при ложности предыдущего условия */
            st->dbc = 0;  /* Обновляет регистр st->dbc указанным значением или маской */
            if (st->pressed) {  /* Выполняет блок, если истинно условие: (st->pressed) */
                if (st->hold_ms < 0xFFFFU) {  /* Выполняет блок, если истинно условие: (st->hold_ms < 0xFFFFU) */
                    st->hold_ms++;  /* Объявляет st->hold_ms++ для использования в этом модуле */
                }  /* Закрывает ветку if */
                if (!st->long_fired && st->hold_ms >= BTN_LONG_MS) {  /* Выполняет блок, если истинно условие: (!st->long_fired && st->hold_ms >= BTN_LONG_MS) */
                    st->long_fired = 1U;  /* Обновляет регистр st->long_fired указанным значением или маской */
                    s_evt[i] = BTN_EVT_LONG;           /* выдаём сразу, не дожидаясь отпускания */
                }  /* Закрывает ветку if */
            }  /* Закрывает ветку if */
        }  /* Закрывает блок */
    }  /* Закрывает блок */
}  /* Закрывает функции buttons_tick_1ms */

button_evt_t button_get(button_t b)  /* Возвращает и сбрасывает накопленное событие кнопки */
{  /* Открывает тело блока */
    button_evt_t e;  /* Объявляет e для использования в этом модуле */
    __disable_irq();  /* Временно запрещает маскируемые прерывания */
    e = s_evt[b];  /* Вычисляет e по выражению справа */
    s_evt[b] = BTN_EVT_NONE;  /* Вычисляет s_evt[b] по выражению справа */
    __enable_irq();  /* Разрешает маскируемые прерывания */
    return e;  /* Возвращает результат выражения e */
}  /* Закрывает функции button_get */

/* ------------------------------------------------------------------ */
/*                               Выходы                                */
/* ------------------------------------------------------------------ */
void heat_led_set(bool on)  /* Устанавливает состояние внешнего светодиода нагрева на PB7 */
{  /* Открывает тело блока */
    GPIOB->BSRR = on ? (1U << EXT_HEAT_LED_PIN) : (1U << (EXT_HEAT_LED_PIN + 16U));  /* Обновляет регистр GPIOB->BSRR указанным значением или маской */
}  /* Закрывает функции heat_led_set */

void strobe_toggle(void)  /* Меняет уровень диагностического выхода PE10 */
{  /* Открывает тело блока */
    STROBE_PORT->ODR ^= 1U << STROBE_PIN;  /* Обновляет регистр STROBE_PORT->ODR указанным значением или маской */
}  /* Закрывает функции strobe_toggle */

void mode_leds_set(uint8_t mask)  /* Управляет встроенными светодиодами по битовой маске */
{  /* Открывает тело блока */
    for (uint32_t i = 0; i < MODE_LED_COUNT; i++) {  /* Повторяет блок с заданным счётчиком и условием: (uint32_t i = 0; i < MODE_LED_COUNT; i++) */
        uint32_t pin = s_mode_led[i];  /* Инициализирует pin указанным значением */
        GPIOD->BSRR = (mask & (1U << i)) ? (1U << pin) : (1U << (pin + 16U));  /* Обновляет регистр GPIOD->BSRR указанным значением или маской */
    }  /* Закрывает блок */
}  /* Закрывает функции mode_leds_set */
