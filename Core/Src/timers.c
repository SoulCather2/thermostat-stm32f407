/**
 * @file    timers.c
 * @brief   TIM6 (базовый) — тик 1 мс; TIM2 (общего назначения) — триггер АЦП.
 */
#include "timers.h"
#include "board.h"

#define TIMCLK_HZ   16000000UL      /* HSI, APB1 без деления */

volatile uint32_t g_ms = 0;

/* ------------------------------------------------------------------ */
/* TIM6: 16 МГц / (PSC+1) = 1 МГц;  1 МГц / (ARR+1) = 1 кГц -> 1 мс     */
/* ------------------------------------------------------------------ */
void tim6_init_1ms(void)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM6EN);

    TIM6->PSC = (TIMCLK_HZ / 1000000UL) - 1U;   /* 15  */
    TIM6->ARR = 1000U - 1U;                     /* 999 */
    TIM6->EGR = TIM_EGR_UG;                     /* загрузить PSC/ARR в теневые регистры */
    TIM6->SR  = 0;                              /* UG выставил UIF — сбросить */
    SET_BIT(TIM6->DIER, TIM_DIER_UIE);
    SET_BIT(TIM6->CR1, TIM_CR1_CEN);

    NVIC_SetPriority(TIM6_DAC_IRQn, 2);
    NVIC_EnableIRQ(TIM6_DAC_IRQn);
}

void TIM6_DAC_IRQHandler(void)
{
    if (TIM6->SR & TIM_SR_UIF) {
        TIM6->SR = ~TIM_SR_UIF;                 /* rc_w0: запись 0 сбрасывает флаг */
        g_ms++;
        buttons_tick_1ms();
    }
}

/* ------------------------------------------------------------------ */
/* TIM2: 16 МГц / 16000 = 1 кГц (тик 1 мс), ARR = period_ms - 1.        */
/* MMS = 010 (Update): каждое переполнение выдаёт импульс TRGO,         */
/* который запускает инжектированную группу ADC1 (JEXTSEL = 0011).      */
/* Прерывание TIM2 не используется — запуск АЦП полностью аппаратный.   */
/* ------------------------------------------------------------------ */
void tim2_init_trigger(uint16_t period_ms)
{
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_TIM2EN);

    TIM2->PSC = (TIMCLK_HZ / 1000UL) - 1U;      /* 15999 */
    TIM2->ARR = (uint32_t)period_ms - 1U;
    SET_BIT(TIM2->CR1, TIM_CR1_ARPE);           /* буферизация ARR — безопасная смена периода */
    MODIFY_REG(TIM2->CR2, TIM_CR2_MMS, TIM_CR2_MMS_1);   /* MMS = 010: TRGO = Update */
    TIM2->EGR = TIM_EGR_UG;                     /* применить PSC; заодно — первое измерение */
    TIM2->SR  = 0;
    SET_BIT(TIM2->CR1, TIM_CR1_CEN);
}

void tim2_set_period(uint16_t period_ms)
{
    if ((TIM2->ARR + 1U) == period_ms) {
        return;
    }
    TIM2->ARR = (uint32_t)period_ms - 1U;
    TIM2->EGR = TIM_EGR_UG;     /* перезапуск счёта: новый период сразу, без ожидания старого */
}
