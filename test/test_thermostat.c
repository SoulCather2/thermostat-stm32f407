/* Модульные тесты логики термостата (запуск на ПК: make test) */
#include <stdio.h>
#include "thermostat.h"

static int fails = 0, total = 0;
#define CHECK(cond) do { total++; if (!(cond)) { fails++; \
    printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static void test_auto_hysteresis(void)
{
    th_params_t p = { .target_dC = 250, .hyst_dC = 10, .period_ms = 500 };
    /* пороги: ON <= 24.5, OFF >= 25.5 */
    CHECK(th_on_threshold(TH_MODE_AUTO, &p) == 245);
    CHECK(th_off_threshold(TH_MODE_AUTO, &p) == 255);

    bool h = false;
    h = th_update(TH_MODE_AUTO, &p, 250, h); CHECK(h == false);  /* в петле, был OFF */
    h = th_update(TH_MODE_AUTO, &p, 245, h); CHECK(h == true);   /* нижний порог     */
    h = th_update(TH_MODE_AUTO, &p, 252, h); CHECK(h == true);   /* в петле, держим  */
    h = th_update(TH_MODE_AUTO, &p, 255, h); CHECK(h == false);  /* верхний порог    */
    h = th_update(TH_MODE_AUTO, &p, 248, h); CHECK(h == false);  /* в петле, держим  */
}

static void test_eco(void)
{
    th_params_t p = { .target_dC = 250, .hyst_dC = 10, .period_ms = 500 };
    /* ECO: ON <= 24.5 - 2.0 = 22.5, OFF >= 25.0 */
    bool h = false;
    h = th_update(TH_MODE_ECO, &p, 240, h); CHECK(h == false);   /* в AUTO уже грело бы */
    h = th_update(TH_MODE_ECO, &p, 225, h); CHECK(h == true);
    h = th_update(TH_MODE_ECO, &p, 249, h); CHECK(h == true);
    h = th_update(TH_MODE_ECO, &p, 250, h); CHECK(h == false);
}

static void test_cont_off_fault(void)
{
    th_params_t p = TH_DEFAULT_PARAMS;
    CHECK(th_update(TH_MODE_CONT, &p, 400, false) == true);
    CHECK(th_update(TH_MODE_OFF,  &p, 100, true)  == false);
    /* авария датчика: нагрев выключен даже в CONT */
    CHECK(th_sensor_fault(0));
    CHECK(th_sensor_fault(1500));
    CHECK(!th_sensor_fault(230));
    CHECK(th_update(TH_MODE_CONT, &p, 0, true)    == false);
    CHECK(th_update(TH_MODE_AUTO, &p, 1500, true) == false);
}

static void test_odd_hysteresis(void)
{
    th_params_t p = { .target_dC = 250, .hyst_dC = 7, .period_ms = 500 };
    int w = th_off_threshold(TH_MODE_AUTO, &p) - th_on_threshold(TH_MODE_AUTO, &p);
    CHECK(w == 7);
}

static void test_pot_mapping(void)
{
    CHECK(th_pot_to_target(0)    == TH_TARGET_MIN_dC);
    CHECK(th_pot_to_target(4095) == TH_TARGET_MAX_dC);
    CHECK(th_pot_to_target(2048) == 250);
    CHECK(th_pot_to_target(1000) % TH_TARGET_STEP_dC == 0);
    CHECK(th_pot_to_hyst(0)      == TH_HYST_MIN_dC);
    CHECK(th_pot_to_hyst(4095)   == TH_HYST_MAX_dC);
    CHECK(th_pot_to_period(0)    == TH_PERIOD_MIN_ms);
    CHECK(th_pot_to_period(4095) == TH_PERIOD_MAX_ms);
    CHECK(th_pot_to_period(3000) % TH_PERIOD_STEP_ms == 0);
    CHECK(th_pot_to_period(65535) == TH_PERIOD_MAX_ms);   /* защита от выхода за 12 бит */
}

int main(void)
{
    test_auto_hysteresis();
    test_eco();
    test_cont_off_fault();
    test_odd_hysteresis();
    test_pot_mapping();
    printf("%d/%d checks passed\n", total - fails, total);
    return fails ? 1 : 0;
}
