/**
 * @file    npu_cache_hal.c
 * @brief   Compile le npu_cache.c de ST (Middlewares/ST/AI/Npu/Devices/STM32N6xx)
 *          dans ce projet.
 *
 * @details npu_cache.c inclut directement stm32n6xx_hal_cacheaxi.h. Avec
 *          USE_HAL_DRIVER défini (c'est le cas ici), cette inclusion
 *          déclenche stm32n6xx.h -> stm32n6xx_hal.h -> stm32n6xx_hal_conf.h
 *          avant que HAL_StatusTypeDef soit déclaré, et la compilation
 *          échoue. L'exemple ST (NPU_Validation) ne définit pas
 *          USE_HAL_DRIVER, d'où l'absence du problème chez eux.
 *          On inclut donc la HAL en premier, puis le fichier ST sans le
 *          modifier.
 */
#include "stm32n6xx_hal.h"
#include "npu_cache.c"
