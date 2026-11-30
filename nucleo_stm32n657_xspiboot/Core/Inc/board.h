/**
 * @file    board.h
 * @brief   NUCLEO-STM32N657X0-Q board description and low-level board helpers.
 *
 * @details Central place for every board-specific pin assignment
 *          (LED/SW defines, debug UART, sensor header, SPI bus).
 *
 *          Sensor header: the whole application is wired on the single 2x8
 *          block CN3 p19..p34 (schematic MB1940 Rev C 02, "Connectors"
 *          sheet, rows 10-17). The full block map - including the
 *          forbidden pins - is in the "Sensor header" section below.
 *
 *          Console: USART6, wired internally by the board to the ST-Link
 *          VCP (nets STLK_VCP_TX/PG14 and STLK_VCP_RX/PG9, "STM32" sheet):
 *          the console is the St-Link USB virtual COM port, no external
 *          USB-TTL bridge is involved.
 *
 *          MCU pin / AF checks are against DS14791 Rev 11 where a
 *          datasheet cell is cited. The USART6 AF index (AF7) is the one
 *          provided by the STEdgeAI 4.0 HAL (stm32n6xx_hal_gpio_ex.h);
 *          the SPI3 AF indices are only needed for the future
 *          hardware-SPI3 variant (see the SPI section) and the exact
 *          per-pin one is to be re-confirmed at first bring-up.
 */

#ifndef BOARD_H
#define BOARD_H

#include "stm32n6xx.h"
#include "stm32n6xx_hal.h"
#include "stm32n6xx_hal_uart_ex.h"

/* Peripheral handles, defined in board.c. */
extern UART_HandleTypeDef huart6;

/*******************************************************************************
 * Board identification
 ******************************************************************************/
#define BOARD_NAME "NUCLEO-STM32N657X0-Q"

/*******************************************************************************
 * Debug / console UART
 ******************************************************************************/
/*!
 * The serial console (printf + data streaming) is routed on USART6,
 * TX only.
 *
 * On the NUCLEO-STM32N657X0-Q the St-Link VCP is wired internally to
 * USART6 (schematic MB1940 Rev C 02, "STM32" sheet): net STLK_VCP_TX /
 * PG14 = USART6_TX, net STLK_VCP_RX / PG9 = USART6_RX. PG9/PG14 are DNF
 * on the expansion headers (CN2 p22/p15): the connection is internal to
 * the NUCLEO, the host reads the St-Link USB virtual COM port.
 *
 * The protocol is output-only ("x: <v> y: <v>" lines + "End"), so no RX
 * pin is needed. PG14 = USART6_TX on AF7 (HAL AF table: USART6 is mapped
 * on AF7 only); if the first printf does not reach the COM port, re-check
 * the AF index of USART6_TX on PG14 in the datasheet AF tables.
 */
#define CONSOLE_UART_HANDLE   huart6
#define CONSOLE_UART_INSTANCE USART6
#define CONSOLE_UART_TX_GPIO  GPIOG
#define CONSOLE_UART_TX_PIN   GPIO_PIN_14   /* USART6_TX on PG14, AF7 -> St-Link VCP */
#define CONSOLE_UART_AF       GPIO_AF7_USART6

#define CONSOLE_BAUDRATE      460800U   /* keep in sync with the Python host tools */

/*******************************************************************************
 * User button
 ******************************************************************************/
/*!
 * Standard NUCLEO user button (B1): active low, pressed = 0.
 * Wired on sensor-header pin p21 (r11L).
 * PC13 is a clean GPIO pin on the STM32N657 (no alternate functions,
 * DS14791 table 20 - no AF cell on this pin).
 */
#define BUTTON_GPIO           GPIOC
#define BUTTON_PIN            GPIO_PIN_13

/*******************************************************************************
 * User LEDs
 ******************************************************************************/
/*!
 * Three application LEDs on the sensor board, active low (driving the pin
 * low lights the LED), fed from the sensor-header 3.3 V (CN3 p29).
 * Plain GPIO outputs (no AF set). The pins sit on ARD_xD nets - usable,
 * no Arduino shield is mounted on the board.
 */
#define LED_RED_GPIO          GPIOF    /* PF5, CN3 p26 (r13R) - ARD_A0D */
#define LED_RED_PIN           GPIO_PIN_5
#define LED_GREEN_GPIO        GPIOF    /* PF6, CN3 p30 (r15R) - ARD_A3D */
#define LED_GREEN_PIN         GPIO_PIN_6
#define LED_BLUE_GPIO         GPIOA    /* PA2, CN3 p32 (r16R) - ARD_A2D */
#define LED_BLUE_PIN          GPIO_PIN_2

#define LED_ON_LOGIC          0U   /*!< Pin level that lights a (active-low) LED */
#define LED_OFF_LOGIC         1U

#define LED_ON(gpio, pin)     HAL_GPIO_WritePin((gpio), (pin), GPIO_PIN_RESET)
#define LED_OFF(gpio, pin)    HAL_GPIO_WritePin((gpio), (pin), GPIO_PIN_SET)
#define LED_TOGGLE(gpio, pin) HAL_GPIO_TogglePin((gpio), (pin))

/*******************************************************************************
 * FXLS8974 accelerometer : bit-banged SPI bus + INT1 line
 ******************************************************************************/
/*!
 * 4-wire SPI, mode 0 (CPOL = 0, CPHA = 0), MSB first, 8-bit frames.
 *
 * The bus is bit-banged in software on four plain GPIOs of the sensor
 * header. Reason: the whole application sits on the single 2x8 block
 * CN3 p19..p34, and the hardware SPI3 pin set is split - SCK = PC10 and
 * MOSI = PC12 are inside the block, but MISO = PC11 is on CN2 p25 and
 * the classic software CS = PC9 is on CN2 p23. No SPI1/SPI2 pin set
 * fits the block either (PB13/PB3 = DNF, PA5/PA6/PA7 and PB4/PB5 not
 * broken out, PC1/PC2 outside the block).
 *
 * Consequences:
 *   - no SPI peripheral, no AF: SCK/MOSI are plain push-pull outputs,
 *     MISO a plain input, CS a software GPIO. Bit-banging also removes
 *     the SPI3 AF-index uncertainty at bring-up.
 *   - SCK/MOSI keep their SPI3 alternate function available (PC10 =
 *     SPI3_SCK, PC12 = SPI3_MOSI; the local HAL maps SPI3 on AF5/AF6/AF7
 *     - exact per-pin index to confirm in the DS14791 AF tables), so a
 *     future hardware-SPI3 variant only needs MISO/CS re-routed to
 *     PC11/PC9 on CN2.
 *
 * Speed: the bit-banged clock targets ~1 MHz (FXLS8974 maximum SPI clock
 * is 10 MHz).
 */
#define SPI_SCK_GPIO          GPIOC
#define SPI_SCK_PIN           GPIO_PIN_10   /* PC10, CN3 p28 (r14R) */
#define SPI_MISO_GPIO         GPIOC
#define SPI_MISO_PIN          GPIO_PIN_14   /* PC14, CN3 p27 (r14L) */
#define SPI_MOSI_GPIO         GPIOC
#define SPI_MOSI_PIN          GPIO_PIN_12   /* PC12, CN3 p34 (r17R) */
#define SPI_CS_GPIO           GPIOC
#define SPI_CS_PIN            GPIO_PIN_15   /* PC15, CN3 p25 (r13L), software CS */

/*!
 * Bit-banged SCK half-period padding (busy-wait iterations) - ~1 MHz SCK
 * at a 600 MHz core. Increase it if the sensor does not answer at
 * bring-up.
 */
#define SPI_BITBANG_DELAY     10U

/*!
 * Accelerometer data-ready interrupt (FXLS8974 INT1, open drain, active
 * low), plain GPIO input with pull-up on PC3 (CN3 p23, r12L).
 */
#define ACCEL_INT1_GPIO       GPIOC
#define ACCEL_INT1_PIN        GPIO_PIN_3

/*******************************************************************************
 * Sensor header : CN3 p19..p34 (2x8, rows 10-17) - full block map
 ******************************************************************************/
/*!
 * p19  L  GND           row 10 left
 * p20  R  NC
 * p21  L  BTN           PC13    (board user button B1)
 * p22  R  NC
 * p23  L  INT1          PC3
 * p24  R  OSC32_OUT     DO NOT CONNECT (32.768 kHz crystal output, ball PH4)
 * p25  L  CS (CC)       PC15
 * p26  R  LED_RED       PF5
 * p27  L  MISO          PC14
 * p28  R  SCK           PC10
 * p29  L  3V3           VDDIO5  (FXLS8974 VDD, 1.8-3.6 V)
 * p30  R  LED_GREEN     PF6
 * p31  L  VBAT / BOOT1  DO NOT CONNECT
 * p32  R  LED_BLUE      PA2
 * p33  L  BOOT1         DO NOT CONNECT
 * p34  R  MOSI          PC12
 *
 * Left-side used pins: p19, p21, p23, p25, p27, p29 (6) - the maximum the
 * block allows on one side (GND/BTN/3V3 are fixed on the left pins, only
 * three left pins carry free GPIOs). Right-side used pins: p26, p28, p30,
 * p32, p34 (5). A straight 2x8 ribbon therefore mates without crossings.
 */

/*******************************************************************************
 * Board initialization
 ******************************************************************************/
#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Enable the clocks of the peripherals used by the board.
 */
void board_init_periph_clocks(void);

/*!
 * @brief Initialize the console UART (GPIO AF + peripheral).
 */
void board_init_console_uart(void);

/*!
 * @brief Initialize the user LEDs (GPIO outputs, initial state off).
 */
void board_init_leds(void);

/*!
 * @brief Initialize the user button (GPIO input, pull-up).
 */
void board_init_button(void);

/*!
 * @brief Initialize the accelerometer SPI bus (bit-banged GPIOs) and the
 *        chip select (GPIO output, released).
 */
void board_init_accel_spi(void);

/*!
 * @brief Initialize the accelerometer INT1 line (GPIO input, pull-up).
 */
void board_init_accel_int1(void);

/*!
 * @brief Initialize every board peripheral (UART, LEDs, button, SPI, INT1).
 */
void board_init(void);

/*!
 * @brief Bit-bang one full-duplex SPI byte on the accelerometer bus
 *        (mode 0, MSB first). The chip select is handled by the caller.
 * @param tx  Byte driven on MOSI.
 * @return    Byte sampled on MISO.
 */
uint8_t board_spi_exchange_byte(uint8_t tx);

/*!
 * @brief Read the user button.
 * @return 1U if pressed, 0U if released.
 */
uint8_t board_button_is_pressed(void);

/*!
 * @brief Read the accelerometer INT1 line.
 * @return 1U if the pin reads high, 0U if low (data-ready = low).
 */
uint8_t board_accel_int1_is_high(void);

#if defined(__cplusplus)
}
#endif

#endif /* BOARD_H */
