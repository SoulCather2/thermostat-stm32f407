/**
 * @file    adc.c
 * @brief   ADC1 в режиме инжектированной группы с внешним запуском от TIM2 TRGO.
 *          Один канал — потенциометр (PC1, IN11).
 *
 *  ADCCLK = PCLK2 / 2 = 8 МГц. Время выборки 480 тактов + 12 тактов преобразования
 *  ≈ 61.5 мкс. Большое время выборки выбрано из-за высокого выходного сопротивления
 *  делителя потенциометра.
 */
#include "adc.h"
#include "board.h"

#define CH_POT    11U     /* PC1 = IN11 */

static volatile adc_sample_t s_sample;
static volatile bool         s_ready = false;

void adc_init(void)
{
    /* 1. Тактирование (GPIOC уже включён в board_init) */
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_ADC1EN);

    /* 2. PC1 — аналоговый режим (MODER = 11), без подтяжек */
    SET_BIT(GPIOC->MODER, GPIO_MODER_MODER1);
    CLEAR_BIT(GPIOC->PUPDR, GPIO_PUPDR_PUPD1);

    /* 3. Общий предделитель: ADCPRE = 00 -> PCLK2/2 = 8 МГц (<= 36 МГц) */
    CLEAR_BIT(ADC->CCR, ADC_CCR_ADCPRE);

    /* 4. CR1: 12 бит, прерывание по окончанию инжектированной группы */
    CLEAR_REG(ADC1->CR1);
    SET_BIT(ADC1->CR1, ADC_CR1_JEOCIE);

    /* 5. CR2: правое выравнивание, запуск инжектированной группы по переднему фронту TIM2 TRGO */
    CLEAR_REG(ADC1->CR2);
    MODIFY_REG(ADC1->CR2, ADC_CR2_JEXTEN, ADC_CR2_JEXTEN_0);                   /* 01: rising */
    MODIFY_REG(ADC1->CR2, ADC_CR2_JEXTSEL, 3U << ADC_CR2_JEXTSEL_Pos);          /* 0011: TIM2 TRGO */

    /* 6. Время выборки 480 тактов (111) для канала потенциометра */
    MODIFY_REG(ADC1->SMPR1, ADC_SMPR1_SMP11, 7U << ADC_SMPR1_SMP11_Pos);

    /* 7. Последовательность из одного преобразования: JL = 0, канал помещается в JSQ4.
     *    Результат — в JDR1. */
    ADC1->JSQR = (CH_POT << ADC_JSQR_JSQ4_Pos);

    /* 8. Включение АЦП */
    SET_BIT(ADC1->CR2, ADC_CR2_ADON);

    NVIC_SetPriority(ADC_IRQn, 1);
    NVIC_EnableIRQ(ADC_IRQn);
}

void ADC_IRQHandler(void)
{
    if (ADC1->SR & ADC_SR_JEOC) {
        CLEAR_BIT(ADC1->SR, ADC_SR_JEOC | ADC_SR_JSTRT);
        s_sample.pot_raw = (uint16_t)ADC1->JDR1;
        s_ready = true;
        strobe_toggle();                    /* каждый фронт на PE10 = одно измерение */
    }
}

bool adc_get_sample(adc_sample_t *out)
{
    bool ok = false;
    __disable_irq();
    if (s_ready) {
        out->pot_raw = s_sample.pot_raw;
        s_ready = false;
        ok = true;
    }
    __enable_irq();
    return ok;
}
