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
#include "thermostat.h"

bool th_sensor_fault(int16_t temp_dC)
{
    return (temp_dC < TH_SENSOR_MIN_dC) || (temp_dC > TH_SENSOR_MAX_dC);
}

int16_t th_on_threshold(th_mode_t mode, const th_params_t *p)
{
    int16_t thr = (int16_t)(p->target_dC - p->hyst_dC / 2);
    if (mode == TH_MODE_ECO) {
        thr = (int16_t)(thr - TH_ECO_OFFSET_dC);
    }
    return thr;
}

int16_t th_off_threshold(th_mode_t mode, const th_params_t *p)
{
    if (mode == TH_MODE_ECO) {
        return p->target_dC;
    }
    /* (hyst+1)/2 — чтобы при нечётном H ширина петли была ровно H */
    return (int16_t)(p->target_dC + (p->hyst_dC + 1) / 2);
}

bool th_update(th_mode_t mode, const th_params_t *p, int16_t temp_dC, bool heater_prev)
{
    if (th_sensor_fault(temp_dC)) {
        return false;                       /* безопасное состояние */
    }

    switch (mode) {
    case TH_MODE_CONT:
        return true;

    case TH_MODE_OFF:
        return false;

    case TH_MODE_AUTO:
    case TH_MODE_SETUP:
    case TH_MODE_ECO:
        if (temp_dC <= th_on_threshold(mode, p)) {
            return true;
        }
        if (temp_dC >= th_off_threshold(mode, p)) {
            return false;
        }
        return heater_prev;                 /* внутри петли — без изменений */

    default:
        return false;
    }
}

/* Линейное отображение 0..4095 -> [min..max] с шагом step */
static int32_t map_step(uint16_t adc, int32_t min, int32_t max, int32_t step)
{
    if (adc > 4095U) {
        adc = 4095U;
    }
    int32_t steps = (max - min) / step;                     /* число шагов */
    int32_t k = ((int32_t)adc * steps + 2047) / 4095;       /* с округлением */
    return min + k * step;
}

int16_t th_pot_to_target(uint16_t adc)
{
    return (int16_t)map_step(adc, TH_TARGET_MIN_dC, TH_TARGET_MAX_dC, TH_TARGET_STEP_dC);
}

int16_t th_pot_to_hyst(uint16_t adc)
{
    return (int16_t)map_step(adc, TH_HYST_MIN_dC, TH_HYST_MAX_dC, 1);
}

uint16_t th_pot_to_period(uint16_t adc)
{
    return (uint16_t)map_step(adc, TH_PERIOD_MIN_ms, TH_PERIOD_MAX_ms, TH_PERIOD_STEP_ms);
}

const char *th_mode_name(th_mode_t mode)
{
    static const char *const names[TH_MODE_COUNT] = { "AUTO", "CONT", "ECO", "SETUP", "OFF" };
    return (mode < TH_MODE_COUNT) ? names[mode] : "?";
}
