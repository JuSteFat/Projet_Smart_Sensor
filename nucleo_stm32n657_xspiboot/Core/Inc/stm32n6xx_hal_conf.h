/**
  ******************************************************************************
  * @file    stm32n6xx_hal_conf.h
  * @brief   HAL configuration file for the smart sensor application
  *          (NUCLEO-STM32N657X0-Q, make + arm-none-eabi build).
  *
  * @details Trimmed copy of the STEdgeAI 4.0 hello_world configuration:
  *          only the modules actually used by the application are enabled
  *          (Cortex, GPIO, RCC, SPI, UART, DMA).
  *          Ajoutés pour l'inférence NPU (cf. Core/Src/hw_init.c) :
  *          CACHEAXI (cache du NPU), XSPI + PWR (NOR externe en
  *          memory-mapped, VDDIO3), RIF (droits d'accès du NPU).
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef STM32N6xx_HAL_CONF_H
#define STM32N6xx_HAL_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/

/* ########################## Module Selection ############################## */
/**
  * @brief This is the list of modules to be used in the HAL driver
  */
#define HAL_MODULE_ENABLED
//#define HAL_ADC_MODULE_ENABLED
//#define HAL_BSEC_MODULE_ENABLED
#define HAL_CACHEAXI_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
//#define HAL_CRC_MODULE_ENABLED
//#define HAL_CRYP_MODULE_ENABLED
//#define HAL_CSI_MODULE_ENABLED
//#define HAL_DCMI_MODULE_ENABLED
//#define HAL_DCMIPP_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED
//#define HAL_DMA2D_MODULE_ENABLED
//#define HAL_DTS_MODULE_ENABLED
//#define HAL_ETH_MODULE_ENABLED
//#define HAL_EXTI_MODULE_ENABLED
//#define HAL_FDCAN_MODULE_ENABLED
//#define HAL_GFXMMU_MODULE_ENABLED
//#define HAL_GFXTIM_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
//#define HAL_HASH_MODULE_ENABLED
//#define HAL_HCD_MODULE_ENABLED
//#define HAL_I2C_MODULE_ENABLED
//#define HAL_I3C_MODULE_ENABLED
//#define HAL_ICACHE_MODULE_ENABLED
//#define HAL_IRDA_MODULE_ENABLED
//#define HAL_IWDG_MODULE_ENABLED
//#define HAL_JPEG_MODULE_ENABLED
//#define HAL_LPTIM_MODULE_ENABLED
//#define HAL_LTDC_MODULE_ENABLED
//#define HAL_MCE_MODULE_ENABLED
//#define HAL_MDF_MODULE_ENABLED
//#define HAL_MMC_MODULE_ENABLED
//#define HAL_NAND_MODULE_ENABLED
//#define HAL_NOR_MODULE_ENABLED
//#define HAL_PCD_MODULE_ENABLED
//#define HAL_PKA_MODULE_ENABLED
//#define HAL_PSSI_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED   /* VDDIO3 1.8 V de la NOR (BSP XSPI) */
//#define HAL_RAMCFG_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED
#define HAL_RIF_MODULE_ENABLED   /* droits d'accès du NPU (RIMC/RISC/RISAF) */
//#define HAL_RNG_MODULE_ENABLED
//#define HAL_RTC_MODULE_ENABLED
//#define HAL_SAI_MODULE_ENABLED
//#define HAL_SD_MODULE_ENABLED
//#define HAL_SDRAM_MODULE_ENABLED
//#define HAL_SMARTCARD_MODULE_ENABLED
//#define HAL_SMBUS_MODULE_ENABLED
//#define HAL_SPDIFRX_MODULE_ENABLED
#define HAL_SPI_MODULE_ENABLED
//#define HAL_SRAM_MODULE_ENABLED
//#define HAL_TIM_MODULE_ENABLED
#define HAL_UART_MODULE_ENABLED
//#define HAL_USART_MODULE_ENABLED
//#define HAL_WWDG_MODULE_ENABLED
#define HAL_XSPI_MODULE_ENABLED  /* NOR externe XSPI2 en memory-mapped */

/* ########################## Oscillator Values adaptation #################### */
/**
  * @brief  HSE value. The NUCLEO-STM32N657X0-Q board uses a 24 MHz
  *         crystal (ST board database: RCC.HSE_VALUE=24000000).
  *         Can be overridden on the command line with -DHSE_VALUE=...
  */
#if !defined(HSE_VALUE)
#define HSE_VALUE            24000000UL /*!< Value of the High-Speed External oscillator in Hz */
#endif /* HSE_VALUE */

#if !defined(HSE_STARTUP_TIMEOUT)
#define HSE_STARTUP_TIMEOUT  100UL   /*!< Time out for HSE start up, in ms */
#endif /* HSE_STARTUP_TIMEOUT */

/**
  * @brief  External Low Speed oscillator (LSE) value.
  */
#if !defined(LSE_VALUE)
#define LSE_VALUE            32768UL   /*!< Value of the External oscillator in Hz */
#endif /* LSE_VALUE */

#if !defined(LSE_STARTUP_TIMEOUT)
#define LSE_STARTUP_TIMEOUT  5000UL    /*!< Time out for LSE start up, in ms */
#endif /* LSE_STARTUP_TIMEOUT */

#if !defined(HSI_VALUE)
#define HSI_VALUE            64000000UL /*!< Value of the High-Speed Internal oscillator in Hz */
#endif /* HSI_VALUE */

#if !defined(HSI12_VALUE)
#define HSI12_VALUE          12000000UL /*!< Value of the High-Speed Internal 12 MHz oscillator in Hz */
#endif /* HSI12_VALUE */

#if !defined(MSI_VALUE)
#define MSI_VALUE            4000000UL /*!< Value of the Internal oscillator in Hz */
#endif /* MSI_VALUE */

#if !defined(LSI_VALUE)
#define LSI_VALUE            32000UL    /*!< LSI Typical Value in Hz */
#endif /* LSI_VALUE */

/**
  * @brief  VDD voltage (mV), used by the PWR thresholds in the RCC HAL.
  */
#define VDD_VALUE            3300UL /*!< Value of VDD in mv */

/* ################## SPI configuration parameters ######################### */
/* #define USE_SPI_CRC   1U */

/* ########################## Assert selection ############################## */
/*
 * If defined, assert_param() checks the validity of the parameters.
 * The user must implement assert_failed() (done in main.c).
 */
#define USE_FULL_ASSERT

/* Includes ------------------------------------------------------------------*/
#ifdef HAL_RCC_MODULE_ENABLED
#include "stm32n6xx_hal_rcc.h"
#endif /* HAL_RCC_MODULE_ENABLED */

#ifdef HAL_GPIO_MODULE_ENABLED
#include "stm32n6xx_hal_gpio.h"
#endif /* HAL_GPIO_MODULE_ENABLED */

#ifdef HAL_CORTEX_MODULE_ENABLED
#include "stm32n6xx_hal_cortex.h"
#endif /* HAL_CORTEX_MODULE_ENABLED */

#ifdef HAL_DMA_MODULE_ENABLED
#include "stm32n6xx_hal_dma.h"
#endif /* HAL_DMA_MODULE_ENABLED */

#ifdef HAL_SPI_MODULE_ENABLED
#include "stm32n6xx_hal_spi.h"
#endif /* HAL_SPI_MODULE_ENABLED */

#ifdef HAL_UART_MODULE_ENABLED
#include "stm32n6xx_hal_uart.h"
#endif /* HAL_UART_MODULE_ENABLED */

/* Cache AXI du NPU (utilisé par le runtime Neural-ART, npu_cache.c) */
#ifdef HAL_CACHEAXI_MODULE_ENABLED
#include "stm32n6xx_hal_cacheaxi.h"
#endif /* HAL_CACHEAXI_MODULE_ENABLED */

/* Alimentation VDDIO3 de la NOR (utilisé par le BSP XSPI de la Nucleo) */
#ifdef HAL_PWR_MODULE_ENABLED
#include "stm32n6xx_hal_pwr.h"
#endif /* HAL_PWR_MODULE_ENABLED */

/* Droits d'accès RIF du NPU et des mémoires (Core/Src/hw_init.c) */
#ifdef HAL_RIF_MODULE_ENABLED
#include "stm32n6xx_hal_rif.h"
#endif /* HAL_RIF_MODULE_ENABLED */

/* Contrôleur de la NOR externe (BSP stm32n6xx_nucleo_xspi.c) */
#ifdef HAL_XSPI_MODULE_ENABLED
#include "stm32n6xx_hal_xspi.h"
#endif /* HAL_XSPI_MODULE_ENABLED */

/* Exported macros -----------------------------------------------------------*/
#ifdef  USE_FULL_ASSERT
/**
  * @brief  The assert_param macro is used for function's parameters check.
  * @param  expr: If expr is false, it calls assert_failed function
  *         which reports the name of the source file and the source
  *         line number of the call that failed.
  *         If expr is true, it returns no value.
  * @retval None
  */
#define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
/* Exported functions ------------------------------------------------------- */
void assert_failed(uint8_t *file, uint32_t line);
#else
#define assert_param(expr) ((void)0U)
#endif /* USE_FULL_ASSERT */

/**
  * @brief  Tick interrupt priority. Lowest by default.
  */
#define  TICK_INT_PRIORITY          ((1UL<<__NVIC_PRIO_BITS) - 1UL)

/* Register callbacks (disabled: polling mode only) */
#define  USE_HAL_SPI_REGISTER_CALLBACKS       0U
#define  USE_HAL_UART_REGISTER_CALLBACKS      0U

/* Private macro ------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* STM32N6xx_HAL_CONF_H */
