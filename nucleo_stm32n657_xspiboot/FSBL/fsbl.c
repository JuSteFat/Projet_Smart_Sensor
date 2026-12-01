/**
  ******************************************************************************
  * @file    fsbl.c
  * @brief   First Stage Boot Loader (FSBL) for the STM32N657 on the
  *          NUCLEO-N657X0-Q board - XSPI sNOR boot, bare-metal (no HAL).
  *
  *  Boot chain (UM3234 Rev 2):
  *    1. After any reset the BootROM (0x08000000) runs. With the default
  *       jumpers (JP1/JP2 1-2 = BOOT0/BOOT1 low, boot config 6 = sNOR on
  *       XSPIM_P2) it reads this image from the NOR flash offset 0x000000,
  *       checks the 512-byte header, loads the payload into the SECURE
  *       download buffer (0x34108000) and jumps to the entry point declared
  *       in the header (0x34108004 = Reset_Handler).
  *    2. This FSBL re-initializes XSPI1 (same settings as the BootROM,
  *       UM3234 Table 14), reads the application section at NOR offset
  *       0x00100000 - [u32 LE size][app.bin] - into AXI SRAM1 (0x34000000)
  *       and jumps to the application vector table.
  *    3. The application (main.c, linked at 0x34000000) runs Secure, exactly
  *       as in the previous SWD-loaded version.
  *
  *  NOR layout (64 MB sNOR on XSPIM_P2, 24-bit addressing):
  *     0x000000  FSBL image   : 512 B header + payload (32 B aligned)
  *     0x00100000  APP section : [u32 LE app_size][app.bin]
  *     0x00380000  NPU weights : programmed separately (CubeProgrammer),
  *                               never touched by the FSBL
  *
  *  Secure boot: the board is CLOSED-UNLOCKED (development). The header
  *  "image checksum" field is left at 0 and the secure-boot check fails,
  *  but per UM3234 the BootROM "continues the process" and the image boots.
  *
  *  On any failure the FSBL halts with `fsbl_error` set (codes below);
  *  inspect it with the debugger - the core is still in the download buffer
  *  so you can read registers / set breakpoints.
  ******************************************************************************
  */

#include "stm32n657xx.h"   /* pulls in core_cm55.h (CMSIS core + M-profile cache) */

/* ------------------------------------------------------------------ */
/* Error codes (read `fsbl_error` from the debugger)                   */
/* ------------------------------------------------------------------ */
#define FSBL_ERR_NONE            0U
#define FSBL_ERR_APP_SIZE_READ   1U  /* XSPI read of the size field failed      */
#define FSBL_ERR_APP_SIZE_BAD    2U  /* size field 0xFFFFFFFF / out of range   */
#define FSBL_ERR_APP_COPY        3U  /* XSPI read failed during the copy       */

#define FSBL_XSPI_TIMEOUT        1000000U   /* poll iterations before giving up */

/* NOR offsets */
#define NOR_APP_OFF              0x00100000U
#define APP_SIZE_MIN             64U
#define APP_SIZE_MAX             0xF0000U   /* keep a 64 KB margin for the app stack */

/* Application destination: AXI SRAM1, secure alias (app runs Secure) */
#define APP_BASE                 0x34000000UL

/** Error code, non-zero after any failure (the FSBL then halts in WFE loop). */
__attribute__((used)) volatile uint32_t fsbl_error = FSBL_ERR_NONE;

static void fsbl_halt(uint32_t code)
{
  fsbl_error = code;
  __disable_irq();
  for (;;) { __WFE(); }
}

/**
  * @brief  Read one 32-bit word from the sNOR via XSPI1 (indirect-read mode).
  *         DLR holds the word count - 1, so one word => DLR = 0. Writing the
  *         address register (AR) starts the transfer; completion is flagged
  *         by TCF in SR.
  * @param  nor_addr  byte address inside the flash
  * @param  value     [out] the word read from DR
  * @retval 0 on success, -1 on TCF timeout, -2 on transfer/timeout error flag
  */
static int32_t fsbl_xspi_read32(uint32_t nor_addr, uint32_t *value)
{
  uint32_t to = 0U;

  XSPI1->FCR = XSPI_FCR_CTCF;          /* clear any stale TCF first          */
  XSPI1->DLR = 0U;                     /* 1 word (count - 1)                */
  XSPI1->AR  = nor_addr;               /* kicks the transfer                */

  while ((XSPI1->SR & XSPI_SR_TCF) == 0U) {
    if (++to > FSBL_XSPI_TIMEOUT) {
      return -1;
    }
  }
  if ((XSPI1->SR & (XSPI_SR_TEF | XSPI_SR_TOF)) != 0U) {
    XSPI1->FCR = XSPI_FCR_CTCF;
    return -2;
  }

  *value = XSPI1->DR;
  XSPI1->FCR = XSPI_FCR_CTCF;          /* clear TCF for the next read       */
  return 0;
}

/**
  * @brief  Clock + reset + XSPI1/XSPIM configuration for the sNOR on XSPIM_P2.
  *         Register values follow UM3234 Table 14 (BootROM sNOR settings).
  *         The BootROM already enabled the clocks and configured the I/Os;
  *         the explicit reset cycle below makes the FSBL self-contained.
  */
static void fsbl_xspi1_init(void)
{
  /* 1) Clocks: XSPI1 (bit 5) + XSPIM (bit 13) on AHB5, GPIO N on AHB4. */
  RCC->AHB5ENR |= 0x00002020U;        /* XSPI1EN | XSPIMEN                */
  RCC->AHB4ENR |= 0x00002000U;        /* GPIONEN (bit 13)                 */

  /* 2) Fresh reset of XSPI1 + XSPIM (assert S bits, then release C bits). */
  RCC->AHB5RSTSR = 0x00002020U;       /* XSPI1RSTS | XSPIMRSTS            */
  RCC->AHB5RSTCR = 0x00002020U;       /* XSPI1RSTC | XSPIMRSTC            */

  /* 3) GPIO N: XSPI1_CLK PN6, XSPI1_NCS1 PN1, XSPI1_IO0 PN2, XSPI1_IO1 PN3
     -> AF9, push-pull (OTYPER left 0), pull-up. */
  GPION->MODER = 0x000020A8U;         /* pins 1,2,3,6 = AF (0b10)          */
  GPION->PUPDR = 0x000020A8U;         /* pins 1,2,3,6 = pull-up (0b10)     */
  GPION->AFR[0] = 0x90009990U;        /* pins 1,2,3,6 = AF9 (AFRL @ 0x20)  */

  /* 4) XSPI1 peripheral (configured before enabling it):
        - 2-pin SPI, standard NOR read (instruction 0x0B)
        - 24-bit address (all content lies below 16 MB)
        - prescaler 1: fXSPI = fkernel/2 (same as the BootROM)             */
  XSPI1->DCR1 = 0x001F0000U;          /* CSHT = 0, DEVSIZE = 0x1F (4 GB)   */
  XSPI1->DCR2 = 0x00000001U;          /* PRESCALER = 1                     */
  XSPI1->CCR  = 0x01002101U;          /* IMODE=1, ADMODE=1, ADSIZE=2, DMODE=1 */
  XSPI1->TCR  = 0x00000008U;          /* DCYC = 8 dummy clocks             */
  XSPI1->IR   = 0x0000000BU;          /* instruction 0x0B (NOR read)       */
  XSPIM->CR   = 0x00000002U;          /* MUXEN=0, MODE=1 (swapped: XSPI1 on XSPIM_P2) */
  XSPI1->CR   = XSPI_CR_EN | XSPI_CR_FMODE_0;  /* 0x10000001: EN + indirect-read */
}

/**
  * @brief  Jump to the application. The new MSP and the new PC are taken from
  *         the application's own vector table ([0] = initial MSP,
  *         [4] = Reset_Handler). r0 (the boot context handed over by the
  *         BootROM chain) is not propagated - the app does not use it.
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

/**
  * @brief  FSBL entry (called from Reset_Handler after the MSP is set).
  * @retval never returns: either the app is running or the core is parked
  *         in a WFE loop with fsbl_error set.
  */
void fsbl_main(void)
{
  uint32_t app_size;
  uint32_t nwords;
  uint32_t i;
  uint32_t w;
  uint32_t *dst;

  /* The BootROM may have left VTOR pointing at the boot flash (0x08000000)
     with its own vector table: fix it before any exception can occur. */
  __disable_irq();
  SCB->VTOR = 0x34108000UL;           /* FSBL vector table (download buffer) */
  __DSB();
  __ISB();

  fsbl_error = FSBL_ERR_NONE;

  /* Make sure AXI SRAM1 (application destination) is clocked - idempotent,
     the BootROM already enabled it. */
  RCC->MEMENR |= 0x00000080U;         /* AXISRAM1EN (bit 7)                 */

  fsbl_xspi1_init();

  /* ------------------------------------------------------------------ */
  /* 1) Application size: u32 LE at NOR offset 0x100000                   */
  /* ------------------------------------------------------------------ */
  if (fsbl_xspi_read32(NOR_APP_OFF, &app_size) != 0) {
    fsbl_halt(FSBL_ERR_APP_SIZE_READ);
  }
  if ((app_size == 0xFFFFFFFFU) || (app_size < APP_SIZE_MIN) ||
      (app_size > APP_SIZE_MAX)) {
    fsbl_halt(FSBL_ERR_APP_SIZE_BAD);
  }

  /* ------------------------------------------------------------------ */
  /* 2) Word-by-word copy: NOR 0x100004 .. -> 0x34000000                  */
  /* ------------------------------------------------------------------ */
  nwords = (app_size + 3U) & ~3U;
  dst = (uint32_t *)APP_BASE;
  for (i = 0U; i < nwords; i += 4U) {
    if (fsbl_xspi_read32(NOR_APP_OFF + 4U + i, &w) != 0) {
      fsbl_halt(FSBL_ERR_APP_COPY);
    }
    dst[i / 4U] = w;
  }

  /* ------------------------------------------------------------------ */
  /* 3) Cache maintenance: the DCache state is BootROM-dependent; if it   */
  /*    is on, flush the dirty lines written to SRAM1. Then invalidate    */
  /*    the ICache so the freshly copied code is fetched from memory.     */
  /* ------------------------------------------------------------------ */
  __DSB();
  if ((SCB->CCR & SCB_CCR_DC_Msk) != 0U) {
    SCB_CleanInvalidateDCache();
  }
  SCB_InvalidateICache();
  __ISB();

  /* ------------------------------------------------------------------ */
  /* 4) Jump to the application (vector table at 0x34000000)              */
  /* ------------------------------------------------------------------ */
  fsbl_jump_app(APP_BASE);

  /* not reached */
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
