/**
 * @file    board.c
 * @brief   NUCLEO-STM32N657X0-Q board peripherals initialization.
 *
 * @details On STM32 there is no separate pin-mux layer, the alternate
 *          functions are configured through the GPIO AF registers.
 *
 *          Console = USART1 / PE5, relié au VCP du ST-Link.
 *          Accelerometer = bit-banged 4-wire SPI on plain GPIOs (no AF):
 *          the whole application sits on the single 2x8 block CN3
 *          p19..p34, where no hardware SPI pin set fits (see board.h).
 *
 *          The pin/AF assignments were verified against the datasheet
 *          DS14791 Rev 11, the schematic MB1940 Rev C 02 and the
 *          STEdgeAI 4.0 HAL N6 headers.
 */

#include "board.h"
#include <stddef.h>
#include "timer.h"

/*******************************************************************************
 * Peripheral handles
 ******************************************************************************/
UART_HandleTypeDef huart_console;

/*******************************************************************************
 * Clocks
 ******************************************************************************/

void board_init_periph_clocks(void)
{
    /* GPIO ports used by the board defines (see board.h):
     *   GPIOA : PA2  (LED_BLUE)
     *   GPIOC : PC3 / PC10 / PC12 / PC13 / PC14 / PC15
     *           (INT1 / SCK / MOSI / BTN / MISO / CS)
     *   GPIOE : PE5 (console TX, St-Link VCP)
     *   GPIOF : PF5 / PF6 (LED_RED / LED_GREEN)
     */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    __HAL_RCC_GPIOH_CLK_ENABLE();   /* CS du capteur sur PH4 */

    /* Console UART. */
    __HAL_RCC_USART1_CLK_ENABLE();
}

/*******************************************************************************
 * Console UART
 ******************************************************************************/

void board_init_console_uart(void)
{
    GPIO_InitTypeDef gpio = {0};

    /* TX only (AF7 on PE5): the serial protocol is output-only. */
    gpio.Pin       = CONSOLE_UART_TX_PIN;
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_PULLUP;
    gpio.Speed     = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate = CONSOLE_UART_AF;
    HAL_GPIO_Init(CONSOLE_UART_TX_GPIO, &gpio);

    huart_console.Instance    = CONSOLE_UART_INSTANCE;
    huart_console.Init.BaudRate   = CONSOLE_BAUDRATE;
    huart_console.Init.WordLength = UART_WORDLENGTH_8B;
    huart_console.Init.StopBits   = UART_STOPBITS_1;
    huart_console.Init.Parity     = UART_PARITY_NONE;
    huart_console.Init.HwFlowCtl  = UART_HWCONTROL_NONE;
    huart_console.Init.Mode       = UART_MODE_TX;

    HAL_UART_Init(&CONSOLE_UART_HANDLE);
}

/*******************************************************************************
 * User LEDs
 ******************************************************************************/

/* Câblage prévu (voir board.h) ; remplacé au démarrage par wiring_probe_run()
 * si le capteur est trouvé sur d'autres broches. */
accel_pins_t g_accel_pins =
{
    .sck  = { GPIOC, GPIO_PIN_10 },
    .miso = { GPIOE, GPIO_PIN_4  },
    .mosi = { GPIOC, GPIO_PIN_12 },
    .cs   = { GPIOH, GPIO_PIN_4  },
    .int1 = { GPIOC, GPIO_PIN_3  },
    .vcc  = { NULL, 0U },
    .vcc2 = { NULL, 0U },
    .gnd  = { NULL, 0U },
};

static uint8_t pin_eq(const board_pin_t *p, GPIO_TypeDef *port, uint16_t pin)
{
    return (p->port == port) && (p->pin == pin);
}

uint8_t board_pin_is_claimed(GPIO_TypeDef *port, uint16_t pin)
{
    const accel_pins_t *a = &g_accel_pins;
    return pin_eq(&a->sck, port, pin) || pin_eq(&a->miso, port, pin) ||
           pin_eq(&a->mosi, port, pin) || pin_eq(&a->cs, port, pin) ||
           pin_eq(&a->int1, port, pin) || pin_eq(&a->vcc, port, pin) ||
           pin_eq(&a->vcc2, port, pin) ||
           pin_eq(&a->gnd, port, pin);
}

void board_led_write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state)
{
    if (!board_pin_is_claimed(port, pin))
    {
        HAL_GPIO_WritePin(port, pin, state);
    }
}

void board_led_toggle(GPIO_TypeDef *port, uint16_t pin)
{
    if (!board_pin_is_claimed(port, pin))
    {
        HAL_GPIO_TogglePin(port, pin);
    }
}

static void board_init_one_led(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef gpio = {0};

    if (board_pin_is_claimed(port, pin))
    {
        return;   /* broche utilisée par le capteur : LED désactivée */
    }
    gpio.Pin   = pin;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(port, pin, GPIO_PIN_RESET); /* éteinte (active haut) */
    HAL_GPIO_Init(port, &gpio);
}

void board_init_leds(void)
{
    board_init_one_led(LED_RED_GPIO, LED_RED_PIN);
    board_init_one_led(LED_GREEN_GPIO, LED_GREEN_PIN);
    board_init_one_led(LED_BLUE_GPIO, LED_BLUE_PIN);
}

/*******************************************************************************
 * User button
 ******************************************************************************/

void board_init_button(void)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.Pin  = BUTTON_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;   /* B1 actif à l'état haut (UM3417) */

    HAL_GPIO_Init(BUTTON_GPIO, &gpio);
}

/*******************************************************************************
 * Accelerometer SPI bus (bit-banged)
 ******************************************************************************/

void board_init_accel_spi(void)
{
    GPIO_InitTypeDef gpio = {0};

    /*
     * Bit-banged 4-wire SPI, mode 0 (CPOL = 0, CPHA = 0), MSB first.
     * All four lines are plain GPIOs (no AF). SCK idles low (CPOL = 0).
     */

    /* SCK: push-pull output, idling low. */
    gpio.Pin   = SPI_SCK_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SPI_SCK_GPIO, &gpio);
    HAL_GPIO_WritePin(SPI_SCK_GPIO, SPI_SCK_PIN, GPIO_PIN_RESET);

    /* MOSI: push-pull output. */
    gpio.Pin   = SPI_MOSI_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SPI_MOSI_GPIO, &gpio);

    /* MISO: plain input, pull-up keeps the line stable while idle. */
    gpio.Pin   = SPI_MISO_PIN;
    gpio.Mode  = GPIO_MODE_INPUT;
    gpio.Pull  = GPIO_PULLUP;
    HAL_GPIO_Init(SPI_MISO_GPIO, &gpio);

    /* Chip select, software driven, released (high) at start-up. */
    gpio.Pin   = SPI_CS_PIN;
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SPI_CS_GPIO, &gpio);
    HAL_GPIO_WritePin(SPI_CS_GPIO, SPI_CS_PIN, GPIO_PIN_SET);
}

/*******************************************************************************
 * Bit-banged SPI byte
 ******************************************************************************/

static void spi_bit_delay(void)
{
    /*
     * SCK half-period padding (SPI_BITBANG_DELAY busy-wait iterations,
     * see board.h). Keep this call between every SCK transition and the
     * MOSI/MISO operations: it provides the bit setup/hold time.
     */
    volatile uint32_t i;

    for (i = 0U; i < SPI_BITBANG_DELAY; i++)
    {
    }
}

uint8_t board_spi_exchange_byte(uint8_t tx)
{
    uint8_t rx = 0U;

    for (uint32_t i = 0U; i < 8U; i++)
    {
        /* Drive MOSI before the rising edge (CPHA = 0). */
        HAL_GPIO_WritePin(SPI_MOSI_GPIO, SPI_MOSI_PIN,
                          (tx & 0x80U) ? GPIO_PIN_SET : GPIO_PIN_RESET);
        spi_bit_delay();

        /* Rising edge: the sensor starts driving MISO. */
        HAL_GPIO_WritePin(SPI_SCK_GPIO, SPI_SCK_PIN, GPIO_PIN_SET);

        /* Sample MISO on the rising edge. */
        rx = (uint8_t)((rx << 1) |
                (HAL_GPIO_ReadPin(SPI_MISO_GPIO, SPI_MISO_PIN) == GPIO_PIN_SET
                     ? 1U : 0U));

        /* Falling edge. */
        HAL_GPIO_WritePin(SPI_SCK_GPIO, SPI_SCK_PIN, GPIO_PIN_RESET);
        spi_bit_delay();

        tx = (uint8_t)(tx << 1);
    }

    return rx;
}

/*******************************************************************************
 * Accelerometer INT1 line
 ******************************************************************************/

void board_init_accel_int1(void)
{
    GPIO_InitTypeDef gpio = {0};

    /* FXLS8974 INT1 is an open-drain output (active low): input + pull-up. */
    gpio.Pin  = ACCEL_INT1_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;

    HAL_GPIO_Init(ACCEL_INT1_GPIO, &gpio);
}

/*******************************************************************************
 * Board level init + getters
 ******************************************************************************/

void board_init(void)
{
    board_init_periph_clocks();
    board_init_console_uart();
    board_init_leds();
    board_init_button();
    board_init_accel_spi();
    board_init_accel_int1();
}

uint8_t board_button_is_pressed(void)
{
    /* Bouton B1 de la NUCLEO-N657X0-Q : actif à l'état HAUT (UM3417,
     * « When the button is pressed the logic state is HIGH »), confirmé
     * sur la carte : PC13 = 0 au repos, 1 bouton bleu appuyé. */
    return (HAL_GPIO_ReadPin(BUTTON_GPIO, BUTTON_PIN) == GPIO_PIN_SET) ? 1U : 0U;
}

uint8_t board_accel_int1_is_high(void)
{
    if (ACCEL_INT1_GPIO == NULL)
    {
        /* INT non câblée : data-ready simulé à l'ODR du capteur (800 Hz,
         * 1250 us). Bas = donnée prête, une fois par période. */
        static uint32_t last_us;
        uint32_t now = timer_get_time_us();
        if ((now - last_us) >= 1250U)
        {
            last_us = now;
            return 0U;
        }
        return 1U;
    }
    return (HAL_GPIO_ReadPin(ACCEL_INT1_GPIO, ACCEL_INT1_PIN) == GPIO_PIN_SET) ? 1U : 0U;
}
