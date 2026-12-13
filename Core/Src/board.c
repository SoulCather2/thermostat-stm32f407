/**
 * @file    board.c
 * @brief   Инициализация GPIO, светодиоды, кнопки: короткое и длинное нажатие.
 */
#include "board.h"

/* Перевод вывода в режим «выход push-pull» */
static void gpio_output(GPIO_TypeDef *port, uint32_t pin)
{
    MODIFY_REG(port->MODER, 3U << (pin * 2U), 1U << (pin * 2U));   /* 01: output */
    CLEAR_BIT(port->OTYPER, 1U << pin);                            /* push-pull  */
    CLEAR_BIT(port->PUPDR, 3U << (pin * 2U));
    port->BSRR = 1U << (pin + 16U);                                /* лог. 0     */
}

/* Перевод вывода в режим «вход» с подтяжкой (0 — нет, 1 — вверх, 2 — вниз) */
static void gpio_input(GPIO_TypeDef *port, uint32_t pin, uint32_t pull)
{
    CLEAR_BIT(port->MODER, 3U << (pin * 2U));                      /* 00: input */
    MODIFY_REG(port->PUPDR, 3U << (pin * 2U), pull << (pin * 2U));
}

static const uint8_t s_mode_led[] = { 12U, 13U, 14U, 15U };
#define MODE_LED_COUNT (sizeof(s_mode_led) / sizeof(s_mode_led[0]))
#define EXT_HEAT_LED_PIN  7U  /* PB7, P2-24, внешний HL1 */

void board_init(void)
{
    /* Отладка во сне: без этого после WFI отладчик теряет ядро («Examination failed») */
    SET_BIT(DBGMCU->CR, DBGMCU_CR_DBG_SLEEP | DBGMCU_CR_DBG_STOP | DBGMCU_CR_DBG_STANDBY);

    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN |
                          RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOEEN);
    (void)RCC->AHB1ENR;                                            /* задержка после включения тактирования */

    gpio_output(GPIOB, EXT_HEAT_LED_PIN);
    gpio_output(STROBE_PORT, STROBE_PIN);

    for (uint32_t i = 0; i < MODE_LED_COUNT; i++) {
        gpio_output(GPIOD, s_mode_led[i]);
    }

    gpio_input(BTN1_PORT, BTN1_PIN, 0U);  /* B1: подтяжка вниз на плате */
    gpio_input(BTN2_PORT, BTN2_PIN, 1U);  /* внешняя кнопка замыкает на GND */
}

/* ------------------------------------------------------------------ */
/*        Кнопки: антидребезг и распознавание короткого/длинного        */
/* ------------------------------------------------------------------ */
typedef struct {
    uint8_t  pressed;       /* устойчивое состояние: 1 — нажата             */
    uint8_t  dbc;           /* счётчик дребезга: мс подряд сырое != pressed  */
    uint16_t hold_ms;       /* сколько мс кнопка удерживается                */
    uint8_t  long_fired;    /* длинное нажатие уже выдано                    */
} btn_state_t;

static btn_state_t       s_btn[BTN_COUNT];
static volatile button_evt_t s_evt[BTN_COUNT];

static uint8_t button_raw(button_t b)
{
    switch (b) {
    case BTN_1: return (BTN1_PORT->IDR & (1U << BTN1_PIN)) ? 1U : 0U;    /* активная 1 */
    case BTN_2: return (BTN2_PORT->IDR & (1U << BTN2_PIN))  ? 0U : 1U;    /* активный 0 */
    default:    return 0U;
    }
}

void buttons_tick_1ms(void)
{
    for (uint32_t i = 0; i < BTN_COUNT; i++) {
        btn_state_t *st = &s_btn[i];
        uint8_t raw = button_raw((button_t)i);

        if (raw != st->pressed) {
            /* состояние меняется — ждём, пока оно устоится BTN_DEBOUNCE_MS */
            if (++st->dbc >= BTN_DEBOUNCE_MS) {
                st->dbc     = 0;
                st->pressed = raw;
                if (raw) {
                    st->hold_ms   = 0;
                    st->long_fired = 0;
                } else if (!st->long_fired) {
                    s_evt[i] = BTN_EVT_SHORT;          /* отпустили до таймаута */
                }
            }
        } else {
            st->dbc = 0;
            if (st->pressed) {
                if (st->hold_ms < 0xFFFFU) {
                    st->hold_ms++;
                }
                if (!st->long_fired && st->hold_ms >= BTN_LONG_MS) {
                    st->long_fired = 1U;
                    s_evt[i] = BTN_EVT_LONG;           /* выдаём сразу, не дожидаясь отпускания */
                }
            }
        }
    }
}

button_evt_t button_get(button_t b)
{
    button_evt_t e;
    __disable_irq();
    e = s_evt[b];
    s_evt[b] = BTN_EVT_NONE;
    __enable_irq();
    return e;
}

/* ------------------------------------------------------------------ */
/*                               Выходы                                */
/* ------------------------------------------------------------------ */
void heat_led_set(bool on)
{
    GPIOB->BSRR = on ? (1U << EXT_HEAT_LED_PIN) : (1U << (EXT_HEAT_LED_PIN + 16U));
}

void strobe_toggle(void)
{
    STROBE_PORT->ODR ^= 1U << STROBE_PIN;
}

void mode_leds_set(uint8_t mask)
{
    for (uint32_t i = 0; i < MODE_LED_COUNT; i++) {
        uint32_t pin = s_mode_led[i];
        GPIOD->BSRR = (mask & (1U << i)) ? (1U << pin) : (1U << (pin + 16U));
    }
}
