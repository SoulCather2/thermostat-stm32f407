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
#include "board.h"  /* Подключает объявления из board.h */
#include "timers.h"  /* Подключает объявления из timers.h */
#include "adc.h"  /* Подключает объявления из adc.h */
#include "uart.h"  /* Подключает объявления из uart.h */
#include "thermostat.h"  /* Подключает объявления из thermostat.h */
#include "dht11.h"  /* Подключает объявления из dht11.h */

#define SETUP_PERIOD_MS     100U    /* в SETUP опрашиваем потенциометр чаще */
#define POT_TAKEOVER_LSB    80U     /* «захват» потенциометра: ~2 % хода     */
#define TELEMETRY_PERIOD_MS 100U   /* 10 строк UART в секунду */
#define DHT_POLL_MS         2100U   /* интервал больше 2 с, включая паузу после питания */

typedef enum { PARAM_TARGET = 0, PARAM_HYST, PARAM_PERIOD, PARAM_COUNT } param_t;  /* Объявляет перечисление допустимых значений */

/* ---------------- Состояние системы ---------------- */
static th_mode_t   s_mode      = TH_MODE_AUTO;  /* Обновляет текущий режим по выражению справа */
static th_mode_t   s_mode_prev = TH_MODE_AUTO;        /* куда вернуться после OFF */
static th_params_t s_params    = TH_DEFAULT_PARAMS;   /* рабочие параметры        */
static th_params_t s_edit;                             /* редактируемая копия      */
static param_t     s_param     = PARAM_TARGET;  /* Обновляет выбранный параметр настройки по выражению справа */
static bool        s_heat_request = false;  /* Обновляет запрос на нагрев по выражению справа */
static uint32_t    s_last_sensor_poll;  /* Объявляет s_last_sensor_poll для использования в этом модуле */
static bool        s_sensor_checked;  /* Объявляет s_sensor_checked для использования в этом модуле */
static bool        s_sensor_ok;  /* Объявляет s_sensor_ok для использования в этом модуле */
static int16_t     s_temp_dC;  /* Объявляет s_temp_dC для использования в этом модуле */
static uint8_t     s_hum_pct;  /* Объявляет s_hum_pct для использования в этом модуле */

/* Телеметрия для MCUViewer: именованные переменные в ОЗУ для чтения по SWD. */
volatile float    plot_temp_C;  /* Объявляет plot_temp_C для использования в этом модуле */
volatile float    plot_target_C;  /* Объявляет plot_target_C для использования в этом модуле */
volatile float    plot_heat_on_C;  /* Объявляет plot_heat_on_C для использования в этом модуле */
volatile float    plot_heat_off_C;  /* Объявляет plot_heat_off_C для использования в этом модуле */
volatile uint32_t plot_heat;  /* Объявляет plot_heat для использования в этом модуле */
volatile uint32_t plot_sensor_ok;  /* Объявляет plot_sensor_ok для использования в этом модуле */

/* «Мягкий захват» потенциометра: параметр не прыгает при входе в SETUP
 * и при смене параметра, пока ручку не сдвинули примерно на 2 % хода */
static uint16_t    s_pot_ref;  /* Объявляет s_pot_ref для использования в этом модуле */
static bool        s_pot_locked = true;  /* Обновляет блокировка редактирования до поворота ручки по выражению справа */
static uint16_t    s_pot_last;  /* Объявляет s_pot_last для использования в этом модуле */

/* ------------------------------------------------------------------ */
static const th_params_t *active_params(void)  /* Выбирает редактируемые или рабочие настройки по текущему режиму */
{  /* Открывает тело блока */
    return (s_mode == TH_MODE_SETUP) ? &s_edit : &s_params;  /* Возвращает результат выражения (s_mode == TH_MODE_SETUP) ? &s_edit : &s_params */
}  /* Закрывает функции *active_params */

static void update_heat_request(void)  /* Пересчитывает нагрев, обновляет светодиод и переменные графиков */
{  /* Открывает тело блока */
    const th_params_t *p = active_params();  /* Инициализирует p указанным значением */
    s_heat_request = s_sensor_ok && th_update(s_mode, p, s_temp_dC, s_heat_request);  /* Обновляет запрос на нагрев по выражению справа */
    heat_led_set(s_heat_request);  /* Устанавливает состояние внешнего светодиода нагрева на PB7 */

    plot_temp_C = (float)s_temp_dC / 10.0f;  /* Обновляет температура в градусах для MCUViewer по выражению справа */
    plot_target_C = (float)p->target_dC / 10.0f;  /* Обновляет уставка в градусах для MCUViewer по выражению справа */
    plot_heat_on_C = (float)th_on_threshold(s_mode, p) / 10.0f;  /* Обновляет порог включения для MCUViewer по выражению справа */
    plot_heat_off_C = (float)th_off_threshold(s_mode, p) / 10.0f;  /* Обновляет порог выключения для MCUViewer по выражению справа */
    plot_heat = s_heat_request;  /* Обновляет команда нагрева для MCUViewer по выражению справа */
    plot_sensor_ok = s_sensor_ok;  /* Обновляет достоверность датчика для MCUViewer по выражению справа */
}  /* Закрывает функции update_heat_request */

static void poll_sensor(void)  /* Проверяет время опроса и обновляет показания датчика */
{  /* Открывает тело блока */
    uint32_t now = g_ms;  /* Обновляет текущее время в миллисекундах по выражению справа */
    if ((uint32_t)(now - s_last_sensor_poll) < DHT_POLL_MS) {  /* Выполняет блок, если истинно условие: ((uint32_t)(now - s_last_sensor_poll) < DHT_POLL_MS) */
        return;  /* Завершает функцию досрочно */
    }  /* Закрывает ветку if */

    s_last_sensor_poll = now;  /* Обновляет время последнего запуска опроса DHT11 по выражению справа */
    s_sensor_ok = dht11_read(&s_temp_dC, &s_hum_pct) && !th_sensor_fault(s_temp_dC);  /* Обновляет признак достоверного показания по выражению справа */
    s_sensor_checked = true;  /* Обновляет признак завершённой попытки опроса по выражению справа */
    update_heat_request();  /* Пересчитывает нагрев, обновляет светодиод и переменные графиков */
}  /* Закрывает функции poll_sensor */

static void pot_lock(void)  /* Запоминает положение ручки и ждёт её поворота */
{  /* Открывает тело блока */
    s_pot_ref    = s_pot_last;  /* Обновляет положение ручки в момент выбора параметра по выражению справа */
    s_pot_locked = true;  /* Обновляет блокировка редактирования до поворота ручки по выражению справа */
}  /* Закрывает функции pot_lock */

static void enter_mode(th_mode_t m)  /* Переключает режим и применяет соответствующие настройки */
{  /* Открывает тело блока */
    if (s_mode == TH_MODE_SETUP && m != TH_MODE_SETUP) {  /* Выполняет блок, если истинно условие: (s_mode == TH_MODE_SETUP && m != TH_MODE_SETUP) */
        s_params = s_edit;                       /* сохранить настройки */
    }  /* Закрывает ветку if */
    if (m == TH_MODE_SETUP) {  /* Выполняет блок, если истинно условие: (m == TH_MODE_SETUP) */
        s_edit  = s_params;  /* Обновляет редактируемая копия настроек по выражению справа */
        s_param = PARAM_TARGET;  /* Обновляет выбранный параметр настройки по выражению справа */
        pot_lock();  /* Запоминает положение ручки и ждёт её поворота */
        tim2_set_period(SETUP_PERIOD_MS);  /* Устанавливает новый период запуска АЦП */
    } else {  /* Выполняется при ложности предыдущего условия */
        tim2_set_period(s_params.period_ms);  /* Устанавливает новый период запуска АЦП */
    }  /* Закрывает блок */
    s_mode = m;  /* Обновляет текущий режим по выражению справа */
    update_heat_request();  /* Реакция на смену режима без ожидания отсчёта АЦП. */
}  /* Закрывает функции enter_mode */

/* Следующий режим при коротком нажатии кнопки 1 или 2 вне SETUP */
static th_mode_t next_cycle_mode(th_mode_t m)  /* Выбирает следующий режим в цикле AUTO, CONT, ECO */
{  /* Открывает тело блока */
    return (m == TH_MODE_AUTO) ? TH_MODE_CONT :  /* Возвращает результат выражения (m == TH_MODE_AUTO) ? TH_MODE_CONT : */
           (m == TH_MODE_CONT) ? TH_MODE_ECO  : TH_MODE_AUTO;  /* Продолжает вычисление условия или выражения с предыдущей строки */
}  /* Закрывает функции next_cycle_mode */

static bool is_cycle_mode(th_mode_t m)  /* Проверяет, входит ли режим в цикл AUTO, CONT, ECO */
{  /* Открывает тело блока */
    return (m == TH_MODE_AUTO) || (m == TH_MODE_CONT) || (m == TH_MODE_ECO);  /* Возвращает результат выражения (m == TH_MODE_AUTO) || (m == TH_MODE_CONT) || (m == TH_MODE_ECO) */
}  /* Закрывает функции is_cycle_mode */

/* ------------------------------------------------------------------ */
static void handle_buttons(void)  /* Выполняет команды по событиям двух кнопок */
{  /* Открывает тело блока */
    button_evt_t e1 = button_get(BTN_1);  /* Инициализирует e1 указанным значением */
    button_evt_t e2 = button_get(BTN_2);  /* Инициализирует e2 указанным значением */

    /* Кнопка 1 */
    if (e1 == BTN_EVT_LONG) {                              /* ВКЛ / ВЫКЛ */
        if (s_mode != TH_MODE_OFF) {  /* Выполняет блок, если истинно условие: (s_mode != TH_MODE_OFF) */
            s_mode_prev = (s_mode == TH_MODE_SETUP) ? TH_MODE_AUTO : s_mode;  /* Обновляет режим для возврата после OFF по выражению справа */
            enter_mode(TH_MODE_OFF);                       /* из SETUP параметры сохранятся */
        } else {  /* Выполняется при ложности предыдущего условия */
            enter_mode(s_mode_prev);  /* Переключает режим и применяет соответствующие настройки */
        }  /* Закрывает блок */
    } else if (e1 == BTN_EVT_SHORT) {                      /* следующий режим */
        if (is_cycle_mode(s_mode)) {  /* Выполняет блок, если истинно условие: (is_cycle_mode(s_mode)) */
            enter_mode(next_cycle_mode(s_mode));  /* Переключает режим и применяет соответствующие настройки */
        }  /* Закрывает ветку if */
    }  /* Закрывает блок */

    /* Кнопка 2 */
    if (e2 == BTN_EVT_LONG) {  /* Выполняет блок, если истинно условие: (e2 == BTN_EVT_LONG) */
        if (s_mode == TH_MODE_SETUP) {                     /* сохранить и выйти */
            enter_mode(TH_MODE_AUTO);  /* Переключает режим и применяет соответствующие настройки */
        } else if (is_cycle_mode(s_mode)) {                /* войти в SETUP */
            enter_mode(TH_MODE_SETUP);  /* Переключает режим и применяет соответствующие настройки */
        }  /* Закрывает блок */
    } else if (e2 == BTN_EVT_SHORT) {  /* При ложности предыдущей ветки проверяет (e2 == BTN_EVT_SHORT) */
        if (s_mode == TH_MODE_SETUP) {                     /* следующий параметр */
            s_param = (param_t)((s_param + 1) % PARAM_COUNT);  /* Обновляет выбранный параметр настройки по выражению справа */
            pot_lock();  /* Запоминает положение ручки и ждёт её поворота */
        } else if (is_cycle_mode(s_mode)) {  /* При ложности предыдущей ветки проверяет (is_cycle_mode(s_mode)) */
            enter_mode(next_cycle_mode(s_mode));  /* Переключает режим и применяет соответствующие настройки */
        }  /* Закрывает блок */
    }  /* Закрывает блок */
}  /* Закрывает функции handle_buttons */

static void handle_pot(uint16_t pot)  /* В режиме SETUP преобразует положение ручки в выбранный параметр */
{  /* Открывает тело блока */
    if (s_mode != TH_MODE_SETUP) {  /* Выполняет блок, если истинно условие: (s_mode != TH_MODE_SETUP) */
        return;  /* Завершает функцию досрочно */
    }  /* Закрывает ветку if */
    if (s_pot_locked) {  /* Выполняет блок, если истинно условие: (s_pot_locked) */
        uint16_t d = (pot > s_pot_ref) ? (pot - s_pot_ref) : (s_pot_ref - pot);  /* Инициализирует d указанным значением */
        if (d < POT_TAKEOVER_LSB) {  /* Выполняет блок, если истинно условие: (d < POT_TAKEOVER_LSB) */
            return;  /* Завершает функцию досрочно */
        }  /* Закрывает ветку if */
        s_pot_locked = false;  /* Обновляет блокировка редактирования до поворота ручки по выражению справа */
    }  /* Закрывает ветку if */
    switch (s_param) {  /* Выбирает ветку по значению выражения: (s_param) */
    case PARAM_TARGET: s_edit.target_dC = th_pot_to_target(pot); break;  /* Обрабатывает вариант PARAM_TARGET — обновляет редактируемая уставка по выражению справа */
    case PARAM_HYST:   s_edit.hyst_dC   = th_pot_to_hyst(pot);   break;  /* Обрабатывает вариант PARAM_HYST — обновляет редактируемый гистерезис по выражению справа */
    case PARAM_PERIOD: s_edit.period_ms = th_pot_to_period(pot); break;  /* Обрабатывает вариант PARAM_PERIOD — обновляет редактируемый период ацп по выражению справа */
    default: break;  /* Обрабатывает значение, для которого нет отдельной ветки */
    }  /* Закрывает блок */
}  /* Закрывает функции handle_pot */

static void telemetry(void)  /* Собирает и передаёт строку состояния термостата */
{  /* Открывает тело блока */
    const th_params_t *p = active_params();  /* Инициализирует p указанным значением */
    if (s_sensor_ok) {  /* Выполняет блок, если истинно условие: (s_sensor_ok) */
        uart_puts("T="); uart_put_dC(s_temp_dC);  /* Отправляет строку по UART до нулевого символа */
        uart_puts(" RH="); uart_put_int(s_hum_pct);  /* Отправляет строку по UART до нулевого символа */
        uart_puts("%");  /* Отправляет строку по UART до нулевого символа */
    } else {  /* Выполняется при ложности предыдущего условия */
        uart_puts(s_sensor_checked ? "SENSOR=FAULT" : "SENSOR=WAIT");  /* Отправляет строку по UART до нулевого символа */
    }  /* Закрывает блок */
    uart_puts(" SET=");   uart_put_dC(p->target_dC);  /* Отправляет строку по UART до нулевого символа */
    uart_puts(" HYST="); uart_put_dC(p->hyst_dC);  /* Отправляет строку по UART до нулевого символа */
    uart_puts(" P=");    uart_put_int(p->period_ms);  /* Отправляет строку по UART до нулевого символа */
    uart_puts(" ON<=");  uart_put_dC(th_on_threshold(s_mode, p));  /* Отправляет строку по UART до нулевого символа */
    uart_puts(" OFF>="); uart_put_dC(th_off_threshold(s_mode, p));  /* Отправляет строку по UART до нулевого символа */
    uart_puts(" MODE="); uart_puts(th_mode_name(s_mode));  /* Отправляет строку по UART до нулевого символа */
    if (s_mode == TH_MODE_SETUP) {  /* Выполняет блок, если истинно условие: (s_mode == TH_MODE_SETUP) */
        static const char *const pn[PARAM_COUNT] = { "TARGET", "HYST", "PERIOD" };  /* Инициализирует pn[PARAM_COUNT] указанным значением */
        uart_puts("/"); uart_puts(pn[s_param]);  /* Отправляет строку по UART до нулевого символа */
        uart_puts(s_pot_locked ? "(lock)" : "");  /* Отправляет строку по UART до нулевого символа */
    }  /* Закрывает ветку if */
    uart_puts(" HEAT_REQ="); uart_puts(s_heat_request ? "1" : "0");  /* Отправляет строку по UART до нулевого символа */
    uart_puts("\r\n");  /* Отправляет строку по UART до нулевого символа */
}  /* Закрывает функции telemetry */

/* Индикация режима и выбранного параметра настройки */
static void update_leds(void)  /* Выбирает индикацию текущего режима или ошибки датчика */
{  /* Открывает тело блока */
    uint32_t t       = g_ms;  /* Инициализирует t указанным значением */
    bool     blink1  = (t % 1000U) < 500U;     /* 1 Гц */
    bool     blink4  = (t % 250U)  < 125U;     /* 4 Гц */
    uint8_t  mask    = 0;  /* Инициализирует mask указанным значением */

    if (s_mode != TH_MODE_OFF && s_sensor_checked && !s_sensor_ok) {  /* Выполняет блок, если истинно условие: (s_mode != TH_MODE_OFF && s_sensor_checked && !s_sensor_ok) */
        mode_leds_set(blink4 ? MODE_LED_GREEN | MODE_LED_ORANGE | MODE_LED_RED | MODE_LED_BLUE : 0U);  /* Управляет встроенными светодиодами по битовой маске */
        return;  /* Завершает функцию досрочно */
    }  /* Закрывает ветку if */

    switch (s_mode) {  /* Выбирает ветку по значению выражения: (s_mode) */
    case TH_MODE_AUTO: mask = MODE_LED_GREEN; break;  /* Обрабатывает вариант TH_MODE_AUTO — вычисляет mask по выражению справа */
    case TH_MODE_CONT: mask = MODE_LED_ORANGE; break;  /* Обрабатывает вариант TH_MODE_CONT — вычисляет mask по выражению справа */
    case TH_MODE_ECO:  mask = MODE_LED_RED; break;  /* Обрабатывает вариант TH_MODE_ECO — вычисляет mask по выражению справа */
    case TH_MODE_SETUP: {  /* Обрабатывает вариант TH_MODE_SETUP — открывает тело блок */
        static const uint8_t param_leds[PARAM_COUNT] = {  /* Инициализирует param_leds[PARAM_COUNT] указанным значением */
            [PARAM_TARGET] = MODE_LED_GREEN,  /* Вычисляет [PARAM_TARGET] по выражению справа */
            [PARAM_HYST] = MODE_LED_ORANGE,  /* Вычисляет [PARAM_HYST] по выражению справа */
            [PARAM_PERIOD] = MODE_LED_RED,  /* Вычисляет [PARAM_PERIOD] по выражению справа */
        };  /* Закрывает блок */
        mask = MODE_LED_BLUE | (blink4 ? param_leds[s_param] : 0U);  /* Вычисляет mask по выражению справа */
        break;  /* Выходит из текущего цикла или ветки switch */
    }  /* Закрывает блок */
    case TH_MODE_OFF:  mask = blink1 ? MODE_LED_BLUE : 0U; break;  /* Обрабатывает вариант TH_MODE_OFF — вычисляет mask по выражению справа */
    default: break;  /* Обрабатывает значение, для которого нет отдельной ветки */
    }  /* Закрывает блок */
    mode_leds_set(mask);  /* Управляет встроенными светодиодами по битовой маске */
}  /* Закрывает функции update_leds */

/* ------------------------------------------------------------------ */
int main(void)  /* Инициализирует устройство и запускает основной цикл */
{  /* Открывает тело блока */
    board_init();  /* Включает тактирование GPIO и настраивает выводы стенда */
    update_heat_request();  /* Пересчитывает нагрев, обновляет светодиод и переменные графиков */
    uart_init();  /* Настраивает передачу по USART2 на PA2 со скоростью 115200 бод */
    dht11_init();  /* Настраивает линию датчика и запускает счётчик тактов DWT */
    tim6_init_1ms();  /* Настраивает прерывание TIM6 с интервалом 1 мс */
    adc_init();                         /* АЦП — до TIM2, чтобы не пропустить первый TRGO */
    tim2_init_trigger(s_params.period_ms);  /* Настраивает TIM2 на запуск АЦП сигналом TRGO */

    uart_puts("\r\nThermostat (variant 8), STM32F407G-DISC1, DHT11 on PE8\r\n");  /* Отправляет строку по UART до нулевого символа */

    uint32_t last_telemetry_ms = g_ms;  /* Обновляет время предыдущей передачи телеметрии по выражению справа */
    for (;;) {  /* Повторяет блок с заданным счётчиком и условием: (;;) */
        adc_sample_t smp;  /* Объявляет smp для использования в этом модуле */

        handle_buttons();  /* Выполняет команды по событиям двух кнопок */
        poll_sensor();  /* Проверяет время опроса и обновляет показания датчика */

        if (adc_get_sample(&smp)) {  /* Выполняет блок, если истинно условие: (adc_get_sample(&smp)) */
            s_pot_last = smp.pot_raw;  /* Обновляет последний отсчёт потенциометра по выражению справа */
            handle_pot(smp.pot_raw);  /* В режиме SETUP преобразует положение ручки в выбранный параметр */

            update_heat_request();  /* Пересчитывает нагрев, обновляет светодиод и переменные графиков */
        }  /* Закрывает ветку if */

        uint32_t now = g_ms;  /* Обновляет текущее время в миллисекундах по выражению справа */
        if ((uint32_t)(now - last_telemetry_ms) >= TELEMETRY_PERIOD_MS) {  /* Выполняет блок, если истинно условие: ((uint32_t)(now - last_telemetry_ms) >= TELEMETRY_PERIOD_MS) */
            last_telemetry_ms = now;  /* Обновляет время предыдущей передачи телеметрии по выражению справа */
            telemetry();  /* Собирает и передаёт строку состояния термостата */
        }  /* Закрывает ветку if */

        update_leds();  /* Выбирает индикацию текущего режима или ошибки датчика */
        /* Ядро остаётся активным для стабильного чтения ОЗУ по SWD. */
    }  /* Закрывает блок */
}  /* Закрывает функции main */
