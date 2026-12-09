/**
  ******************************************************************************
  * @file    system_clock_config.c
  * @brief   NUCLEO-STM32N657X0-Q clock tree configuration.
  *
  * @details Pattern copied from the STEdgeAI 4.0 hello_world application
  *          (SystemClock_Config_HSI_no_overdrive), adapted to the board
  *          HSE 24 MHz crystal with an HSI 64 MHz runtime fallback.
  *
  *          Resulting frequencies (no-overdrive mode):
  *            CPUCLK = 600 MHz (IC1 = PLL2/1)
  *            SYSCLK = 400 MHz (IC2 = PLL1/2)
  *            HCLK   = 100 MHz (SYSCLK/4)
  *            PCLKx  = 100 MHz (HCLK/1)
  *
  *          The HAL requires IC2, IC6 and IC11 to be configured whenever
  *          SYSCLKSource = RCC_SYSCLKSOURCE_IC2_IC6_IC11, even though only
  *          IC2 is used for the SYSCLK here (IC6/IC11 feed the NPU and the
  *          AXISRAM3-6 banks, unused by this application but mandatory for
  *          the switcher enable sequence in HAL_RCC_ClockConfig()).
  *
  *          WARNING (ST): do not use PCLK dividers != 1, it leads to
  *          unstable behaviour on this family.
  ******************************************************************************
  */

#include <stdio.h>

#include "main.h"
#include "system_clock_config.h"

/* PLL1: 800 MHz - feeds IC2 (SYSCLK/2 -> 400 MHz), IC6 and IC11 (redundant) */
/* PLL2: 600 MHz - feeds IC1 (CPUCLK/1 -> 600 MHz)                           */

__attribute__((unused)) static HAL_StatusTypeDef clock_osc_config_hse(RCC_OscInitTypeDef *osc)
{
  /*
   * Variant A : HSE 24 MHz (board crystal, see stm32n6xx_hal_conf.h).
   *   fPLL_IN = HSE / PLLM : 24 / 3 = 8 MHz (PLL1), 24 / 4 = 6 MHz (PLL2),
   *   both inside the 5-64 MHz input range.
   *   fVCO    = fPLL_IN * PLLN : 8 * 100 = 800 MHz, 6 * 100 = 600 MHz,
   *   both are ST-proven operating points (hello_world configs).
   */
  osc->OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI;
  osc->HSEState       = RCC_HSE_ON;
  osc->HSIState       = RCC_HSI_ON;
  osc->HSIDiv         = RCC_HSI_DIV1;
  osc->HSICalibrationValue = 0;

  osc->PLL1.PLLState      = RCC_PLL_ON;
  osc->PLL1.PLLSource     = RCC_PLLSOURCE_HSE;
  osc->PLL1.PLLM          = 3;   /* 24 MHz / 3  = 8 MHz  */
  osc->PLL1.PLLN          = 100; /* 8 MHz  * 100 = 800 MHz (VCO) */
  osc->PLL1.PLLP1         = 1;
  osc->PLL1.PLLP2         = 1;
  osc->PLL1.PLLFractional = 0;

  osc->PLL2.PLLState      = RCC_PLL_ON;
  osc->PLL2.PLLSource     = RCC_PLLSOURCE_HSE;
  osc->PLL2.PLLM          = 4;   /* 24 MHz / 4  = 6 MHz  */
  osc->PLL2.PLLN          = 100; /* 6 MHz  * 100 = 600 MHz (VCO) */
  osc->PLL2.PLLP1         = 1;
  osc->PLL2.PLLP2         = 1;
  osc->PLL2.PLLFractional = 0;

  osc->PLL3.PLLState = RCC_PLL_OFF;
  osc->PLL4.PLLState = RCC_PLL_OFF;

  return HAL_RCC_OscConfig(osc);
}

static HAL_StatusTypeDef clock_osc_config_hsi(RCC_OscInitTypeDef *osc)
{
  /*
   * Variant B (fallback) : HSI 64 MHz - exact ST no-overdrive configuration
   *   fPLL_IN = HSI / PLLM : 64 / 2 = 32 MHz (PLL1), 64 / 8 = 8 MHz (PLL2).
   */
  osc->OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI;
  osc->HSEState       = RCC_HSE_OFF;
  osc->HSIState       = RCC_HSI_ON;
  osc->HSIDiv         = RCC_HSI_DIV1;
  osc->HSICalibrationValue = 0;

  osc->PLL1.PLLState      = RCC_PLL_ON;
  osc->PLL1.PLLSource     = RCC_PLLSOURCE_HSI;
  osc->PLL1.PLLM          = 2;   /* 64 MHz / 2  = 32 MHz */
  osc->PLL1.PLLN          = 25;  /* 32 MHz * 25  = 800 MHz (VCO) */
  osc->PLL1.PLLP1         = 1;
  osc->PLL1.PLLP2         = 1;
  osc->PLL1.PLLFractional = 0;

  osc->PLL2.PLLState      = RCC_PLL_ON;
  osc->PLL2.PLLSource     = RCC_PLLSOURCE_HSI;
  osc->PLL2.PLLM          = 8;   /* 64 MHz / 8  = 8 MHz  */
  osc->PLL2.PLLN          = 75;  /* 8 MHz  * 75  = 600 MHz (VCO) */
  osc->PLL2.PLLP1         = 1;
  osc->PLL2.PLLP2         = 1;
  osc->PLL2.PLLFractional = 0;

  osc->PLL3.PLLState = RCC_PLL_OFF;
  osc->PLL4.PLLState = RCC_PLL_OFF;

  return HAL_RCC_OscConfig(osc);
}

static HAL_StatusTypeDef clock_clk_config(RCC_ClkInitTypeDef *clk)
{
  /*
   * CPUCLK = IC1 = PLL2 / 1 = 600 MHz
   * SYSCLK = IC2 = PLL1 / 2 = 400 MHz
   * IC6    = PLL1 / 1 = 800 MHz (NPU, unused here)
   * IC11   = PLL1 / 1 = 800 MHz (AXISRAM3-6, unused here)
   * HCLK   = SYSCLK / 4 = 100 MHz
   * PCLKx  = HCLK / 1   = 100 MHz
   */
  clk->ClockType = (RCC_CLOCKTYPE_CPUCLK | RCC_CLOCKTYPE_SYSCLK |
                    RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 |
                    RCC_CLOCKTYPE_PCLK2 | RCC_CLOCKTYPE_PCLK4 |
                    RCC_CLOCKTYPE_PCLK5);

  clk->IC1Selection.ClockSelection = RCC_ICCLKSOURCE_PLL2;
  clk->IC1Selection.ClockDivider   = 1;

  clk->IC2Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  clk->IC2Selection.ClockDivider   = 2;

  clk->IC6Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  clk->IC6Selection.ClockDivider   = 1;

  clk->IC11Selection.ClockSelection = RCC_ICCLKSOURCE_PLL1;
  clk->IC11Selection.ClockDivider   = 1;

  clk->CPUCLKSource   = RCC_CPUCLKSOURCE_IC1;
  clk->SYSCLKSource   = RCC_SYSCLKSOURCE_IC2_IC6_IC11; /* == IC2 */
  clk->AHBCLKDivider  = RCC_HCLK_DIV4;
  clk->APB1CLKDivider = RCC_APB1_DIV1;
  clk->APB2CLKDivider = RCC_APB2_DIV1;
  clk->APB4CLKDivider = RCC_APB4_DIV1;
  clk->APB5CLKDivider = RCC_APB5_DIV1;

  return HAL_RCC_ClockConfig(clk);
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef osc = {0};
  RCC_ClkInitTypeDef clk = {0};

  /*
   * Configuration HSI 64 MHz, identique à SystemClock_Config_HSI_no_overdrive
   * de l'exemple ST hello_world (STEdgeAI 3.0).
   *
   * La variante HSE (clock_osc_config_hse) n'est plus utilisée : sur la
   * NUCLEO-N657X0-Q, le HSE 24 MHz est un oscillateur externe
   * (fichier carte CubeMX : « HSE-External-Oscillator »), pas un quartz ;
   * le démarrer en mode quartz (RCC_HSE_ON) figeait la carte dans
   * SystemClock_Config(), débogueur compris.
   *
   * Boot NOR : la BootROM (et donc le FSBL) laisse le CPU et le bus système
   * sur IC1/IC2, alimentés par les PLL. HAL_RCC_OscConfig() refuse de
   * reconfigurer une PLL en service et renvoie HAL_ERROR : la carte restait
   * alors bloquée ci-dessous, avant toute initialisation de la console.
   * En mode dev (app chargée par GDB), le CPU tourne déjà sur HSI et le
   * problème n'apparaît pas. On repasse donc d'abord sur HSI, comme le FSBL
   * de l'exemple ST SNS (STEdgeAI 3.0, FSBL/Src/main.c).
   */
  HAL_RCC_GetClockConfig(&clk);
  if ((clk.CPUCLKSource == RCC_CPUCLKSOURCE_IC1) ||
      (clk.SYSCLKSource == RCC_SYSCLKSOURCE_IC2_IC6_IC11))
  {
    clk.ClockType    = (RCC_CLOCKTYPE_CPUCLK | RCC_CLOCKTYPE_SYSCLK);
    clk.CPUCLKSource = RCC_CPUCLKSOURCE_HSI;
    clk.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
    if (HAL_RCC_ClockConfig(&clk) != HAL_OK)
    {
      for (;;)
      {
        __NOP();
      }
    }
  }
  clk = (RCC_ClkInitTypeDef){0};

  if ((clock_osc_config_hsi(&osc) != HAL_OK) || (clock_clk_config(&clk) != HAL_OK))
  {
    for (;;)
    {
      __NOP();
    }
  }
}
