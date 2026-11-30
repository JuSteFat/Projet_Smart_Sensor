/**
 * @file    sensor_config.h
 * @brief   FXLS8974 accelerometer configuration and application data buffers.
 *
 * @details The register map, register values and sensitivities are
 *          properties of the FXLS8974 chip, not of the MCU. The "protocol
 *          note" documents the 3-byte write pattern and the 8-byte read
 *          pattern used on the SPI bus.
 */

#ifndef SENSOR_CONFIG_H
#define SENSOR_CONFIG_H

#include <stdint.h>

/*******************************************************************************
 * FXLS8974 register map (see FXLS8974 datasheet)
 ******************************************************************************/
#define FXLS8974_OUT_X_LSB    0x04U /*!< X axis, lower byte   */
#define FXLS8974_OUT_X_MSB    0x05U /*!< X axis, upper byte   */
#define FXLS8974_OUT_Y_LSB    0x06U /*!< Y axis, lower byte   */
#define FXLS8974_OUT_Y_MSB    0x07U /*!< Y axis, upper byte   */
#define FXLS8974_OUT_Z_LSB    0x08U /*!< Z axis, lower byte   */
#define FXLS8974_OUT_Z_MSB    0x09U /*!< Z axis, upper byte   */

#define FXLS8974_WHO_I_AM     0x13U /*!< Device identification register */

#define FXLS8974_INT_EN       0x20U /*!< Interrupt enable register */
#define FXLS8974_INT_PIN_SEL  0x21U /*!< Interrupt pin selection register */

#define FXLS8974_SENS_CONFIG1 0x15U /*!< Sensor configuration register 1 */
#define FXLS8974_SENS_CONFIG2 0x16U /*!< Sensor configuration register 2 */
#define FXLS8974_SENS_CONFIG3 0x17U /*!< Sensor configuration register 3 */
#define FXLS8974_SENS_CONFIG4 0x18U /*!< Sensor configuration register 4 */
#define FXLS8974_SENS_CONFIG5 0x19U /*!< Sensor configuration register 5 */

/*******************************************************************************
 * Register values
 ******************************************************************************/
/*!
 * SENS_CONFIG1 (0x15) :
 *   0b00000011 = 4 g range + active mode
 *   0b00000000 = inactive mode
 */
#define FXLS8974_SENS_CONFIG1_ACTIVE 0x03U
#define FXLS8974_SENS_CONFIG1_SLEEP  0x00U

/*! SENS_CONFIG2 (0x16) : high-performance mode for wake/sleep */
#define FXLS8974_SENS_CONFIG2_VALUE  0x50U

/*! SENS_CONFIG3 (0x17) : output data rate (ODR) 800 Hz */
#define FXLS8974_SENS_CONFIG3_VALUE  0x22U

/*! SENS_CONFIG4 (0x18) */
#define FXLS8974_SENS_CONFIG4_VALUE  0x09U

/*! SENS_CONFIG5 (0x19) : skip Z axis in auto-increment mode (X/Y only) */
#define FXLS8974_SENS_CONFIG5_VALUE  0x02U

/*! INT_EN (0x20) : enable the data-ready interrupt */
#define FXLS8974_INT_EN_VALUE        0x80U

/*! INT_PIN_SEL (0x21) : route the interrupt to the INT1 pin */
#define FXLS8974_INT_PIN_SEL_VALUE   0x00U

/*******************************************************************************
 * SPI transfer sizing
 ******************************************************************************/
/*!
 * The FXLS8974 is driven with:
 *   - 3-byte writes : [register address][0x00][data]
 *   - 8-byte reads  : [0x84][0x00][0x00] then 8 bytes received, X and Y taken
 *     from receive bytes 2..5 (LSB then MSB for each axis, Z axis skipped).
 */
#define FXLS8974_WRITE_SIZE   3U  /*!< Bytes clocked per register write      */
#define FXLS8974_READ_SIZE    8U  /*!< Bytes clocked per data-ready read     */

/*! Read address for OUT_X_LSB with auto-increment (bit7 = 1) */
#define FXLS8974_READ_X_ADDR  0x84U

/*******************************************************************************
 * FXLS8974 sensitivity (mg / LSB) for the supported ranges
 ******************************************************************************/
#define FXLS8974_SENS_2G      (0.000976f)
#define FXLS8974_SENS_4G      (0.001953f)
#define FXLS8974_SENS_8G      (0.003906f)
#define FXLS8974_SENS_16G     (0.007813f)

/*! Default sensitivity : the sensor is configured on the 4 g range. */
#define FXLS8974_CURRENT_SENS FXLS8974_SENS_4G

/*******************************************************************************
 * Application data buffers
 ******************************************************************************/
/*!
 * Number of X/Y samples stored per sequence.
 * NOTE: keep this value compatible with the model input tensor length when
 * inference mode is enabled.
 */
#define APP_LIST_SIZE 3286

/**
 * @brief Fixed-size sample buffer for one axis.
 */
typedef struct
{
    int16_t data[APP_LIST_SIZE]; /*!< Raw acceleration samples (LSB units) */
    uint32_t used;               /*!< Number of valid samples in @ref data */
} app_sample_list_t;

/**
 * @brief One full acquisition sequence (X + Y).
 */
typedef struct
{
    app_sample_list_t x_accel; /*!< X axis samples */
    app_sample_list_t y_accel; /*!< Y axis samples */
} app_sequence_t;

#endif /* SENSOR_CONFIG_H */
