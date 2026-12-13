/**
 * @file    adc.h
 * @brief   ADC1: инжектированная группа из одного канала (потенциометр, PC0),
 *          запуск от TIM2 TRGO. Датчик температуры — DHT11, см. dht11.h.
 */
#ifndef ADC_H
#define ADC_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint16_t pot_raw;
} adc_sample_t;

void adc_init(void);
/** true — пришёл новый отсчёт (флаг сбрасывается) */
bool adc_get_sample(adc_sample_t *out);

#endif /* ADC_H */
