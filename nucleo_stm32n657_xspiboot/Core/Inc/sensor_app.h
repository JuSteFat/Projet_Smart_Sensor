/**
 * @file    sensor_app.h
 * @brief   Application state machine : collect X/Y samples from the
 *          accelerometer, stream them over the console UART (and optionally
 *          feed the AI model).
 *
 * @details Hold-to-record button semantics: the acquisition runs while the
 *          user holds the button, releasing it stops the acquisition and
 *          triggers the UART transmission (or the inference when the model
 *          is enabled).
 *          LED : green in IDLE, red while acquiring, orange (red + green)
 *          while transmitting. A single app_run() drives all states; all
 *          globals are module-internal.
 */

#ifndef SENSOR_APP_H
#define SENSOR_APP_H

#include <stdint.h>
#include "sensor_config.h"

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Application states.
 */
typedef enum
{
    APP_STATE_INIT,    /*!< IDLE : green LED, waiting for the user to press
                        *   the button (press = start the acquisition). */
    APP_STATE_ACQUIRE, /*!< Read one X/Y sample from the accelerometer
                        *   (button held, red LED). */
    APP_STATE_SAVE,    /*!< Wait for the next INT1 while the button is held
                        *   (red LED); a button release ends the
                        *   acquisition. */
    APP_STATE_SEND,    /*!< Stream the collected sequence over the UART
                        *   (orange LED). */
    APP_STATE_INFER    /*!< Run the AI model on the collected sequence. */
} app_state_t;

/*!
 * @brief Application state machine.
 */
typedef struct
{
    app_state_t current; /*!< Current state. */
} app_state_machine_t;

/*!
 * @brief Register the model tensor context (input/output buffers, dims,
 *        types). Must be called from main() once, after MODEL_Init()
 *        succeeded. Until then the state machine stays in acquisition-only
 *        mode (the INFER state is never entered).
 */
void app_init_model(void);

/*!
 * @brief One step of the state machine. Call it in the main loop.
 * @param machine State machine context.
 */
void app_run(app_state_machine_t *machine);

#if defined(__cplusplus)
}
#endif

#endif /* SENSOR_APP_H */
