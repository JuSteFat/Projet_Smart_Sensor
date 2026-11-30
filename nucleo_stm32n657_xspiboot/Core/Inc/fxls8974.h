/**
 * @file    fxls8974.h
 * @brief   FXLS8974 3-axis accelerometer driver (SPI).
 *
 * @details Chip-agnostic driver: all MCU specific work (SPI, chip select,
 *          INT1 line) is done through the HAL / board.h primitives.
 */

#ifndef FXLS8974_H
#define FXLS8974_H

#include "stm32n6xx_hal.h"
#include "sensor_config.h"

#if defined(__cplusplus)
extern "C" {
#endif

/**
 * @brief Initialize the FXLS8974 : configure the sensor (range, ODR,
 *        interrupt) and enable it.
 *
 *        Initialization sequence :
 *          1. SENS_CONFIG1 = sleep (sensor off while configuring)
 *          2. SENS_CONFIG2 = high-performance wake/sleep mode
 *          3. SENS_CONFIG3 = ODR 800 Hz
 *          4. SENS_CONFIG4 = 0x09
 *          5. SENS_CONFIG5 = skip Z axis (X/Y only)
 *          6. INT_EN       = data-ready interrupt enabled
 *          7. INT_PIN_SEL  = interrupt routed to INT1
 *          8. SENS_CONFIG1 = 4 g range + active
 *
 * @return HAL_OK on success, HAL_ERROR if an SPI transfer failed.
 */
HAL_StatusTypeDef fxls8974_init(void);

/**
 * @brief Read one X/Y sample from the sensor (data-ready expected to be low).
 *
 * @param[out] x  X axis sample in 16-bit two's complement (LSB units).
 * @param[out] y  Y axis sample in 16-bit two's complement (LSB units).
 * @return HAL_OK on success, HAL_ERROR if an SPI transfer failed.
 */
HAL_StatusTypeDef fxls8974_read_accel(int16_t *x, int16_t *y);

/**
 * @brief Convert a 16-bit two's complement value to a signed decimal value.
 *
 * @param binary   Unsigned raw value as received from the sensor.
 * @param num_bits Number of significant bits (16 for the FXLS8974).
 * @return Signed decimal value.
 */
int16_t fxls8974_raw_to_decimal(uint16_t binary, uint8_t num_bits);

#if defined(__cplusplus)
}
#endif

#endif /* FXLS8974_H */
