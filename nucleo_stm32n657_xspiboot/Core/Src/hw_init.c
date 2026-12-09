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

#include "main.h"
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

#if APP_DEBUG
/* Diagnostic NOR (boot NOR uniquement : en mode dev tout marche).
 * Affiche l'état laissé par la BootROM / le BSP, puis envoie des commandes
 * XSPI2 « à la main » : si même une instruction seule (sans donnée) ne se
 * termine pas (TCF jamais levé), le périphérique n'a pas d'horloge noyau ;
 * si elle se termine, le problème est côté broches / mémoire. */
static int nor_raw_cmd(uint8_t instr, int read_id)
{
    XSPI2->CR |= XSPI_CR_ABORT;
    for (volatile uint32_t t = 0U; (t < 1000000U) && (XSPI2->CR & XSPI_CR_ABORT); t++) { }
    XSPI2->FCR = 0x1FU;
    XSPI2->CR = (XSPI2->CR & ~XSPI_CR_FMODE) | (read_id ? XSPI_CR_FMODE_0 : 0U) | XSPI_CR_EN;
    XSPI2->TCR = 0U;
    if (read_id)
    {
        XSPI2->DLR = 2U;
        XSPI2->CCR = (1U << XSPI_CCR_IMODE_Pos) | (1U << XSPI_CCR_DMODE_Pos);
    }
    else
    {
        XSPI2->CCR = (1U << XSPI_CCR_IMODE_Pos);
    }
    XSPI2->IR = instr;
    uint32_t t;
    for (t = 0U; (t < 2000000U) && !(XSPI2->SR & XSPI_SR_TCF); t++) { }
    uint32_t sr = XSPI2->SR;
    uint32_t id = (read_id && (sr & XSPI_SR_TCF)) ? XSPI2->DR : 0U; /* lire DR sans donnée bloque le bus */
    printf("  raw 0x%02x : %s SR=0x%lx%s", instr, (sr & XSPI_SR_TCF) ? "TERMINE" : "BLOQUE",
           (unsigned long)sr, read_id ? "" : "\r\n");
    if (read_id)
    {
        printf(" ID=0x%06lx (attendu c2 80 3a)\r\n", (unsigned long)(id & 0xFFFFFFU));
    }
    XSPI2->FCR = 0x1FU;
    return (sr & XSPI_SR_TCF) ? 0 : -1;
}

static void nor_diag(void)
{
    printf("DIAG NOR: CCIPR6=0x%08lx AHB5ENR=0x%08lx\r\n",
           (unsigned long)RCC->CCIPR6, (unsigned long)RCC->AHB5ENR);
    printf("DIAG NOR: GPION MODER=0x%08lx AFRL=0x%08lx AFRH=0x%08lx LCKR=0x%08lx\r\n",
           (unsigned long)GPION->MODER, (unsigned long)GPION->AFR[0],
           (unsigned long)GPION->AFR[1], (unsigned long)GPION->LCKR);
    printf("DIAG NOR: GPION SEC=0x%08lx PRIV=0x%08lx DELAY=0x%08lx/0x%08lx ADV=0x%08lx/0x%08lx\r\n",
           (unsigned long)GPION->SECCFGR, (unsigned long)GPION->PRIVCFGR,
           (unsigned long)GPION->DELAYR[0], (unsigned long)GPION->DELAYR[1],
           (unsigned long)GPION->ADVCFGR[0], (unsigned long)GPION->ADVCFGR[1]);
    printf("DIAG NOR: XSPI2 CR=0x%08lx DCR1=0x%08lx DCR2=0x%08lx SR=0x%08lx CCR=0x%08lx\r\n",
           (unsigned long)XSPI2->CR, (unsigned long)XSPI2->DCR1,
           (unsigned long)XSPI2->DCR2, (unsigned long)XSPI2->SR, (unsigned long)XSPI2->CCR);
    printf("DIAG NOR: horloge HCLK\r\n");
    (void)nor_raw_cmd(0x66U, 0);
    (void)nor_raw_cmd(0x9FU, 1);
    RCC_PeriphCLKInitTypeDef c = {0};
    c.PeriphClockSelection = RCC_PERIPHCLK_XSPI2;
    c.Xspi2ClockSelection  = RCC_XSPI2CLKSOURCE_CLKP;
    (void)HAL_RCCEx_PeriphCLKConfig(&c);
    printf("DIAG NOR: horloge CLKP (%lu Hz)\r\n",
           (unsigned long)HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_XSPI2));
    (void)nor_raw_cmd(0x66U, 0);
    (void)nor_raw_cmd(0x9FU, 1);
}
#endif

int XSPI_NOR_Config(void)
{
    /* Horloge noyau de XSPI2 : le BSP ne la choisit pas. En mode dev elle
     * vaut HCLK (100 MHz, valeur de reset) et la NOR fonctionne. En boot
     * NOR, la BootROM laisse une autre source (IC3/IC4 sur une PLL que
     * SystemClock_Config() vient de reprogrammer) et BSP_XSPI_NOR_Init()
     * échouait par timeout. On impose donc HCLK dans les deux cas. */
#if APP_DEBUG
    printf("XSPI2: horloge laissée par la BootROM = %lu Hz\r\n",
           (unsigned long)HAL_RCCEx_GetPeriphCLKFreq(RCC_PERIPHCLK_XSPI2));
#endif
    RCC_PeriphCLKInitTypeDef xspi_clk = {0};
    xspi_clk.PeriphClockSelection = RCC_PERIPHCLK_XSPI2;
    xspi_clk.Xspi2ClockSelection  = RCC_XSPI2CLKSOURCE_HCLK;
    if (HAL_RCCEx_PeriphCLKConfig(&xspi_clk) != HAL_OK)
    {
        printf("ERROR: XSPI2 clock config failed.\r\n");
        return -1;
    }

    /* Remise à zéro de XSPI1, XSPI2 et du multiplexeur d'E/S XSPIM.
     *
     * En boot NOR, la BootROM lit la NOR avec XSPI1 (horloge XSPI1 laissée
     * active) via XSPIM. XSPI2 passe aussi par XSPIM pour atteindre les
     * broches de la NOR, et attend son accord avant chaque transaction.
     * Un reset RCC n'agit que si l'horloge du périphérique tourne : celui
     * de SystemInit() et l'ancien reset fait ici (horloge XSPIM coupée)
     * restaient sans effet, XSPIM gardait l'état de la BootROM et XSPI2
     * restait BUSY dès la 1re commande (diagnostic du 09/12 : même une
     * instruction seule ne se termine pas). Séquence de l'exemple ST SNS
     * (FSBL STM32N6570-DK) : horloges d'abord, puis reset. */
    __HAL_RCC_XSPI1_CLK_ENABLE();
    __HAL_RCC_XSPI2_CLK_ENABLE();
    __HAL_RCC_XSPIM_CLK_ENABLE();
    __HAL_RCC_XSPI1_FORCE_RESET();
    __HAL_RCC_XSPI2_FORCE_RESET();
    __HAL_RCC_XSPIM_FORCE_RESET();
    __HAL_RCC_XSPI1_RELEASE_RESET();
    __HAL_RCC_XSPI2_RELEASE_RESET();
    __HAL_RCC_XSPIM_RELEASE_RESET();
    __HAL_RCC_XSPI1_CLK_DISABLE();

    /* Cellule de compensation des E/S 1,8 V de la NOR (VDDIO3), comme ST. */
    __HAL_RCC_SYSCFG_CLK_ENABLE();
    HAL_SYSCFG_EnableVDDIO3CompensationCell();

    /* 4. NOR MX25UM51245G en octal (8 fils) double débit (DTR).
     *
     *    Diagnostic en cours (boot NOR uniquement, BUSY dès la 1re
     *    commande ; 300 ms d'attente et LSE on/off n'y changeaient rien) :
     *      A : horloge noyau HCLK (+ nor_diag() si échec) ;
     *      B : horloge noyau CLKP ;
     *      C : HCLK + délais / réglages avancés des broches PN remis à 0. */
#if APP_DEBUG
    printf("XSPI2: AHB5ENR=0x%08lx XSPIM_CR=0x%08lx SVMCR3=0x%08lx DBPCR=0x%08lx\r\n",
           (unsigned long)RCC->AHB5ENR, (unsigned long)XSPIM->CR,
           (unsigned long)PWR->SVMCR3, (unsigned long)PWR->DBPCR);
#endif
    int ok = 0;
    for (unsigned attempt = 0U; (attempt < 3U) && !ok; attempt++)
    {
        if (attempt == 1U)
        {
            /* B : horloge noyau CLKP au lieu de HCLK. */
            RCC_PeriphCLKInitTypeDef c = {0};
            c.PeriphClockSelection = RCC_PERIPHCLK_XSPI2;
            c.Xspi2ClockSelection  = RCC_XSPI2CLKSOURCE_CLKP;
            (void)HAL_RCCEx_PeriphCLKConfig(&c);
        }
        else if (attempt == 2U)
        {
            /* C : HCLK, et réglages avancés des broches (délais, DQS)
             * éventuellement laissés par la BootROM remis à zéro. */
            (void)HAL_RCCEx_PeriphCLKConfig(&xspi_clk);
            __HAL_RCC_GPION_CLK_ENABLE();
            GPION->DELAYR[0] = 0U;
            GPION->DELAYR[1] = 0U;
            GPION->ADVCFGR[0] = 0U;
            GPION->ADVCFGR[1] = 0U;
        }

        BSP_XSPI_NOR_Init_t flash;
        flash.InterfaceMode = MX25UM51245G_OPI_MODE;
        flash.TransferRate  = MX25UM51245G_DTR_TRANSFER;

        int32_t nor_ret = BSP_XSPI_NOR_Init(0, &flash);
        if (nor_ret == BSP_ERROR_NONE)
        {
            /* Pas de BSP_XSPI_NOR_ReadID() ici : en DTR il lit 3 octets
             * (nombre impair, invalide en double débit) et laisse XSPI2
             * BUSY, ce qui faisait échouer le passage en memory-mapped. */
            printf("XSPI2: NOR OPI DTR OK (tentative %c)\r\n", 'A' + (int)attempt);
            ok = 1;
        }
        else
        {
            printf("ERROR: NOR tentative %c failed (ret=%ld, ErrorCode=0x%lx, "
                   "SR=0x%lx, CR=0x%lx)\r\n", 'A' + (int)attempt, (long)nor_ret,
                   (unsigned long)hxspi_nor[0].ErrorCode,
                   (unsigned long)XSPI2->SR, (unsigned long)XSPI2->CR);
#if APP_DEBUG
            if (attempt == 0U)
            {
                nor_diag();
            }
#endif
            /* Repartir d'un périphérique propre avant l'essai suivant. */
            (void)BSP_XSPI_NOR_DeInit(0);
            __HAL_RCC_XSPI2_CLK_ENABLE();
            __HAL_RCC_XSPIM_CLK_ENABLE();
            __HAL_RCC_XSPI2_FORCE_RESET();
            __HAL_RCC_XSPIM_FORCE_RESET();
            __HAL_RCC_XSPI2_RELEASE_RESET();
            __HAL_RCC_XSPIM_RELEASE_RESET();
        }
    }
    if (!ok)
    {
        printf("ERROR: BSP_XSPI_NOR_Init failed.\r\n");
        return -1;
    }

    /* 5. Mode memory-mapped : la NOR devient lisible comme de la RAM à
     *    partir de 0x70000000 (poids du réseau à 0x70380000). */
    if (BSP_XSPI_NOR_EnableMemoryMappedMode(0) != BSP_ERROR_NONE)
    {
        printf("ERROR: BSP_XSPI_NOR_EnableMemoryMappedMode failed "
               "(ErrorCode=0x%lx, SR=0x%lx, CR=0x%lx)\r\n",
               (unsigned long)hxspi_nor[0].ErrorCode,
               (unsigned long)XSPI2->SR, (unsigned long)XSPI2->CR);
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
