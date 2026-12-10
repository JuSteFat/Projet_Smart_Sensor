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
#include "boot_led.h"
#include "system_clock_config.h"
#if APP_INFERENCE_MODE
#include "hw_init.h"
#include "wiring_probe.h"

/* Détection automatique du câblage (wiring_probe.c) : désactivée, le
 * câblage par défaut de board.h répond. Mettre à 1 pour la relancer. */
#ifndef WIRING_PROBE_ENABLE
#define WIRING_PROBE_ENABLE 0
#endif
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

    /* Repères de boot (cf. boot_led.h) : LD2 seule = app démarrée. */
    boot_led_init();
    boot_led_on(BOOT_LED2);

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
    boot_led_on(BOOT_LED3);   /* repère : horloges OK */

    /* Clear SLEEPDEEP bit of Cortex System Control Register */
    CLEAR_BIT(SCB->SCR, SCB_SCR_SLEEPDEEP_Msk);

    board_init();
    timer_init();
    boot_led_off(BOOT_LED2);  /* repère : board_init() OK */
#if APP_DEBUG
    /* Niveaux bruts au repos : bouton (PC13) et data-ready du capteur (PC3). */
    printf("GPIO: BTN(PC13)=%d INT1(PC3)=%d\r\n",
           (int)HAL_GPIO_ReadPin(BUTTON_GPIO, BUTTON_PIN),
           (int)HAL_GPIO_ReadPin(ACCEL_INT1_GPIO, ACCEL_INT1_PIN));
#endif

#if APP_DEBUG
    printf("\r\nApp started\r\n");
    printf("CLOCK: CPUCLK = %lu Hz, SYSCLK = %lu Hz, HCLK = %lu Hz\r\n",
           (unsigned long)HAL_RCC_GetCpuClockFreq(),
           (unsigned long)HAL_RCC_GetSysClockFreq(),
           (unsigned long)HAL_RCC_GetHCLKFreq());
#endif

    /* Détection automatique du câblage de la souris (wiring_probe.c) :
     * trouve quelle broche de CN3 porte SCK / MISO / MOSI / CS / INT. */
#if WIRING_PROBE_ENABLE
    (void)wiring_probe_run();
    wiring_probe_int1_before();
#endif

    if (fxls8974_init() != HAL_OK)
    {
        printf("ERROR: FXLS8974 initialization failed.\r\n");
        Error_Handler();
    }
#if WIRING_PROBE_ENABLE
    wiring_probe_int1_after();
#endif

#if APP_DEBUG
    /* Test du capteur : 20 mesures brutes sur 4 s (bouger la souris). */
    printf("TEST CAPTEUR : bouge la souris pendant 4 s\r\n");
    for (int i = 0; i < 20; i++)
    {
        int16_t tx_ = 0, ty_ = 0;
        (void)fxls8974_read_accel(&tx_, &ty_);
        printf("  mesure %2d : x=%6d  y=%6d\r\n", i, (int)tx_, (int)ty_);
        delay_ms(200U);
    }

    /* Test des LED de la souris (rangée LED de la nappe : PF5 rouge,
     * PF6 vert, PA2 bleu, actives à l'état bas). */
    static const struct { GPIO_TypeDef *port; uint16_t pin; const char *nom; } k_leds[3] =
    {
        { LED_RED_GPIO,   LED_RED_PIN,   "ROUGE" },
        { LED_GREEN_GPIO, LED_GREEN_PIN, "VERTE" },
        { LED_BLUE_GPIO,  LED_BLUE_PIN,  "BLEUE" },
    };
    for (int i = 0; i < 3; i++)
    {
        LED_OFF(LED_RED_GPIO, LED_RED_PIN);
        LED_OFF(LED_GREEN_GPIO, LED_GREEN_PIN);
        LED_OFF(LED_BLUE_GPIO, LED_BLUE_PIN);
        LED_ON(k_leds[i].port, k_leds[i].pin);
        printf("TEST LED souris : %s\r\n", k_leds[i].nom);
        delay_ms(1000U);
    }
    LED_OFF(LED_BLUE_GPIO, LED_BLUE_PIN);
#endif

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
#if APP_DEBUG
    printf("NPU_Config OK\r\n");
#endif
    int nor_ok = (XSPI_NOR_Config() == 0);
    RISAF_Config();

#if APP_DEBUG
    if (nor_ok)
    {
        /* Contrôle : début des poids, comparé par tools/console.py aux 4 premiers
         * octets de deployment/network_data.xSPI2.bin (dépend du modèle). */
        const volatile uint8_t *w = (const volatile uint8_t *)0x70380000U;
        printf("NOR @0x70380000: %02x %02x %02x %02x\r\n", w[0], w[1], w[2], w[3]);
    }
#endif

    if (nor_ok && (stai_model_init() == STAI_MODEL_OK))
    {
        app_init_model();
#if APP_DEBUG
        printf("MODEL: init OK\r\n");
#endif
    }
    else
    {
        printf("MODEL: init failed (NOR %s), acquisition seule.\r\n",
               nor_ok ? "OK" : "KO");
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
