/**
 * @file    stai_model.c
 * @brief   STAI (ST Neural-ART / STAI runtime) model backend for the
 *          STM32N657 NPU.
 *
 * @details Inspired by the ST "main_medium_clean.c" example (UART-driven
 *          AI inference): the same stai_runtime / stai_network sequence is
 *          used, with three differences:
 *            - the input tensor is filled by the application (SPI
 *              acquisition + preprocessing) instead of a UART frame;
 *            - the inference duration is measured in microseconds with
 *              the DWT cycle counter (timer.h) instead of the
 *              millisecond SysTick;
 *            - the tensor shapes are fully generic: they are taken from
 *              stai_network_get_info() at init time and never hard-coded.
 *
 *          Build requirements (only for APP_INFERENCE_MODE == 1):
 *            - the generated STAI network files (stai.h, stai_network.h
 *              and the generated network implementation exported by
 *              STEdgeAI) must be dropped in the project and added to the
 *              Makefile;
 *            - the model weights (network_data.hex) must be programmed
 *              in the external XSPI2 flash at
 *              NETWORK_WEIGHTS_XSPI2_BASE_ADDR with
 *              STM32CubeProgrammer (same address as in the generated
 *              network code);
 *            - the XSPI2 QSPI peripheral must be clocked and configured
 *              before the first inference (the NPU reads the weights
 *              from the memory-mapped XSPI2 region; the FSBL only
 *              releases the XSPI2 reset).
 */

#include "model/stai_model.h"
#include "main.h"
#include "timer.h"

#include <stdio.h>

#if APP_INFERENCE_MODE

/*******************************************************************************
 * Generated STAI network (STEdgeAI export)
 ******************************************************************************/

#include "stai.h"
#include "stai_network.h"

/*!
 * Base address of the model weights in the external XSPI2 flash
 * (memory-mapped). Must match the address used to program
 * network_data.hex with STM32CubeProgrammer and the address baked in
 * the generated network code.
 */
#define NETWORK_WEIGHTS_XSPI2_BASE_ADDR ((uintptr_t)0x70380000U)

/*! D-cache line size (STM32N657). */
#define CACHE_LINE_SIZE_BYTES 32U

/*! Generated STAI network context (declared by the generated code). */
STAI_NETWORK_CONTEXT_DECLARE(stai_model_context, STAI_NETWORK_CONTEXT_SIZE)

/*******************************************************************************
 * Module state (filled by stai_model_init())
 ******************************************************************************/

static uint8_t s_initialized = 0U;

/*! Input tensor (allocated by the STAI runtime) + size in bytes. */
static stai_ptr s_nn_input = NULL;
static uint32_t s_input_size_bytes = 0U;

/*! Output tensors (allocated by the STAI runtime) + sizes in bytes. */
static stai_ptr s_nn_out[STAI_NETWORK_OUT_NUM] = {0};
static int32_t s_nn_out_len[STAI_NETWORK_OUT_NUM] = {0};
static stai_size s_number_output = 0U;

/*******************************************************************************
 * D-cache range helpers (tensors are shared between the CPU and the NPU)
 ******************************************************************************/

static uintptr_t cache_align_down(uintptr_t value)
{
    return value & ~(uintptr_t)(CACHE_LINE_SIZE_BYTES - 1U);
}

/**
 * @brief Clean + invalidate the D-cache lines covering [addr, addr+size).
 *        Used after the CPU wrote the input tensor (the NPU, another AXI
 *        master, must see the fresh data).
 */
static void cache_clean_invalidate_range(const void *addr, uint32_t size)
{
    uintptr_t start = cache_align_down((uintptr_t)addr);
    uint32_t aligned_size =
        (uint32_t)((uintptr_t)addr + (uintptr_t)size - start);

    SCB_CleanDCache_by_Addr((uint32_t *)start, aligned_size);
    SCB_InvalidateDCache_by_Addr((uint32_t *)start, aligned_size);
}

/**
 * @brief Invalidate the D-cache lines covering [addr, addr+size).
 *        Used after the NPU wrote an output tensor (the CPU must drop
 *        its stale cache lines and read from the NPU-visible memory).
 */
static void cache_invalidate_range(const void *addr, uint32_t size)
{
    uintptr_t start = cache_align_down((uintptr_t)addr);
    uint32_t aligned_size =
        (uint32_t)((uintptr_t)addr + (uintptr_t)size - start);

    SCB_InvalidateDCache_by_Addr((uint32_t *)start, aligned_size);
}

/*******************************************************************************
 * API
 ******************************************************************************/

stai_model_status_t stai_model_init(void)
{
    stai_return_code ret;

    ret = stai_runtime_init();
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    ret = stai_network_init(stai_model_context);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

#if defined(STAI_NETWORK_WEIGHTS_NUM) && (STAI_NETWORK_WEIGHTS_NUM > 0)
#if (STAI_NETWORK_WEIGHTS_NUM != 1)
#error "This backend expects one XSPI2 weights buffer. Adapt for split weights."
#endif
    stai_ptr network_weights[STAI_NETWORK_WEIGHTS_NUM] = {
        (stai_ptr)NETWORK_WEIGHTS_XSPI2_BASE_ADDR
    };

    ret = stai_network_set_weights(stai_model_context,
                                   network_weights,
                                   STAI_NETWORK_WEIGHTS_NUM);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }
#endif

    /* Generic tensor descriptors: the shapes come from the generated
     * network, they are never hard-coded here. */
    stai_network_info info;
    ret = stai_network_get_info(stai_model_context, &info);
    if ((ret != STAI_SUCCESS) || (info.n_inputs != 1U))
    {
        return STAI_MODEL_ERROR;
    }

    s_input_size_bytes = (uint32_t)info.inputs[0].size_bytes;

    stai_size n_inputs = 1U;
    ret = stai_network_get_inputs(stai_model_context, &s_nn_input, &n_inputs);
    if ((ret != STAI_SUCCESS) || (s_nn_input == NULL))
    {
        return STAI_MODEL_ERROR;
    }

    stai_ptr input_ptrs[STAI_NETWORK_IN_NUM] = {0};
    input_ptrs[0] = s_nn_input;

    ret = stai_network_set_inputs(stai_model_context, input_ptrs, n_inputs);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    s_number_output = (stai_size)STAI_NETWORK_OUT_NUM;
    ret = stai_network_get_outputs(stai_model_context, s_nn_out, &s_number_output);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    for (stai_size i = 0U; i < s_number_output; i++)
    {
        s_nn_out_len[i] = (int32_t)info.outputs[i].size_bytes;
    }

    ret = stai_network_set_outputs(stai_model_context, s_nn_out, s_number_output);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    s_initialized = 1U;
    return STAI_MODEL_OK;
}

stai_model_status_t stai_model_get_input(uint8_t **data, uint32_t *size_bytes)
{
    if (!s_initialized)
    {
        return STAI_MODEL_ERROR_NOT_INITED;
    }

    if ((data == NULL) || (size_bytes == NULL))
    {
        return STAI_MODEL_ERROR;
    }

    *data = (uint8_t *)s_nn_input;
    *size_bytes = s_input_size_bytes;
    return STAI_MODEL_OK;
}

stai_model_status_t stai_model_run(uint32_t *inference_us)
{
    stai_return_code ret;

    if (!s_initialized)
    {
        return STAI_MODEL_ERROR_NOT_INITED;
    }

    /* The CPU wrote the input tensor: make it visible to the NPU. */
    cache_clean_invalidate_range(s_nn_input, s_input_size_bytes);

    stai_ptr input_ptrs[STAI_NETWORK_IN_NUM] = {0};
    input_ptrs[0] = s_nn_input;

    ret = stai_network_set_inputs(stai_model_context, input_ptrs, 1U);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    ret = stai_network_set_outputs(stai_model_context, s_nn_out, s_number_output);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    /* Exécution du réseau sur le NPU.
     *
     * Le mode STAI_MODE_SYNC attend chaque fin d'époque avec WFE et ne se
     * réveillait jamais sur cette carte (inférence figée dans « Infer
     * state », 09/12). On lance donc en mode asynchrone et on relance le
     * runtime en boucle, sans WFE, avec un délai maximal de 1 s. Le temps
     * mesuré (timer en µs) inclut cette boucle. */
    uint32_t t0 = timer_get_time_us();
    ret = stai_network_run(stai_model_context, STAI_MODE_ASYNC);
    while ((ret == STAI_RUNNING_WFE) || (ret == STAI_RUNNING_NO_WFE))
    {
        if ((timer_get_time_us() - t0) > 1000000U)
        {
            printf("ERROR: NPU timeout (1 s)\r\n");
            return STAI_MODEL_ERROR;
        }
        ret = stai_ext_network_run_continue(stai_model_context);
    }
    uint32_t elapsed_us = timer_get_time_us() - t0;

    if (ret != STAI_DONE)
    {
        return STAI_MODEL_ERROR;
    }

    /* Réarme le réseau pour l'inférence suivante. */
    ret = stai_ext_network_new_inference(stai_model_context);
    if (ret != STAI_SUCCESS)
    {
        return STAI_MODEL_ERROR;
    }

    /* The NPU wrote the outputs: refresh the CPU cache view. */
    for (stai_size i = 0U; i < s_number_output; i++)
    {
        if (s_nn_out_len[i] >= 0)
        {
            cache_invalidate_range(s_nn_out[i], (uint32_t)s_nn_out_len[i]);
        }
    }

    if (inference_us != NULL)
    {
        *inference_us = elapsed_us;
    }

    return STAI_MODEL_OK;
}

uint32_t stai_model_get_number_of_outputs(void)
{
    return (uint32_t)s_number_output;
}

stai_model_status_t stai_model_get_output(uint32_t idx, const uint8_t **data,
                                          uint32_t *size_bytes)
{
    if (!s_initialized)
    {
        return STAI_MODEL_ERROR_NOT_INITED;
    }

    if ((idx >= (uint32_t)s_number_output) || (data == NULL) ||
        (size_bytes == NULL))
    {
        return STAI_MODEL_ERROR;
    }

    *data = (const uint8_t *)s_nn_out[idx];
    *size_bytes = (uint32_t)s_nn_out_len[idx];
    return STAI_MODEL_OK;
}

stai_model_status_t stai_model_get_output_quant(float *scale, int32_t *zero_point)
{
    /* Paramètres de la sortie 0 générés par STEdgeAI (stai_network.h). */
    static const float k_scales[] = STAI_NETWORK_OUT_1_SCALES;
    static const int32_t k_offsets[] = STAI_NETWORK_OUT_1_OFFSETS;

    if ((scale == NULL) || (zero_point == NULL))
    {
        return STAI_MODEL_ERROR;
    }

    *scale = k_scales[0];
    *zero_point = k_offsets[0];
    return STAI_MODEL_OK;
}

stai_model_status_t stai_model_get_input_quant(float *scale, int32_t *zero_point,
                                               uint8_t *is_signed)
{
    /* Paramètres du tenseur d'entrée générés par STEdgeAI (stai_network.h). */
    static const float k_scales[] = STAI_NETWORK_IN_1_SCALES;
    static const int32_t k_offsets[] = STAI_NETWORK_IN_1_OFFSETS;

    if ((scale == NULL) || (zero_point == NULL) || (is_signed == NULL))
    {
        return STAI_MODEL_ERROR;
    }

    *scale = k_scales[0];
    *zero_point = k_offsets[0];
    *is_signed = (STAI_NETWORK_IN_1_FORMAT == STAI_FORMAT_S8) ? 1U : 0U;
    return STAI_MODEL_OK;
}

#else /* !APP_INFERENCE_MODE : acquisition-only build (no STAI files) */

/*! Flag so that the mode message is printed only once. */
static uint8_t s_mode_warned = 0U;

stai_model_status_t stai_model_init(void)
{
    if (s_mode_warned == 0U)
    {
        printf("STAI model: APP_INFERENCE_MODE == 0 - acquisition-only mode\r\n");
        s_mode_warned = 1U;
    }

    return STAI_MODEL_ERROR_NOT_INITED;
}

stai_model_status_t stai_model_get_input(uint8_t **data, uint32_t *size_bytes)
{
    (void)data;
    (void)size_bytes;

    return STAI_MODEL_ERROR_NOT_INITED;
}

stai_model_status_t stai_model_run(uint32_t *inference_us)
{
    (void)inference_us;

    return STAI_MODEL_ERROR_NOT_INITED;
}

uint32_t stai_model_get_number_of_outputs(void)
{
    return 0U;
}

stai_model_status_t stai_model_get_output(uint32_t idx, const uint8_t **data,
                                          uint32_t *size_bytes)
{
    (void)idx;
    (void)data;
    (void)size_bytes;

    return STAI_MODEL_ERROR_NOT_INITED;
}

stai_model_status_t stai_model_get_output_quant(float *scale, int32_t *zero_point)
{
    (void)scale;
    (void)zero_point;

    return STAI_MODEL_ERROR_NOT_INITED;
}

stai_model_status_t stai_model_get_input_quant(float *scale, int32_t *zero_point,
                                               uint8_t *is_signed)
{
    (void)scale;
    (void)zero_point;
    (void)is_signed;

    return STAI_MODEL_ERROR_NOT_INITED;
}

#endif /* APP_INFERENCE_MODE */
