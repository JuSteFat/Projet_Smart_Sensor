/**
 * @file    timer.c
 * @brief   Microsecond timing helpers based on the DWT cycle counter.
 */

#include "timer.h"
#include "stm32n6xx.h"

void timer_init(void)
{
    /* Enable the trace unit, reset and start the DWT cycle counter. */
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0U;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

uint32_t timer_get_time_us(void)
{
    /* CYCCNT runs at SystemCoreClock. */
    return (uint32_t)(((uint64_t)DWT->CYCCNT * 1000000ULL) / (uint64_t)SystemCoreClock);
}

void delay_ms(uint32_t ms)
{
    uint32_t start = timer_get_time_us();

    while (timer_get_time_us() < (uint32_t)(start + (ms * 1000U)))
    {
        __NOP();
    }
}
