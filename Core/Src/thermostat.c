/**
 * @file    thermostat.c
 * @brief   Логика термостата: двухпозиционное регулирование с гистерезисом.
 *
 *  AUTO / SETUP:  ON  при T <= Tset - H/2
 *                 OFF при T >= Tset + H/2
 *                 между порогами — состояние сохраняется (гистерезис)
 *  ECO:           ON  при T <= Tset - H/2 - ECO_OFFSET   (значительное отклонение)
 *                 OFF при T >= Tset                       (без перегрева выше уставки)
 *  CONT:          всегда ON
 *  OFF:           всегда OFF
 *  Авария датчика (показание вне диапазона) — нагрев принудительно OFF в любом режиме.
 */
#include "thermostat.h"  /* Подключает объявления из thermostat.h */

bool th_sensor_fault(int16_t temp_dC)  /* Проверяет допустимый диапазон измеренной температуры */
{  /* Открывает тело блока */
    return (temp_dC < TH_SENSOR_MIN_dC) || (temp_dC > TH_SENSOR_MAX_dC);  /* Возвращает результат выражения (temp_dC < TH_SENSOR_MIN_dC) || (temp_dC > TH_SENSOR_MAX_dC) */
}  /* Закрывает функции th_sensor_fault */

int16_t th_on_threshold(th_mode_t mode, const th_params_t *p)  /* Вычисляет температуру включения нагрева с учётом режима */
{  /* Открывает тело блока */
    int16_t thr = (int16_t)(p->target_dC - p->hyst_dC / 2);  /* Обновляет расчётный порог включения по выражению справа */
    if (mode == TH_MODE_ECO) {  /* Выполняет блок, если истинно условие: (mode == TH_MODE_ECO) */
        thr = (int16_t)(thr - TH_ECO_OFFSET_dC);  /* Обновляет расчётный порог включения по выражению справа */
    }  /* Закрывает ветку if */
    return thr;  /* Возвращает расчётный порог включения */
}  /* Закрывает функции th_on_threshold */

int16_t th_off_threshold(th_mode_t mode, const th_params_t *p)  /* Вычисляет температуру выключения нагрева с учётом режима */
{  /* Открывает тело блока */
    if (mode == TH_MODE_ECO) {  /* Выполняет блок, если истинно условие: (mode == TH_MODE_ECO) */
        return p->target_dC;  /* Возвращает результат выражения p->target_dC */
    }  /* Закрывает ветку if */
    /* (hyst+1)/2 — чтобы при нечётном H ширина петли была ровно H */
    return (int16_t)(p->target_dC + (p->hyst_dC + 1) / 2);  /* Возвращает результат выражения (int16_t)(p->target_dC + (p->hyst_dC + 1) / 2) */
}  /* Закрывает функции th_off_threshold */

bool th_update(th_mode_t mode, const th_params_t *p, int16_t temp_dC, bool heater_prev)  /* Определяет состояние нагрева по режиму, порогам и предыдущему состоянию */
{  /* Открывает тело блока */
    if (th_sensor_fault(temp_dC)) {  /* Выполняет блок, если истинно условие: (th_sensor_fault(temp_dC)) */
        return false;                       /* безопасное состояние */
    }  /* Закрывает ветку if */

    switch (mode) {  /* Выбирает ветку по значению выражения: (mode) */
    case TH_MODE_CONT:  /* Обрабатывает вариант TH_MODE_CONT */
        return true;  /* Возвращает подтверждение успешной операции */

    case TH_MODE_OFF:  /* Обрабатывает вариант TH_MODE_OFF */
        return false;  /* Возвращает отрицательный результат */

    case TH_MODE_AUTO:  /* Обрабатывает вариант TH_MODE_AUTO */
    case TH_MODE_SETUP:  /* Обрабатывает вариант TH_MODE_SETUP */
    case TH_MODE_ECO:  /* Обрабатывает вариант TH_MODE_ECO */
        if (temp_dC <= th_on_threshold(mode, p)) {  /* Выполняет блок, если истинно условие: (temp_dC <= th_on_threshold(mode, p)) */
            return true;  /* Возвращает подтверждение успешной операции */
        }  /* Закрывает ветку if */
        if (temp_dC >= th_off_threshold(mode, p)) {  /* Выполняет блок, если истинно условие: (temp_dC >= th_off_threshold(mode, p)) */
            return false;  /* Возвращает отрицательный результат */
        }  /* Закрывает ветку if */
        return heater_prev;                 /* внутри петли — без изменений */

    default:  /* Обрабатывает значение, для которого нет отдельной ветки */
        return false;  /* Возвращает отрицательный результат */
    }  /* Закрывает блок */
}  /* Закрывает функции th_update */

/* Линейное отображение 0..4095 -> [min..max] с шагом step */
static int32_t map_step(uint16_t adc, int32_t min, int32_t max, int32_t step)  /* Линейно переводит отсчёт в диапазон параметра и округляет до шага */
{  /* Открывает тело блока */
    if (adc > 4095U) {  /* Выполняет блок, если истинно условие: (adc > 4095U) */
        adc = 4095U;  /* Вычисляет adc по выражению справа */
    }  /* Закрывает ветку if */
    int32_t steps = (max - min) / step;                     /* число шагов */
    int32_t k = ((int32_t)adc * steps + 2047) / 4095;       /* с округлением */
    return min + k * step;  /* Возвращает результат выражения min + k * step */
}  /* Закрывает функции map_step */

int16_t th_pot_to_target(uint16_t adc)  /* Переводит отсчёт АЦП в уставку */
{  /* Открывает тело блока */
    return (int16_t)map_step(adc, TH_TARGET_MIN_dC, TH_TARGET_MAX_dC, TH_TARGET_STEP_dC);  /* Возвращает результат выражения (int16_t)map_step(adc, TH_TARGET_MIN_dC, TH_TARGET_MAX_dC, TH_TARGET_STEP_dC) */
}  /* Закрывает функции th_pot_to_target */

int16_t th_pot_to_hyst(uint16_t adc)  /* Переводит отсчёт АЦП в ширину гистерезиса */
{  /* Открывает тело блока */
    return (int16_t)map_step(adc, TH_HYST_MIN_dC, TH_HYST_MAX_dC, 1);  /* Возвращает результат выражения (int16_t)map_step(adc, TH_HYST_MIN_dC, TH_HYST_MAX_dC, 1) */
}  /* Закрывает функции th_pot_to_hyst */

uint16_t th_pot_to_period(uint16_t adc)  /* Переводит отсчёт АЦП в период преобразований */
{  /* Открывает тело блока */
    return (uint16_t)map_step(adc, TH_PERIOD_MIN_ms, TH_PERIOD_MAX_ms, TH_PERIOD_STEP_ms);  /* Возвращает результат выражения (uint16_t)map_step(adc, TH_PERIOD_MIN_ms, TH_PERIOD_MAX_ms, TH_PERIOD_STEP_ms) */
}  /* Закрывает функции th_pot_to_period */

const char *th_mode_name(th_mode_t mode)  /* Возвращает текстовое имя режима */
{  /* Открывает тело блока */
    static const char *const names[TH_MODE_COUNT] = { "AUTO", "CONT", "ECO", "SETUP", "OFF" };  /* Инициализирует names[TH_MODE_COUNT] указанным значением */
    return (mode < TH_MODE_COUNT) ? names[mode] : "?";  /* Возвращает результат выражения (mode < TH_MODE_COUNT) ? names[mode] : "?" */
}  /* Закрывает функции *th_mode_name */
