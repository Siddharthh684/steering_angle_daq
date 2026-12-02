
#include "ch32fun.h"
#include "clock.h"

void Clock_Init(void)
{
    /* 1. Switch SYSCLK back to HSI and turn OFF PLL */
    RCC->CFGR0 &= ~RCC_SW;
    while ((RCC->CFGR0 & RCC_SWS) != 0);

    RCC->CTLR &= ~RCC_PLLON;
    while (RCC->CTLR & RCC_PLLRDY);

    /* 2. Enable 8 MHz HSE crystal */
    RCC->CTLR |= RCC_HSEON;
    while (!(RCC->CTLR & RCC_HSERDY));

    /* 3. Configure PLL = HSE (8 MHz) x 9 = 72 MHz */
    RCC->CFGR0 &= ~RCC_PLLXTPRE;
    RCC->CFGR0 |= RCC_PLLSRC;
    RCC->CFGR0 &= ~(0xF << 18);
    RCC->CFGR0 |= (0x7 << 18);

    /* 4. Configure bus clocks */

    // AHB = 72 MHz
    RCC->CFGR0 &= ~RCC_HPRE;

    // APB1 = 36 MHz (72 MHz / 2)
    RCC->CFGR0 &= ~RCC_PPRE1;
    RCC->CFGR0 |= (4U << 8);

    // APB2 = 72 MHz
    RCC->CFGR0 &= ~RCC_PPRE2;

    /* 5. Enable PLL and switch SYSCLK to PLL */
    RCC->CTLR |= RCC_PLLON;
    while (!(RCC->CTLR & RCC_PLLRDY));

    RCC->CFGR0 &= ~RCC_SW;
    RCC->CFGR0 |= RCC_SW_PLL;
    while ((RCC->CFGR0 & RCC_SWS) != RCC_SWS_PLL);

    /* 6. Configure ADC prescaler = 6 */
    RCC->CFGR0 &= ~(3U << 14);
    RCC->CFGR0 |= (2U << 14);

    /* 7. Enable ADC1 and GPIOA clocks */
    RCC->APB2PCENR |= (1U << 9) | (1U << 2);
}
