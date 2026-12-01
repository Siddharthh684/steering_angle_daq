
#include "ch32fun.h"
#include "adc.h"

void ADC_Init(void)
{
    /* Enable GPIOA and ADC1 clocks */
    RCC->APB2PCENR |= (1U << 2) | (1U << 9);

    /* Configure PA0 as analog input */
    GPIOA->CFGLR &= ~(0xFU << 0);

    /* Configure ADC for single-channel, single-conversion mode */
    ADC1->CTLR1 = 0;

    /* Select channel 0 as the first regular conversion */
    ADC1->RSQR1 = 0;
    ADC1->RSQR2 = 0;
    ADC1->RSQR3 = 0;

    /* Set channel 0 sampling time to 241 ADC cycles */
    ADC1->SAMPTR2 &= ~(0x7U << 0);
    ADC1->SAMPTR2 |=  (0x7U << 0);

    /*
       Select software trigger for regular conversion.
       EXTSEL = 111 (software start)
       EXTTRIG = 1 (enable external/software trigger)
    */
    ADC1->CTLR2 &= ~((1U << 1) | (1U << 11) |
                     (7U << 17) | (1U << 20));

    ADC1->CTLR2 |= (7U << 17) | (1U << 20);

    /* Turn ON ADC */
    ADC1->CTLR2 |= (1U << 0);

    /* Allow ADC to stabilize */
    for (volatile uint32_t i = 0; i < 10000; i++)
    {
        __asm volatile ("nop");
    }

    /* Reset ADC calibration */
    ADC1->CTLR2 |= (1U << 3);

    while (ADC1->CTLR2 & (1U << 3));

    /* Start ADC calibration */
    ADC1->CTLR2 |= (1U << 2);

    while (ADC1->CTLR2 & (1U << 2));
}

uint16_t ADC_Read(void)
{
    /* Start conversion */
    ADC1->CTLR2 |= (1U << 22);

    /* Wait until conversion is complete (EOC flag) */
    while (!(ADC1->STATR & (1U << 1)));

    /* Read and return the 12-bit result */
    return (uint16_t)(ADC1->RDATAR & 0x0FFFU);
}
