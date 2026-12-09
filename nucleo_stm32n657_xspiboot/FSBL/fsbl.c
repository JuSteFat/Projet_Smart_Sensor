/**
  ******************************************************************************
  * @file    fsbl.c
  * @brief   First Stage Boot Loader (FSBL) pour la STM32N657 de la
  *          NUCLEO-N657X0-Q - boot sNOR, bare-metal (sans HAL).
  *
  *  Chaîne de boot :
  *    1. La BootROM (jumpers BOOT0/BOOT1 sur 1-2) lit l'image FSBL à
  *       l'offset 0 de la NOR. L'en-tête (0x400 octets) est généré par
  *       STM32_SigningTool_CLI (-hv 2.3 -align, cf. Makefile). Elle copie
  *       l'image en AXI SRAM2 (en-tête à 0x34180000, code à 0x34180400) et
  *       saute au Reset_Handler.
  *    2. L'application (build/Project.bin) est INCLUSE dans l'image du FSBL
  *       (FSBL/app_blob.s, .incbin) : la BootROM l'a donc déjà chargée en
  *       SRAM avec le FSBL. Le FSBL la recopie simplement à 0x34000000
  *       (AXI SRAM1) puis saute à sa table des vecteurs.
  *
  *  Pourquoi ne pas lire l'app dans la NOR ? La première version relisait
  *  l'app via XSPI1 (registres bruts) : elle restait bloquée sur la carte,
  *  sans débogueur possible en boot NOR. Laisser la BootROM tout charger
  *  supprime cet accès. L'application initialise ensuite elle-même XSPI2
  *  (BSP Nucleo) pour lire les poids NPU à 0x70380000.
  *
  *  Limite : FSBL + app doivent tenir dans 0x34180400..0x34200000 (511 Ko) ;
  *  l'édition de liens échoue sinon.
  *
  *  Repères LED (Core/Inc/boot_led.h) : LD7 bleue (PG8) = FSBL démarré,
  *  LD5 rouge (PG10) = saut vers l'app.
  ******************************************************************************
  */

#include "stm32n657xx.h"   /* pulls in core_cm55.h (CMSIS core + M-profile cache) */
#include "../Core/Inc/boot_led.h"  /* repères de diagnostic du boot NOR */

#define FSBL_ERR_NONE            0U
#define FSBL_ERR_APP_SIZE_BAD    2U  /* app vide ou trop grande               */

#define APP_SIZE_MIN             64U
#define APP_SIZE_MAX             0xF0000U   /* garde 64 Ko pour la pile de l'app */

/* Destination de l'application : AXI SRAM1, alias sécurisé (l'app tourne Secure) */
#define APP_BASE                 0x34000000UL

/* Bornes de l'application incluse (FSBL/app_blob.s). */
extern const uint8_t app_blob_start[];
extern const uint8_t app_blob_end[];
extern const uint32_t g_pfnVectors[];

/** Code d'erreur, non nul après un échec (le FSBL s'arrête alors en WFE). */
__attribute__((used)) volatile uint32_t fsbl_error = FSBL_ERR_NONE;

static void fsbl_halt(uint32_t code)
{
  fsbl_error = code;
  __disable_irq();
  for (;;) { __WFE(); }
}

/**
  * @brief  Saut vers l'application : MSP et PC lus dans sa table des vecteurs
  *         ([0] = MSP initial, [4] = Reset_Handler).
  */
static void fsbl_jump_app(uint32_t base)
{
  __asm volatile (
    "ldr r1, [%0]       \n"
    "ldr r2, [%0, #4]   \n"
    "msr msp, r1        \n"
    "bx  r2             \n"
    :
    : "r" (base)
    : "r1", "r2", "memory"
  );
}

void fsbl_main(void)
{
  const uint32_t *src = (const uint32_t *)app_blob_start;
  uint32_t *dst = (uint32_t *)APP_BASE;
  uint32_t app_size = (uint32_t)(app_blob_end - app_blob_start);
  uint32_t nwords;
  uint32_t i;

  /* La BootROM peut laisser VTOR sur sa propre table : la corriger avant
     toute exception. */
  __disable_irq();
  SCB->VTOR = (uint32_t)g_pfnVectors;  /* table des vecteurs du FSBL (0x34180400) */
  __DSB();
  __ISB();

  fsbl_error = FSBL_ERR_NONE;

  boot_led_init();
  boot_led_on(BOOT_LED1);             /* repère : FSBL démarré */

  /* AXI SRAM1 (destination) horlogée - idempotent. */
  RCC->MEMENR |= 0x00000080U;         /* AXISRAM1EN (bit 7) */

  if ((app_size < APP_SIZE_MIN) || (app_size > APP_SIZE_MAX)) {
    fsbl_halt(FSBL_ERR_APP_SIZE_BAD);
  }

  /* Copie SRAM2 -> SRAM1, mot par mot (app_blob_start est aligné sur 4). */
  nwords = (app_size + 3U) / 4U;
  for (i = 0U; i < nwords; i++) {
    dst[i] = src[i];
  }

  /* Maintenance des caches : vider le DCache s'il est actif (état laissé
     par la BootROM), puis invalider l'ICache avant d'exécuter le code copié. */
  __DSB();
  if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U) {
    SCB_CleanInvalidateDCache();
  }
  SCB_InvalidateICache();
  __ISB();

  boot_led_on(BOOT_LED2);             /* repère : app copiée, saut */
  fsbl_jump_app(APP_BASE);

  for (;;) { __WFE(); }
}

/*
 * Stubs newlib : le FSBL n'utilise pas stdio, mais crt0/libc référencent ces
 * appels système. Les définir ici évite les avertissements libnosys
 * ("_xxx is not implemented and will always fail") qu'Eclipse CDT compte
 * comme des erreurs de build. Ils sont éliminés par --gc-sections.
 */
int _close(int file) { (void)file; return -1; }
int _lseek(int file, int ptr, int dir) { (void)file; (void)ptr; (void)dir; return 0; }
int _read(int file, char *ptr, int len) { (void)file; (void)ptr; (void)len; return 0; }
int _write(int file, const char *ptr, int len) { (void)file; (void)ptr; return len; }
