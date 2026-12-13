/**
 * @file    timers.h
 * @brief   TIM6 — системная база времени 1 мс; TIM2 — период измерений,
 *          запускает АЦП аппаратно через TRGO.
 *
 *  Тактирование: HSI 16 МГц, APB1 = 16 МГц -> TIMxCLK = 16 МГц.
 */
#ifndef TIMERS_H
#define TIMERS_H

#include <stdint.h>

extern volatile uint32_t g_ms;          /* миллисекунды с момента старта */

void tim6_init_1ms(void);
void tim2_init_trigger(uint16_t period_ms);
/** Изменить период измерений «на лету» (ARR буферизован, применится на следующем UEV) */
void tim2_set_period(uint16_t period_ms);

#endif /* TIMERS_H */
