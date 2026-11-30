/**
 * @file    main.c
 * @brief   Entry point of the smart sensor application for the
 *          NUCLEO-STM32N657X0-Q board.
 *
 * @details The image has no internal flash on the STM32N657: it runs from
 *          AXISRAM1_S (0x34000000) and is loaded over SWD WITHOUT a reset
 *          (a reset would wipe SRAM and run the bootrom instead of the
 *          application). Boot sequence, pattern copied from the STEdgeAI 4.0
 *          hello_world application:
 *            1. vector table redirect (VTOR -> g_pfnVectors at RAM origin)
 *               + clear of the NVIC enable/pending registers (IRQ 139 is
 *               enabled by default, LPTIM4 is pending when exiting bootrom)
 *            2. HAL init (SysTick ms tick)
 *            3. post-boot memory/cache init (MEMSYSCTL MSCR, AXISRAM3-6)
 *            4. ICache/DCache enable (code + data in AXISRAM1)
 *            5. system clock configuration (CPU 600 MHz / SYS 400 MHz /
 *               HCLK+PCLK 100 MHz, HSE 24 MHz with HSI 64 MHz fallback)
 *            6. board peripherals init (UART console, LEDs, button, SPI3,
 *               INT1)
 *            7. microsecond timer init (DWT)
 *            8. accelerometer init (FXLS8974 configuration sequence)
 *            9. optional AI model init (compilation switch APP_INFERENCE_MODE)
 *           10. infinite loop running the application state machine
 */

#include <string.h>
#include <stdio.h>

#include "main.h"
#include "system_clock_config.h"
#if APP_INFERENCE_MODE
#include "hw_init.h"
#endif

/*! Vector table base, defined by the startup file (startup_stm32n657xx.s,
    section .isr_vector, placed at the AXISRAM1_S origin by STM32N657xx.ld). */
extern uint32_t g_pfnVectors[];

/*! Implemented below (called by the assert_param macro, see hal_conf). */
void assert_failed(uint8_t *file, uint32_t line);

/*! Error handler, defined at the bottom of this file. */
void Error_Handler(void);

/*******************************************************************************
 * Post-boot initialisation (ST hello_world pattern)
 ******************************************************************************/

/**
  * @brief  Redirect the vector table to the SRAM copy and clear the NVIC
  *         state. Must be called BEFORE HAL_Init() (which starts the
  *         SysTick: from that moment on, any interrupt would be fetched
  *         from the old vector table address and hard fault).
  */
static void set_vector_table_addr(void)
{
    __disable_irq();
    SCB->VTOR = (uint32_t)g_pfnVectors;
    __DSB();
    /* IRQ 139 is enabled by default. */
    memset((uint32_t *)NVIC->ICER, 0xFF, sizeof(NVIC->ICER));
    /* LPTIM4 has a pending IRQ when exiting the bootrom. */
    memset((uint32_t *)NVIC->ICPR, 0xFF, sizeof(NVIC->ICPR));
    __enable_irq();
}

/**
  * @brief  Post-boot memory and cache controller initialisation.
  *         Enables the AXISRAM3-6 banks + CACHEAXIRAM, clears the SRAM
  *         shutdown bits and allows the I/D caches to be activated
  *         (the default value is 1, but the current boot sets it to 0).
  */
static void system_init_post(void)
{
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    __HAL_RCC_CRC_CLK_ENABLE();

    /* Enable NPU RAMs (4x448KB) + CACHEAXI (unused here, kept for parity
       with the ST boot sequence - harmless on this device). */
    RCC->MEMENR |= RCC_MEMENR_AXISRAM3EN | RCC_MEMENR_AXISRAM4EN |
                   RCC_MEMENR_AXISRAM5EN | RCC_MEMENR_AXISRAM6EN;
    RCC->MEMENR |= RCC_MEMENR_CACHEAXIRAMEN;

    RAMCFG_SRAM2_AXI->CR &= ~RAMCFG_CR_SRAMSD;
    RAMCFG_SRAM3_AXI->CR &= ~RAMCFG_CR_SRAMSD;
    RAMCFG_SRAM4_AXI->CR &= ~RAMCFG_CR_SRAMSD;
    RAMCFG_SRAM5_AXI->CR &= ~RAMCFG_CR_SRAMSD;
    RAMCFG_SRAM6_AXI->CR &= ~RAMCFG_CR_SRAMSD;

    /* Allow caches to be activated. */
    MEMSYSCTL->MSCR |= MEMSYSCTL_MSCR_DCACTIVE_Msk | MEMSYSCTL_MSCR_ICACTIVE_Msk;
}

/*******************************************************************************
 * Main
 ******************************************************************************/

int main(void)
{
    set_vector_table_addr();

    HAL_Init();

    system_init_post();

    /*
     * Caches: the application runs from AXISRAM1 (code) and stores its data
     * in AXISRAM1 (no DMA, single master) -> enabling the I/D caches is
     * safe and improves execution speed on the 1 GHz-class M55.
     */
    SCB_EnableICache();
    SCB_EnableDCache();

    /* Configure the system clock (HSE 24 MHz, HSI 64 MHz fallback). */
    SystemClock_Config();

    /* Clear SLEEPDEEP bit of Cortex System Control Register */
    CLEAR_BIT(SCB->SCR, SCB_SCR_SLEEPDEEP_Msk);

    board_init();
    timer_init();

    if (fxls8974_init() != HAL_OK)
    {
        printf("ERROR: FXLS8974 initialization failed.\r\n");
        Error_Handler();
    }

    /*
     * Initialize the STAI model when inference mode is enabled.
     * Weights are read from XSPI2 (programmed with STM32CubeProgrammer,
     * see Core/Src/model/stai_model.c). If initialization fails (e.g.
     * STEdgeAI files missing or XSPI2 not up), the application simply
     * runs in acquisition-only mode (no hang).
     */
#if APP_INFERENCE_MODE
    /*
     * Init matérielle du NPU (Hardware_Init du sujet, cf. hw_init.c).
     * Ordre imposé : NPU allumé, puis NOR en memory-mapped, puis pare-feux
     * RISAF en dernier (chaque mémoire doit être horlogée avant).
     */
    NPU_Config();
    int nor_ok = (XSPI_NOR_Config() == 0);
    RISAF_Config();

#if APP_DEBUG
    if (nor_ok)
    {
        /* Contrôle : début des poids, doit valoir f1 36 0f f1 */
        const volatile uint8_t *w = (const volatile uint8_t *)0x70380000U;
        printf("NOR @0x70380000: %02x %02x %02x %02x\r\n", w[0], w[1], w[2], w[3]);
    }
#endif

    if (nor_ok && (stai_model_init() == STAI_MODEL_OK))
    {
        app_init_model();
    }
#endif

#if APP_DEBUG
    printf("Starting state machine...\r\n");
#endif

    app_state_machine_t machine = { .current = APP_STATE_INIT };

    while (1)
    {
        app_run(&machine);
    }
}

/*******************************************************************************
 * Error handler / assert
 ******************************************************************************/

void Error_Handler(void)
{
    printf("ERROR: fatal initialization failure.\r\n");
    __disable_irq();
    for (;;)
    {
        __NOP();
    }
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
    printf("FAIL on file %s on line %lu\r\n",
           (const char *)file, (unsigned long)line);
    __disable_irq();
    for (;;)
    {
        __NOP();
    }
}
#endif /* USE_FULL_ASSERT */
