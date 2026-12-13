/**
 * @file    main.c
 * @brief   Вариант 8. Система поддержания температуры (термостат).
 *          STM32F407G-DISC1, CMSIS, прямой доступ к регистрам.
 *
 *  Измерения:
 *    TIM2 (период, раз в period_ms) --TRGO--> ADC1 (потенциометр) --JEOC IRQ--> флаг
 *    Температура и влажность поступают от DHT11 на PE8.
 *  TIM6 даёт базу 1 мс для кнопок и мигания LED.
 *
 *  Кнопка 1 (PA0 / B1):
 *    короткое  — следующий режим: AUTO -> CONT -> ECO -> AUTO (не в SETUP и OFF)
 *    длинное 2 с — ВКЛ/ВЫКЛ (OFF). Повторное длинное возвращает прежний режим.
 *  Кнопка 2 (PE7):
 *    короткое  — вне SETUP: следующий режим; в SETUP: следующий параметр
 *                (уставка -> гистерезис -> период -> уставка ...)
 *    длинное 2 с — вне SETUP: вход в SETUP; в SETUP: сохранить и выйти в AUTO
 */
#include "board.h"
#include "timers.h"
#include "adc.h"
#include "uart.h"
#include "thermostat.h"
#include "dht11.h"

#define SETUP_PERIOD_MS     100U    /* в SETUP опрашиваем потенциометр чаще */
#define POT_TAKEOVER_LSB    80U     /* «захват» потенциометра: ~2 % хода     */
#define TELEMETRY_PERIOD_MS 100U   /* 10 строк UART в секунду */
#define DHT_POLL_MS         2100U   /* интервал больше 2 с, включая паузу после питания */

typedef enum { PARAM_TARGET = 0, PARAM_HYST, PARAM_PERIOD, PARAM_COUNT } param_t;

/* ---------------- Состояние системы ---------------- */
static th_mode_t   s_mode      = TH_MODE_AUTO;
static th_mode_t   s_mode_prev = TH_MODE_AUTO;        /* куда вернуться после OFF */
static th_params_t s_params    = TH_DEFAULT_PARAMS;   /* рабочие параметры        */
static th_params_t s_edit;                             /* редактируемая копия      */
static param_t     s_param     = PARAM_TARGET;
static bool        s_heat_request = false;
static uint32_t    s_last_sensor_poll;
static bool        s_sensor_checked;
static bool        s_sensor_ok;
static int16_t     s_temp_dC;
static uint8_t     s_hum_pct;

/* Телеметрия для MCUViewer: именованные переменные в ОЗУ для чтения по SWD. */
volatile float    plot_temp_C;
volatile float    plot_target_C;
volatile float    plot_heat_on_C;
volatile float    plot_heat_off_C;
volatile uint32_t plot_heat;
volatile uint32_t plot_sensor_ok;

/* «Мягкий захват» потенциометра: параметр не прыгает при входе в SETUP
 * и при смене параметра, пока ручку не сдвинули примерно на 2 % хода */
static uint16_t    s_pot_ref;
static bool        s_pot_locked = true;
static uint16_t    s_pot_last;

/* ------------------------------------------------------------------ */
static const th_params_t *active_params(void)
{
    return (s_mode == TH_MODE_SETUP) ? &s_edit : &s_params;
}

static void update_heat_request(void)
{
    const th_params_t *p = active_params();
    s_heat_request = s_sensor_ok && th_update(s_mode, p, s_temp_dC, s_heat_request);
    heat_led_set(s_heat_request);

    plot_temp_C = (float)s_temp_dC / 10.0f;
    plot_target_C = (float)p->target_dC / 10.0f;
    plot_heat_on_C = (float)th_on_threshold(s_mode, p) / 10.0f;
    plot_heat_off_C = (float)th_off_threshold(s_mode, p) / 10.0f;
    plot_heat = s_heat_request;
    plot_sensor_ok = s_sensor_ok;
}

static void poll_sensor(void)
{
    uint32_t now = g_ms;
    if ((uint32_t)(now - s_last_sensor_poll) < DHT_POLL_MS) {
        return;
    }

    s_last_sensor_poll = now;
    s_sensor_ok = dht11_read(&s_temp_dC, &s_hum_pct) && !th_sensor_fault(s_temp_dC);
    s_sensor_checked = true;
    update_heat_request();
}

static void pot_lock(void)
{
    s_pot_ref    = s_pot_last;
    s_pot_locked = true;
}

static void enter_mode(th_mode_t m)
{
    if (s_mode == TH_MODE_SETUP && m != TH_MODE_SETUP) {
        s_params = s_edit;                       /* сохранить настройки */
    }
    if (m == TH_MODE_SETUP) {
        s_edit  = s_params;
        s_param = PARAM_TARGET;
        pot_lock();
        tim2_set_period(SETUP_PERIOD_MS);
    } else {
        tim2_set_period(s_params.period_ms);
    }
    s_mode = m;
    update_heat_request();  /* Реакция на смену режима без ожидания отсчёта АЦП. */
}

/* Следующий режим при коротком нажатии кнопки 1 или 2 вне SETUP */
static th_mode_t next_cycle_mode(th_mode_t m)
{
    return (m == TH_MODE_AUTO) ? TH_MODE_CONT :
           (m == TH_MODE_CONT) ? TH_MODE_ECO  : TH_MODE_AUTO;
}

static bool is_cycle_mode(th_mode_t m)
{
    return (m == TH_MODE_AUTO) || (m == TH_MODE_CONT) || (m == TH_MODE_ECO);
}

/* ------------------------------------------------------------------ */
static void handle_buttons(void)
{
    button_evt_t e1 = button_get(BTN_1);
    button_evt_t e2 = button_get(BTN_2);

    /* Кнопка 1 */
    if (e1 == BTN_EVT_LONG) {                              /* ВКЛ / ВЫКЛ */
        if (s_mode != TH_MODE_OFF) {
            s_mode_prev = (s_mode == TH_MODE_SETUP) ? TH_MODE_AUTO : s_mode;
            enter_mode(TH_MODE_OFF);                       /* из SETUP параметры сохранятся */
        } else {
            enter_mode(s_mode_prev);
        }
    } else if (e1 == BTN_EVT_SHORT) {                      /* следующий режим */
        if (is_cycle_mode(s_mode)) {
            enter_mode(next_cycle_mode(s_mode));
        }
    }

    /* Кнопка 2 */
    if (e2 == BTN_EVT_LONG) {
        if (s_mode == TH_MODE_SETUP) {                     /* сохранить и выйти */
            enter_mode(TH_MODE_AUTO);
        } else if (is_cycle_mode(s_mode)) {                /* войти в SETUP */
            enter_mode(TH_MODE_SETUP);
        }
    } else if (e2 == BTN_EVT_SHORT) {
        if (s_mode == TH_MODE_SETUP) {                     /* следующий параметр */
            s_param = (param_t)((s_param + 1) % PARAM_COUNT);
            pot_lock();
        } else if (is_cycle_mode(s_mode)) {
            enter_mode(next_cycle_mode(s_mode));
        }
    }
}

static void handle_pot(uint16_t pot)
{
    if (s_mode != TH_MODE_SETUP) {
        return;
    }
    if (s_pot_locked) {
        uint16_t d = (pot > s_pot_ref) ? (pot - s_pot_ref) : (s_pot_ref - pot);
        if (d < POT_TAKEOVER_LSB) {
            return;
        }
        s_pot_locked = false;
    }
    switch (s_param) {
    case PARAM_TARGET: s_edit.target_dC = th_pot_to_target(pot); break;
    case PARAM_HYST:   s_edit.hyst_dC   = th_pot_to_hyst(pot);   break;
    case PARAM_PERIOD: s_edit.period_ms = th_pot_to_period(pot); break;
    default: break;
    }
}

static void telemetry(void)
{
    const th_params_t *p = active_params();
    if (s_sensor_ok) {
        uart_puts("T="); uart_put_dC(s_temp_dC);
        uart_puts(" RH="); uart_put_int(s_hum_pct);
        uart_puts("%");
    } else {
        uart_puts(s_sensor_checked ? "SENSOR=FAULT" : "SENSOR=WAIT");
    }
    uart_puts(" SET=");   uart_put_dC(p->target_dC);
    uart_puts(" HYST="); uart_put_dC(p->hyst_dC);
    uart_puts(" P=");    uart_put_int(p->period_ms);
    uart_puts(" ON<=");  uart_put_dC(th_on_threshold(s_mode, p));
    uart_puts(" OFF>="); uart_put_dC(th_off_threshold(s_mode, p));
    uart_puts(" MODE="); uart_puts(th_mode_name(s_mode));
    if (s_mode == TH_MODE_SETUP) {
        static const char *const pn[PARAM_COUNT] = { "TARGET", "HYST", "PERIOD" };
        uart_puts("/"); uart_puts(pn[s_param]);
        uart_puts(s_pot_locked ? "(lock)" : "");
    }
    uart_puts(" HEAT_REQ="); uart_puts(s_heat_request ? "1" : "0");
    uart_puts("\r\n");
}

/* Индикация режима и выбранного параметра настройки */
static void update_leds(void)
{
    uint32_t t       = g_ms;
    bool     blink1  = (t % 1000U) < 500U;     /* 1 Гц */
    bool     blink4  = (t % 250U)  < 125U;     /* 4 Гц */
    uint8_t  mask    = 0;

    if (s_mode != TH_MODE_OFF && s_sensor_checked && !s_sensor_ok) {
        mode_leds_set(blink4 ? MODE_LED_GREEN | MODE_LED_ORANGE | MODE_LED_RED | MODE_LED_BLUE : 0U);
        return;
    }

    switch (s_mode) {
    case TH_MODE_AUTO: mask = MODE_LED_GREEN; break;
    case TH_MODE_CONT: mask = MODE_LED_ORANGE; break;
    case TH_MODE_ECO:  mask = MODE_LED_RED; break;
    case TH_MODE_SETUP: {
        static const uint8_t param_leds[PARAM_COUNT] = {
            [PARAM_TARGET] = MODE_LED_GREEN,
            [PARAM_HYST] = MODE_LED_ORANGE,
            [PARAM_PERIOD] = MODE_LED_RED,
        };
        mask = MODE_LED_BLUE | (blink4 ? param_leds[s_param] : 0U);
        break;
    }
    case TH_MODE_OFF:  mask = blink1 ? MODE_LED_BLUE : 0U; break;
    default: break;
    }
    mode_leds_set(mask);
}

/* ------------------------------------------------------------------ */
int main(void)
{
    board_init();
    update_heat_request();
    uart_init();
    dht11_init();
    tim6_init_1ms();
    adc_init();                         /* АЦП — до TIM2, чтобы не пропустить первый TRGO */
    tim2_init_trigger(s_params.period_ms);

    uart_puts("\r\nThermostat (variant 8), STM32F407G-DISC1, DHT11 on PE8\r\n");

    uint32_t last_telemetry_ms = g_ms;
    for (;;) {
        adc_sample_t smp;

        handle_buttons();
        poll_sensor();

        if (adc_get_sample(&smp)) {
            s_pot_last = smp.pot_raw;
            handle_pot(smp.pot_raw);

            update_heat_request();
        }

        uint32_t now = g_ms;
        if ((uint32_t)(now - last_telemetry_ms) >= TELEMETRY_PERIOD_MS) {
            last_telemetry_ms = now;
            telemetry();
        }

        update_leds();
        /* Ядро остаётся активным для стабильного чтения ОЗУ по SWD. */
    }
}
