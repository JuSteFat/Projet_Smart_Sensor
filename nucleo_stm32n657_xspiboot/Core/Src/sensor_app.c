/**
 * @file    sensor_app.c
 * @brief   Application state machine : collect X/Y samples from the
 *          accelerometer, stream them over the console UART (and optionally
 *          feed the AI model).
 *
 * @details Hold-to-record button semantics:
 *            - the acquisition runs while the user HOLDS the button
 *              (button at 1 in the application sense, i.e.
 *              board_button_is_pressed() == 1);
 *            - releasing the button stops the acquisition and triggers the
 *              UART transmission of the collected sequence (or the
 *              inference when the model is enabled);
 *            - LED : green in IDLE, red while acquiring, orange
 *              (red + green) while transmitting over the UART.
 *          The UART protocol is "x: <v> y: <v>" lines, fixed length
 *          APP_LIST_SIZE zero padded, followed by "End". All file-scope
 *          globals are module-internal.
 */

#include "sensor_app.h"
#include "main.h"
#include "board.h"
#include "fxls8974.h"
#include "timer.h"
#include "model/stai_model.h"

#include <stdio.h>

/*******************************************************************************
 * Module internals
 ******************************************************************************/

/*! Debounce delay applied on button press / release (ms). */
#define APP_BUTTON_DEBOUNCE_MS 50U

/*! Collected sequence (X and Y axes). */
static app_sequence_t s_sequence;

/*! Last acquired sample (X, Y). */
static int16_t s_sample_x;
static int16_t s_sample_y;

/*! Runtime flag : the AI model was initialized successfully. */
static uint8_t s_inference_enabled = 0U;

/*! Model input tensor (STAI runtime buffer) + size in bytes, filled by
    app_init_model(). The tensor shape/format is generic: it is the one
    expected by the generated network (queried at init time, never
    hard-coded, see stai_model.h). */
static uint8_t *s_model_input;
static uint32_t s_model_input_size;

/*******************************************************************************
 * Sample list helpers
 ******************************************************************************/

/**
 * @brief Reset a sample list (all zeros, used = 0).
 */
static void app_list_init(app_sample_list_t *list)
{
    for (uint32_t i = 0U; i < APP_LIST_SIZE; i++)
    {
        list->data[i] = 0;
    }
    list->used = 0U;
}

/**
 * @brief Append a sample to the list.
 * @return 1U on success, 0U if the list is full.
 */
static uint8_t app_list_add(app_sample_list_t *list, int16_t value)
{
    if (list->used < APP_LIST_SIZE)
    {
        list->data[list->used] = value;
        list->used++;
        return 1U;
    }

    printf("List is full! Cannot add more elements.\r\n");
    return 0U;
}

/*******************************************************************************
 * Helpers
 ******************************************************************************/

/**
 * @brief Drive the two application LEDs.
 * @param red_on   1U to light the red LED.
 * @param green_on 1U to light the green LED.
 *
 * @note Both on = orange. Mapping : green = IDLE, red = acquiring,
 *       orange = transmitting over the UART.
 */
static void app_set_leds(uint8_t red_on, uint8_t green_on)
{
    if (red_on)
    {
        LED_ON(LED_RED_GPIO, LED_RED_PIN);
    }
    else
    {
        LED_OFF(LED_RED_GPIO, LED_RED_PIN);
    }

    if (green_on)
    {
        LED_ON(LED_GREEN_GPIO, LED_GREEN_PIN);
    }
    else
    {
        LED_OFF(LED_GREEN_GPIO, LED_GREEN_PIN);
    }
}

/*******************************************************************************
 * States
 ******************************************************************************/

/**
 * @brief INIT (IDLE) : green LED, wait for the user to press the button.
 *
 *        Holding the button starts the acquisition.
 */
static void app_state_init(app_state_machine_t *machine)
{
#if APP_DEBUG
    /* Affiché seulement en entrant dans l'état (la boucle d'attente du
     * bouton l'appelait des milliers de fois par seconde). */
    static uint8_t s_was_idle = 0U;
    if (!s_was_idle)
    {
        printf("Init state\r\n");
    }
    s_was_idle = (board_button_is_pressed() == 0U) ? 1U : 0U;
#endif
    app_set_leds(0U, 1U);   /* green on : IDLE */

    app_list_init(&s_sequence.x_accel);
    app_list_init(&s_sequence.y_accel);

    if (board_button_is_pressed())
    {
        /* Debounce the press (contact bounce) before starting. */
        delay_ms(APP_BUTTON_DEBOUNCE_MS);
        machine->current = APP_STATE_ACQUIRE;
    }
    else
    {
        machine->current = APP_STATE_INIT;
    }
}

/**
 * @brief ACQUIRE : read one X/Y sample from the accelerometer and store it.
 *
 *        Red LED : the acquisition is running (button held).
 */
static void app_state_acquire(app_state_machine_t *machine)
{
#if APP_DEBUG
    printf("Acquire state\r\n");
#endif
    app_set_leds(1U, 0U);   /* red on : acquiring */

    if (fxls8974_read_accel(&s_sample_x, &s_sample_y) != HAL_OK)
    {
        /* SPI error: stay in ACQUIRE and retry on the next loop. */
        machine->current = APP_STATE_ACQUIRE;
        return;
    }

    app_list_add(&s_sequence.x_accel, s_sample_x);
    app_list_add(&s_sequence.y_accel, s_sample_y);

    machine->current = APP_STATE_SAVE;
}

/**
 * @brief SAVE : the button is held, wait for the next data-ready (INT1).
 *
 *        The acquisition ends when the user RELEASES the button: the
 *        collected sequence is then transmitted over the UART (or fed
 *        to the model when inference mode is enabled).
 */
static void app_state_save(app_state_machine_t *machine)
{
#if APP_DEBUG
    printf("Save state\r\n");
#endif
    app_set_leds(1U, 0U);   /* red on : still acquiring */

    if (s_sequence.x_accel.used >= APP_LIST_SIZE)
    {
        /* Maximum number of samples reached: send the sequence. */
        machine->current = s_inference_enabled ? APP_STATE_INFER : APP_STATE_SEND;
        return;
    }

    if (!board_button_is_pressed())
    {
        /*
         * Button released: the user ended the acquisition.
         * Debounce the release before transmitting so a contact bounce
         * cannot restart the acquisition right after (via INIT).
         */
        delay_ms(APP_BUTTON_DEBOUNCE_MS);
        machine->current = s_inference_enabled ? APP_STATE_INFER : APP_STATE_SEND;
        return;
    }

    /*
     * Poll the data-ready line (INT1, active low): if the line is low at
     * this point the sample was already consumed (stay in SAVE); if it is
     * high, wait for the next data-ready pulse before acquiring.
     */
    if (board_accel_int1_is_high())
    {
        uint32_t t0 = HAL_GetTick();
        while (board_accel_int1_is_high())
        {
            if ((HAL_GetTick() - t0) > 500U)
            {
                /* Le capteur ne signale aucune donnée prête : sans ce délai,
                 * la machine à états restait bloquée ici. */
                printf("ERROR: INT1 (PC3) reste haute depuis 500 ms, "
                       "BTN(PC13)=%d.\r\n",
                       (int)HAL_GPIO_ReadPin(BUTTON_GPIO, BUTTON_PIN));
                machine->current = APP_STATE_INIT;
                return;
            }
        }
        machine->current = APP_STATE_ACQUIRE;
    }
    else
    {
        machine->current = APP_STATE_SAVE;
    }
}

/**
 * @brief SEND : stream the whole sequence over the console UART.
 *
 *        The UART protocol is consumed by the Python host tools
 *        (python/acquire_data.py):
 *          - one "x: <value> y: <value>" line per sample,
 *          - exactly APP_LIST_SIZE lines per sequence (sequences shorter
 *            than APP_LIST_SIZE are zero padded: this is what keeps the
 *            recorded sequences fixed length, as expected by the model),
 *          - a final "End" line.
 */
static void app_state_send(app_state_machine_t *machine)
{
#if APP_DEBUG
    printf("Send state\r\n");
#endif
    app_set_leds(1U, 1U);   /* red + green : orange while transmitting */

    for (uint32_t i = 0U; i < APP_LIST_SIZE; i++)
    {
        printf("x: %d y: %d\n", (int)s_sequence.x_accel.data[i],
               (int)s_sequence.y_accel.data[i]);
    }

    app_list_init(&s_sequence.x_accel);
    app_list_init(&s_sequence.y_accel);

    printf("End\r\n");
    machine->current = APP_STATE_INIT;
}

/**
 * @brief Preprocess the collected X/Y sequence into the model input tensor.
 *
 *        The collected sequence is given in sensor units (int16 LSBs,
 *        see FXLS8974_CURRENT_SENS) and the input tensor shape/format is
 *        intentionally generic (it comes from the generated network, see
 *        stai_model.h).
 *
 *        TODO : implement the preprocessing expected by the model
 *        (unit conversion, normalization / int8 quantization with the
 *        model scale & zero point, tensor layout, zero padding to the
 *        input size).
 *
 * @param x          Collected X samples (s_sequence.x_accel.data).
 * @param y          Collected Y samples (s_sequence.y_accel.data).
 * @param used       Number of valid samples in x/y.
 * @param input      Model input tensor (stai_model_get_input()).
 * @param input_size Size of the input tensor in bytes.
 * @return HAL_OK.
 */
static HAL_StatusTypeDef app_preprocess_sequence(const int16_t *x,
                                                 const int16_t *y,
                                                 uint32_t used,
                                                 uint8_t *input,
                                                 uint32_t input_size)
{
    (void)x;
    (void)y;
    (void)used;
    (void)input;
    (void)input_size;

    /* Intentionally left empty : to be implemented. */
    return HAL_OK;
}

/**
 * @brief INFER : preprocess the collected sequence, run the model on the
 *        NPU and stream the result + inference time over the console UART.
 *
 *        UART protocol (consumed by the Python host tools):
 *          - "RESULT: <nb_outputs>"
 *          - per output : "OUT<i>: <len>" followed by one line with the
 *            <len> int8 values (decimal, space separated)
 *          - "TIME_US: <t>" : inference duration in microseconds (DWT)
 *          - a final "End" line
 */
static void app_state_infer(app_state_machine_t *machine)
{
#if APP_DEBUG
    printf("Infer state\r\n");
    {
        /* Résumé de la séquence brute : vérifie que le capteur bouge. */
        uint32_t n = s_sequence.x_accel.used;
        int16_t xmin = 32767, xmax = -32768, ymin = 32767, ymax = -32768;
        for (uint32_t i = 0U; i < n; i++)
        {
            int16_t vx = s_sequence.x_accel.data[i], vy = s_sequence.y_accel.data[i];
            if (vx < xmin) { xmin = vx; }
            if (vx > xmax) { xmax = vx; }
            if (vy < ymin) { ymin = vy; }
            if (vy > ymax) { ymax = vy; }
        }
        printf("SEQ: n=%lu x=[%d..%d] y=[%d..%d]\r\n", (unsigned long)n,
               (int)xmin, (int)xmax, (int)ymin, (int)ymax);
    }
#endif
    app_set_leds(1U, 1U);   /* red + green : inference + transmission */

    /* 1. Preprocess the raw X/Y sequence into the model input tensor. */
    if (app_preprocess_sequence(s_sequence.x_accel.data,
                                s_sequence.y_accel.data,
                                s_sequence.x_accel.used,
                                s_model_input,
                                s_model_input_size) != HAL_OK)
    {
        printf("PREPROCESS: failed.\r\n");
    }

    /* 2. Run the model on the NPU and time it (DWT, us). */
    uint32_t inference_us = 0U;
    stai_model_status_t status = stai_model_run(&inference_us);

    /* 3. Stream the result + inference time over the console UART. */
    if (status == STAI_MODEL_OK)
    {
        uint32_t nb_outputs = stai_model_get_number_of_outputs();

        printf("RESULT: %lu\r\n", (unsigned long)nb_outputs);

        for (uint32_t i = 0U; i < nb_outputs; i++)
        {
            const uint8_t *out;
            uint32_t len;

            if (stai_model_get_output(i, &out, &len) != STAI_MODEL_OK)
            {
                printf("OUT%lu: <error>\r\n", (unsigned long)i);
                continue;
            }

            printf("OUT%lu: %lu\r\n", (unsigned long)i, (unsigned long)len);
            for (uint32_t k = 0U; k < len; k++)
            {
                printf("%d%s", (int)(int8_t)out[k], (k + 1U == len) ? "" : " ");
            }
            printf("\r\n");
        }

        printf("TIME_US: %lu\r\n", (unsigned long)inference_us);
    }
    else
    {
        printf("MODEL: inference failed.\r\n");
    }

    app_list_init(&s_sequence.x_accel);
    app_list_init(&s_sequence.y_accel);

    printf("End\r\n");
    machine->current = APP_STATE_INIT;
}

/*******************************************************************************
 * Public API
 ******************************************************************************/

/**
 * @brief Register the model input tensor (STAI runtime buffer + size).
 *
 *        Must be called from main() once, after stai_model_init()
 *        succeeded. Until then the state machine stays in
 *        acquisition-only mode.
 */
void app_init_model(void)
{
    if (stai_model_get_input(&s_model_input, &s_model_input_size) == STAI_MODEL_OK)
    {
        s_inference_enabled = 1U;
    }
}

void app_run(app_state_machine_t *machine)
{
    switch (machine->current)
    {
        case APP_STATE_ACQUIRE:
            app_state_acquire(machine);
            break;
        case APP_STATE_SAVE:
            app_state_save(machine);
            break;
        case APP_STATE_SEND:
            app_state_send(machine);
            break;
        case APP_STATE_INFER:
            app_state_infer(machine);
            break;
        case APP_STATE_INIT:
        default:
            app_state_init(machine);
            break;
    }
}
