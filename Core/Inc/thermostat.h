/**
 * @file    thermostat.h
 * @brief   Логика термостата (вариант 8). Не зависит от железа —
 *          компилируется и тестируется на ПК (см. test/).
 *
 * Все температуры — в десятых долях градуса (dC): 23.4 °C -> 234.
 */
#ifndef THERMOSTAT_H
#define THERMOSTAT_H

#include <stdint.h>
#include <stdbool.h>

/** Режимы работы системы */
typedef enum {
    TH_MODE_AUTO = 0,   /**< поддержание температуры с гистерезисом     */
    TH_MODE_CONT,       /**< непрерывный нагрев                          */
    TH_MODE_ECO,        /**< нагрев только при значительном отклонении   */
    TH_MODE_SETUP,      /**< настройка параметров (регулирование = AUTO) */
    TH_MODE_OFF,        /**< нагреватель выключен                        */
    TH_MODE_COUNT
} th_mode_t;

/** Настраиваемые параметры */
typedef struct {
    int16_t  target_dC;   /**< целевая температура, 0.1 °C       */
    int16_t  hyst_dC;     /**< ширина петли гистерезиса, 0.1 °C  */
    uint16_t period_ms;   /**< период измерения/контроля, мс      */
} th_params_t;

/* Границы параметров (используются при настройке потенциометром) */
#define TH_TARGET_MIN_dC    150     /* 15.0 °C */
#define TH_TARGET_MAX_dC    350     /* 35.0 °C */
#define TH_TARGET_STEP_dC     5     /*  0.5 °C */
#define TH_HYST_MIN_dC        5     /*  0.5 °C */
#define TH_HYST_MAX_dC       50     /*  5.0 °C */
#define TH_PERIOD_MIN_ms    100
#define TH_PERIOD_MAX_ms   2000
#define TH_PERIOD_STEP_ms   100

/** Дополнительное отклонение, после которого включается нагрев в ECO */
#define TH_ECO_OFFSET_dC     20     /*  2.0 °C */

/** Допустимый диапазон показаний датчика; вне его — авария датчика */
#define TH_SENSOR_MIN_dC     20     /*   2.0 °C */
#define TH_SENSOR_MAX_dC   1000     /* 100.0 °C */

/** Значения по умолчанию */
#define TH_DEFAULT_PARAMS { .target_dC = 260, .hyst_dC = 10, .period_ms = 500 }

/** true — показание датчика вне допустимого диапазона (обрыв/КЗ) */
bool th_sensor_fault(int16_t temp_dC);

/**
 * Вычисляет новое состояние нагревателя.
 * @param mode        текущий режим
 * @param p           параметры регулирования
 * @param temp_dC     измеренная (отфильтрованная) температура
 * @param heater_prev предыдущее состояние нагревателя (нужно для гистерезиса)
 * @return true — нагреватель включить
 */
bool th_update(th_mode_t mode, const th_params_t *p, int16_t temp_dC, bool heater_prev);

/** Порог включения нагрева для режима (для вывода/отладки) */
int16_t th_on_threshold(th_mode_t mode, const th_params_t *p);
/** Порог выключения нагрева для режима */
int16_t th_off_threshold(th_mode_t mode, const th_params_t *p);

/** Преобразование кода АЦП потенциометра (0..4095) в значение параметра */
int16_t  th_pot_to_target(uint16_t adc);
int16_t  th_pot_to_hyst(uint16_t adc);
uint16_t th_pot_to_period(uint16_t adc);

/** Короткое имя режима для UART */
const char *th_mode_name(th_mode_t mode);

#endif /* THERMOSTAT_H */
