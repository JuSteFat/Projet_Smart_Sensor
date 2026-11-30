/**
 * @file    hw_init.c
 * @brief   Initialisation matérielle nécessaire au NPU (équivalent du
 *          Hardware_Init du sujet) : NPU, NOR XSPI2 en memory-mapped et
 *          droits d'accès RIF.
 *
 * @details Adapté de l'exemple ST NPU_Validation (misc_toolbox.c, STEdgeAI 3.0)
 *          pour la NUCLEO-N657X0-Q : NOR MX25UM51245G sur XSPI2, pas de PSRAM.
 *          Ordre d'appel (main.c) : NPU_Config -> XSPI_NOR_Config -> RISAF_Config.
 */
#include <stdio.h>

#include "stm32n6xx_hal.h"
#include "stm32n6xx_nucleo_xspi.h"
#include "npu_cache.h"
#include "hw_init.h"

/*******************************************************************************
 * NPU
 ******************************************************************************/

/**
 * @brief  Appelée par npu_cache_enable() (via HAL_CACHEAXI_Init) : allume le
 *         cache AXI du NPU. npu_cache.c n'en fournit qu'une version __weak vide.
 */
void npu_cache_enable_clocks_and_reset(void)
{
    __HAL_RCC_CACHEAXI_CLK_ENABLE();
    __HAL_RCC_CACHEAXI_FORCE_RESET();
    __HAL_RCC_CACHEAXI_RELEASE_RESET();
}

/** @brief Symétrique de la précédente (appelée par npu_cache_disable()). */
void npu_cache_disable_clocks_and_reset(void)
{
    __HAL_RCC_CACHEAXI_FORCE_RESET();
    __HAL_RCC_CACHEAXI_RELEASE_RESET();
    __HAL_RCC_CACHEAXI_CLK_DISABLE();
}

void NPU_Config(void)
{
    /* 1. Horloge du NPU, puis reset pour partir d'un état propre */
    __HAL_RCC_NPU_CLK_ENABLE();
    __HAL_RCC_NPU_FORCE_RESET();
    __HAL_RCC_NPU_RELEASE_RESET();

    /* 2. Cache AXI du NPU (accélère la lecture des poids depuis la NOR) */
    npu_cache_enable();

    /* 3. Droits du NPU (module RIF, dont l'horloge doit être active) :
     *    - en tant que maître (RIMC) : ses accès mémoire sont "secure +
     *      privileged", comme ceux du CPU ;
     *    - en tant que périphérique (RISC) : seul un code secure + privileged
     *      (le nôtre) peut configurer ses registres. */
    __HAL_RCC_RIFSC_CLK_ENABLE();

    RIMC_MasterConfig_t master_conf;
    master_conf.MasterCID = RIF_CID_1;
    master_conf.SecPriv   = RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV;
    HAL_RIF_RIMC_ConfigMasterAttributes(RIF_MASTER_INDEX_NPU, &master_conf);
    HAL_RIF_RISC_SetSlaveSecureAttributes(RIF_RISC_PERIPH_INDEX_NPU,
                                          RIF_ATTRIBUTE_SEC | RIF_ATTRIBUTE_PRIV);
}

/*******************************************************************************
 * NOR externe XSPI2
 ******************************************************************************/

int XSPI_NOR_Config(void)
{
    /* 4. NOR MX25UM51245G en mode octal (8 fils), double débit (DTR) */
    BSP_XSPI_NOR_Init_t flash;
    flash.InterfaceMode = MX25UM51245G_OPI_MODE;
    flash.TransferRate  = MX25UM51245G_DTR_TRANSFER;

    if (BSP_XSPI_NOR_Init(0, &flash) != BSP_ERROR_NONE)
    {
        printf("ERROR: BSP_XSPI_NOR_Init failed.\r\n");
        return -1;
    }

    /* 5. Mode memory-mapped : la NOR devient lisible comme de la RAM à
     *    partir de 0x70000000 (poids du réseau à 0x70380000). */
    if (BSP_XSPI_NOR_EnableMemoryMappedMode(0) != BSP_ERROR_NONE)
    {
        printf("ERROR: BSP_XSPI_NOR_EnableMemoryMappedMode failed.\r\n");
        return -1;
    }

    return 0;
}

/*******************************************************************************
 * Pare-feux mémoire (RISAF)
 ******************************************************************************/

/** @brief Taille de l'espace adressable couvert par un RISAF donné. */
static uint32_t get_risaf_max_addr(const RISAF_TypeDef *risaf)
{
    if (risaf == RISAF2_S)  { return RISAF2_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF3_S)  { return RISAF3_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF4_S)  { return RISAF4_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF5_S)  { return RISAF5_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF6_S)  { return RISAF6_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF7_S)  { return RISAF7_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF8_S)  { return RISAF8_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF12_S) { return RISAF12_LIMIT_ADDRESS_SPACE_SIZE; }
    if (risaf == RISAF15_S) { return RISAF15_LIMIT_ADDRESS_SPACE_SIZE; }
    return 0U;
}

/**
 * @brief  Ouvre toute la mémoire derrière un RISAF en lecture/écriture pour
 *         tous les compartiments (CID), en accès secure ET non secure :
 *         deux régions qui se recouvrent, une par niveau de sécurité.
 */
static void set_risaf_default(RISAF_TypeDef *risaf)
{
    RISAF_BaseRegionConfig_t conf;
    conf.StartAddress   = 0x0U;
    conf.EndAddress     = get_risaf_max_addr(risaf);
    conf.Filtering      = RISAF_FILTER_ENABLE;
    conf.PrivWhitelist  = RIF_CID_NONE;  /* accès privilégié ou non */
    conf.ReadWhitelist  = RIF_CID_MASK;  /* tous les CID peuvent lire */
    conf.WriteWhitelist = RIF_CID_MASK;  /* tous les CID peuvent écrire */

    conf.Secure = RIF_ATTRIBUTE_SEC;
    HAL_RIF_RISAF_ConfigBaseRegion(risaf, 0, &conf);
    conf.Secure = RIF_ATTRIBUTE_NSEC;
    HAL_RIF_RISAF_ConfigBaseRegion(risaf, 1, &conf);
}

void RISAF_Config(void)
{
    /* 6. À appeler en dernier : chaque mémoire doit déjà être horlogée. */
    set_risaf_default(RISAF2_S);   /* AXISRAM1 (application) */
    set_risaf_default(RISAF3_S);   /* AXISRAM2 */
    set_risaf_default(RISAF4_S);   /* NPU, port maître 0 */
    set_risaf_default(RISAF5_S);   /* NPU, port maître 1 */
    set_risaf_default(RISAF6_S);   /* AXISRAM3..6 (activations du NPU) */
    set_risaf_default(RISAF7_S);   /* FLEXMEM */
    set_risaf_default(RISAF8_S);   /* cache du NPU */
    set_risaf_default(RISAF15_S);  /* configuration du cache du NPU */
    set_risaf_default(RISAF12_S);  /* XSPI2 : NOR @ 0x70000000 (poids) */
    /* Pas de RISAF11 (XSPI1 / PSRAM) : absente sur la Nucleo. */
}
