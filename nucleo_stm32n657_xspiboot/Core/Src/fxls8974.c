/**
 * @file    fxls8974.c
 * @brief   FXLS8974 3-axis accelerometer driver (SPI).
 *
 * @details The SPI bus is bit-banged in software on four plain GPIOs
 *          (board_spi_exchange_byte(), see board.h for the rationale);
 *          the chip select is a simple GPIO. Configuration is a
 *          table-driven sequence of register writes, each handled by the
 *          single fxls8974_write_reg() helper.
 */

#include "fxls8974.h"
#include "main.h"
#include "board.h"
#include "timer.h"
#include <stdio.h>

/*! Small delay applied after each configuration write (sensor settling time). */
#define FXLS8974_WRITE_SETTLE_DELAY_MS 10U

/*******************************************************************************
 * Low level SPI access
 ******************************************************************************/

/**
 * @brief Full-duplex SPI exchange with the chip select asserted for the
 *        duration of the transfer.
 *
 * @param tx    Transmit buffer (may be NULL).
 * @param rx    Receive buffer (may be NULL).
 * @param len   Number of bytes to clock in both directions.
 * @return HAL_OK on success, HAL_ERROR otherwise.
 */
static HAL_StatusTypeDef fxls8974_transfer(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    HAL_GPIO_WritePin(SPI_CS_GPIO, SPI_CS_PIN, GPIO_PIN_RESET);   /* CS low */

    for (uint16_t i = 0U; i < len; i++)
    {
        uint8_t b = board_spi_exchange_byte((tx != NULL) ? tx[i] : 0U);

        if (rx != NULL)
        {
            rx[i] = b;
        }
    }

    HAL_GPIO_WritePin(SPI_CS_GPIO, SPI_CS_PIN, GPIO_PIN_SET);     /* CS high */
    return HAL_OK;
}

/**
 * @brief Write one register: clocks [reg][0x00][value] (3 bytes) and
 *        ignores the receive direction.
 */
static void fxls8974_write_reg(uint8_t reg, uint8_t value)
{
    uint8_t tx[FXLS8974_WRITE_SIZE];
    uint8_t rx[FXLS8974_WRITE_SIZE];

    tx[0] = reg;
    tx[1] = 0U;
    tx[2] = value;

    (void)fxls8974_transfer(tx, rx, FXLS8974_WRITE_SIZE);
    delay_ms(FXLS8974_WRITE_SETTLE_DELAY_MS);
}

/*******************************************************************************
 * Public API
 ******************************************************************************/

HAL_StatusTypeDef fxls8974_init(void)
{
#if APP_DEBUG
    printf("FXLS8974: starting initialization...\r\n");
#endif

    /* 1. Put the sensor to sleep while the configuration is loaded. */
    fxls8974_write_reg(FXLS8974_SENS_CONFIG1, FXLS8974_SENS_CONFIG1_SLEEP);

    /* 2. High-performance mode for wake/sleep. */
    fxls8974_write_reg(FXLS8974_SENS_CONFIG2, FXLS8974_SENS_CONFIG2_VALUE);

    /* 3. Output data rate: 800 Hz. */
    fxls8974_write_reg(FXLS8974_SENS_CONFIG3, FXLS8974_SENS_CONFIG3_VALUE);

    /* 4. SENS_CONFIG4. */
    fxls8974_write_reg(FXLS8974_SENS_CONFIG4, FXLS8974_SENS_CONFIG4_VALUE);

    /* 5. Skip the Z axis in auto-increment mode (X/Y acquisition only). */
    fxls8974_write_reg(FXLS8974_SENS_CONFIG5, FXLS8974_SENS_CONFIG5_VALUE);

    /* 6. Enable the data-ready interrupt. */
    fxls8974_write_reg(FXLS8974_INT_EN, FXLS8974_INT_EN_VALUE);

    /* 7. Route the interrupt on the INT1 pin. */
    fxls8974_write_reg(FXLS8974_INT_PIN_SEL, FXLS8974_INT_PIN_SEL_VALUE);

    /* 8. Last: switch the sensor to the 4 g range and to the active mode. */
    fxls8974_write_reg(FXLS8974_SENS_CONFIG1, FXLS8974_SENS_CONFIG1_ACTIVE);

#if APP_DEBUG
    printf("FXLS8974: initialization completed\r\n\r\n");
#endif
    return HAL_OK;
}

HAL_StatusTypeDef fxls8974_read_accel(int16_t *x, int16_t *y)
{
    uint8_t tx[FXLS8974_READ_SIZE];
    uint8_t rx[FXLS8974_READ_SIZE];
    uint16_t raw_x;
    uint16_t raw_y;

    if ((x == NULL) || (y == NULL))
    {
        return HAL_ERROR;
    }

    /* Read starting from OUT_X_LSB, auto-increment (bit7 set).
     * The remaining transmit bytes are dummies (8-byte pattern). */
    for (uint8_t i = 0U; i < FXLS8974_READ_SIZE; i++)
    {
        tx[i] = (i == 0U) ? FXLS8974_READ_X_ADDR : 0x00U;
    }

    if (fxls8974_transfer(tx, rx, FXLS8974_READ_SIZE) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Receive byte 0 and 1 are dummies. X and Y are then LSB first. */
    raw_x = (uint16_t)((uint16_t)rx[3] << 8) | (uint16_t)rx[2];
    raw_y = (uint16_t)((uint16_t)rx[5] << 8) | (uint16_t)rx[4];

    *x = fxls8974_raw_to_decimal(raw_x, 16U);
    *y = fxls8974_raw_to_decimal(raw_y, 16U);

    return HAL_OK;
}

int16_t fxls8974_raw_to_decimal(uint16_t binary, uint8_t num_bits)
{
    uint16_t mask = (uint16_t)(1U << (num_bits - 1U));

    if (binary & mask)
    {
        /* Negative number: invert, add one, mask and negate. */
        uint16_t inverted = (uint16_t)((~binary) + 1U);
        return (int16_t)(-(int16_t)(inverted & ((uint16_t)(1U << num_bits) - 1U)));
    }

    return (int16_t)binary;
}
