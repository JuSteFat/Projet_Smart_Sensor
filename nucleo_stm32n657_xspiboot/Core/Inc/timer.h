/**
 * @file    timer.h
 * @brief   Microsecond timing helpers based on the DWT cycle counter.
 *
 * @details On STM32 the millisecond tick is already provided by the HAL
 *          (SysTick), so only a microsecond counter is needed: the DWT
 *          CYCCNT runs at the core clock.
 */

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Enable the DWT cycle counter. Call once at startup, before the
 *        first use of timer_get_time_us().
 */
void timer_init(void);

/*!
 * @brief Get the elapsed time since timer_init() in microseconds.
 *
 * @return Elapsed time in us (wraps after ~43 s at 1 GHz).
 */
uint32_t timer_get_time_us(void);

/*!
 * @brief Blocking delay.
 * @param ms Delay in milliseconds.
 */
void delay_ms(uint32_t ms);

#if defined(__cplusplus)
}
#endif

#endif /* TIMER_H */
