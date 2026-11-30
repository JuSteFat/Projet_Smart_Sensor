/**
 * @file    system_clock_config.h
 * @brief   NUCLEO-STM32N657X0-Q clock tree configuration.
 *
 * @details The STM32N657 has no single SYSCLK: there are four clock domains
 *          (CPUCLK/SYSA, SYSCLK/SYSB, SYSC, SYSD) fed by up to four PLLs
 *          through the ICx switchers. Target configuration (no overdrive,
 *          i.e. without the TPS62864 VDDCORE boost that the NUCLEO board
 *          provides over I2C - infrastructure not present in this build):
 *
 *            CPUCLK = 600 MHz  (IC1 = PLL2 / 1)
 *            SYSCLK = 400 MHz  (IC2 = PLL1 / 2)
 *            HCLK   = 100 MHz  (SYSCLK / 4)
 *            PCLKx  = 100 MHz  (HCLK / 1)
 *
 *          Two runtime variants are tried in order:
 *            A) HSE 24 MHz board crystal (ST board DB: RCC.HSE_VALUE=24000000)
 *               PLL1 = HSE/3 * 100 = 800 MHz
 *               PLL2 = HSE/4 * 100 = 600 MHz
 *            B) HSI 64 MHz (exact ST no-overdrive configuration)
 *               PLL1 = HSI/2 * 25 = 800 MHz
 *               PLL2 = HSI/8 * 75 = 600 MHz
 *          If the HSE variant fails to start (HAL_RCC_OscConfig != HAL_OK),
 *          the HSI variant is used automatically.
 */

#ifndef SYSTEM_CLOCK_CONFIG_H
#define SYSTEM_CLOCK_CONFIG_H

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Configure the N6 clock tree (HSE 24 MHz, fallback HSI 64 MHz).
 *        Prints the resulting clock frequencies on the console.
 */
void SystemClock_Config(void);

#if defined(__cplusplus)
}
#endif

#endif /* SYSTEM_CLOCK_CONFIG_H */
