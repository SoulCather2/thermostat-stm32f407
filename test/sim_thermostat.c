/* Модель объекта «нагреватель + помещение» для проверки логики термостата на ПК.
 * Использует тот же thermostat.c, что и прошивка. Вывод — CSV в stdout:
 *   t_s,temp_dC,heater,mode
 * Сценарий: 0–120 с AUTO, 120–240 с ECO, 240–300 с CONT, 300–360 с OFF.
 * Сборка: gcc -ICore/Inc test/sim_thermostat.c Core/Src/thermostat.c -o sim */
#include <stdio.h>
#include "thermostat.h"

int main(void)
{
    th_params_t p = { .target_dC = 260, .hyst_dC = 10, .period_ms = 500 };
    double T = 230.0;            /* начальная температура 23.0 °C, в dC   */
    const double T_amb = 220.0;  /* окружающая среда 22.0 °C               */
    const double k_loss = 0.02;  /* теплопотери, 1/с                       */
    const double heat   = 4.0;   /* нагрев, dC/с при включённом нагревателе */
    bool h = false;

    printf("t_s,temp_dC,heater,mode\n");
    for (int i = 0; i <= 720; i++) {           /* шаг = period_ms = 0.5 с */
        double t = i * 0.5;
        th_mode_t m = (t < 120) ? TH_MODE_AUTO : (t < 240) ? TH_MODE_ECO
                    : (t < 300) ? TH_MODE_CONT : TH_MODE_OFF;
        h = th_update(m, &p, (int16_t)T, h);
        printf("%.1f,%.1f,%d,%s\n", t, T, h, th_mode_name(m));
        T += 0.5 * ((h ? heat : 0.0) - k_loss * (T - T_amb));
    }
    return 0;
}
