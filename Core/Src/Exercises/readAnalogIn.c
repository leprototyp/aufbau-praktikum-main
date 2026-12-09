#include "readAnalogIn.h"
#include "stm32f446xx.h"

void AnalogIn_Init(void)
{
    /* Enable GPIOA and ADC1 clocks */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    /* Configure PA0 as analog input */
    GPIOA->MODER |= (GPIO_MODER_MODE0_0 | GPIO_MODER_MODE0_1);
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPD0; /* no pull-up, no pull-down */

    /* ADC prescaler: PCLK2/4 for ADC clock */
    ADC->CCR &= ~ADC_CCR_ADCPRE;
    ADC->CCR |= ADC_CCR_ADCPRE_0;

    /* Configure ADC1 for single conversion on channel 0 */
    ADC1->CR1 = 0U;
    ADC1->CR2 = 0U;
    ADC1->SQR1 = 0U; /* one conversion in regular sequence */
    ADC1->SQR3 = 0U; /* first conversion is ADC channel 0 */
    ADC1->SMPR2 = ADC_SMPR2_SMP0_2; /* sample time 84 cycles for channel 0 */

    /* Power up ADC1 */
    ADC1->CR2 |= ADC_CR2_ADON;

    /* Wait a few CPU cycles for ADC to stabilize after power-up */
    volatile uint32_t delay = 0U;
    for (delay = 0U; delay < 100U; ++delay)
    {
        __NOP();
    }
}

uint16_t readAnalogInput(void)
{
    /* Start conversion by software trigger */
    ADC1->CR1 |= ADC_CR2_SWSTART;

    /* Wait until conversion completes */
    while ((ADC1->SR & ADC_SR_EOC) == 0U)
    {
    }

    /* Read converted value (clears EOC) */
    return (uint16_t)ADC->CDR;
}
