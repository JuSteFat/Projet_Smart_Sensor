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
 *          Console: USART1 sur PE5 (VCP_TX du ST-Link, cf. fichier carte
 *          CubeMX NUCLEO-N657X0-Q) : la console est le port COM virtuel
 *          USB du ST-Link, sans adaptateur USB-TTL externe.
 *
 *          MCU pin / AF checks are against DS14791 Rev 11 where a
 *          datasheet cell is cited. The USART1 AF index (AF7) is the one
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
extern UART_HandleTypeDef huart_console;

/*******************************************************************************
 * Board identification
 ******************************************************************************/
#define BOARD_NAME "NUCLEO-STM32N657X0-Q"

/*******************************************************************************
 * Debug / console UART
 ******************************************************************************/
/*!
 * The serial console (printf + data streaming) is routed on USART1,
 * TX only.
 *
 * Sur la NUCLEO-N657X0-Q, le VCP du ST-Link est relié à PE5 (VCP_TX) /
 * PE6 (VCP_RX) : fichier carte CubeMX
 * M04_Nucleo_NUCLEO-N657X0-Q_STM32N657X0H_Board_AllConfig.ioc.
 * PE5 = USART1_TX sur AF7 (base GPIO CubeMX, HAL GPIO_AF7_USART1).
 * L'ancienne console USART6 / PG14 n'arrive pas au ST-Link : aucun
 * caractère n'était reçu sur /dev/ttyACM0.
 *
 * The protocol is output-only ("x: <v> y: <v>" lines + "End"), so no RX
 * pin is needed.
 */
#define CONSOLE_UART_HANDLE   huart_console
#define CONSOLE_UART_INSTANCE USART1
#define CONSOLE_UART_TX_GPIO  GPIOE
#define CONSOLE_UART_TX_PIN   GPIO_PIN_5    /* USART1_TX on PE5, AF7 -> St-Link VCP */
#define CONSOLE_UART_AF       GPIO_AF7_USART1

#define CONSOLE_BAUDRATE      460800U   /* keep in sync with the Python host tools */

/*******************************************************************************
 * User button
 ******************************************************************************/
/*!
 * NUCLEO-N657X0-Q user button (B1): active HIGH, pressed = 1 (UM3417),
 * input with pull-down.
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
 * Three application LEDs on the sensor board (RGB LED of the mouse),
 * ACTIVE HIGH: driving the pin high lights the LED. Vérifié sur la carte
 * le 09/12/2026 : avec la logique active bas, le test rouge/vert/bleu
 * affichait cyan/magenta/jaune (les deux autres couleurs allumées).
 * Plain GPIO outputs (no AF set). The pins sit on ARD_xD nets - usable,
 * no Arduino shield is mounted on the board.
 */
#define LED_RED_GPIO          GPIOF    /* PF5, CN3 p26 (r13R) - ARD_A0D */
#define LED_RED_PIN           GPIO_PIN_5
#define LED_GREEN_GPIO        GPIOF    /* PF6, CN3 p30 (r15R) - ARD_A3D */
#define LED_GREEN_PIN         GPIO_PIN_6
#define LED_BLUE_GPIO         GPIOA    /* PA2, CN3 p32 (r16R) - ARD_A2D */
#define LED_BLUE_PIN          GPIO_PIN_2

#define LED_ON_LOGIC          1U   /*!< Pin level that lights an (active-high) LED */
#define LED_OFF_LOGIC         0U

/* Passent par board_led_write() : une LED dont la broche a été prise par le
 * capteur (détection automatique du câblage, wiring_probe.c) est ignorée. */
#define LED_ON(gpio, pin)     board_led_write((gpio), (pin), GPIO_PIN_SET)
#define LED_OFF(gpio, pin)    board_led_write((gpio), (pin), GPIO_PIN_RESET)
#define LED_TOGGLE(gpio, pin) board_led_toggle((gpio), (pin))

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
/*
 * Broches du capteur : variables (g_accel_pins, board.c) et non plus
 * constantes. Valeurs par défaut = câblage prévu ci-dessous ; au démarrage,
 * wiring_probe_run() les remplace par le câblage réellement trouvé.
 *
 * Câblage prévu. MISO et CS : le sujet (annexe, Figure 8) prévoit PC14 et
 * PC15, mais sur la NUCLEO-N657X0-Q d'usine ces broches sont reliées au
 * quartz 32 kHz et PAS au morpho (UM3417 §7.5.1 : R36/R39 non montées ;
 * vérifié sur la carte, le quartz démarre). Numéros CN3 = UM3417 tableau 20.
 *   SCK  -> PC10 (CN3 30)     MISO -> PE4 (CN3 21)
 *   MOSI -> PC12 (CN3 36)     CS   -> PH4 (CN3 26)
 *   INT1 -> PC3  (CN3 25)     VDD  -> VDDIO5 (CN3 31), GND -> CN3 22
 */
typedef struct
{
    GPIO_TypeDef *port;   /*!< NULL = non utilisée */
    uint16_t      pin;
} board_pin_t;

typedef struct
{
    board_pin_t sck, miso, mosi, cs, int1;
    board_pin_t vcc;      /*!< GPIO qui alimente la souris (secours), sinon NULL */
    board_pin_t vcc2;     /*!< 2e GPIO d'alimentation (VDDIO), sinon NULL */
    board_pin_t gnd;      /*!< GPIO servant de masse à la souris (secours), sinon NULL */
} accel_pins_t;

extern accel_pins_t g_accel_pins;

#define SPI_SCK_GPIO          (g_accel_pins.sck.port)
#define SPI_SCK_PIN           (g_accel_pins.sck.pin)
#define SPI_MISO_GPIO         (g_accel_pins.miso.port)
#define SPI_MISO_PIN          (g_accel_pins.miso.pin)
#define SPI_MOSI_GPIO         (g_accel_pins.mosi.port)
#define SPI_MOSI_PIN          (g_accel_pins.mosi.pin)
#define SPI_CS_GPIO           (g_accel_pins.cs.port)
#define SPI_CS_PIN            (g_accel_pins.cs.pin)

/*!
 * Bit-banged SCK half-period padding (busy-wait iterations) - ~1 MHz SCK
 * at a 600 MHz core. Increase it if the sensor does not answer at
 * bring-up.
 */
#define SPI_BITBANG_DELAY     200U   /* ralenti (~250 kHz) : fils volants */

/*!
 * Accelerometer data-ready interrupt (FXLS8974 INT1, open drain, active
 * low), plain GPIO input with pull-up (PC3 par défaut).
 */
#define ACCEL_INT1_GPIO       (g_accel_pins.int1.port)
#define ACCEL_INT1_PIN        (g_accel_pins.int1.pin)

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
 * @brief Initialize the user button (GPIO input, pull-down).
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

/*!
 * @brief 1 si la broche est utilisée par le capteur (SPI, INT1, VCC/GND
 *        de secours), 0 sinon.
 */
uint8_t board_pin_is_claimed(GPIO_TypeDef *port, uint16_t pin);

/*! @brief Écrit une LED, sauf si sa broche est prise par le capteur. */
void board_led_write(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState state);

/*! @brief Inverse une LED, sauf si sa broche est prise par le capteur. */
void board_led_toggle(GPIO_TypeDef *port, uint16_t pin);

#if defined(__cplusplus)
}
#endif

#endif /* BOARD_H */
