/**
  ******************************************************************************
  * @file    fsbl_startup.s
  * @brief   Minimal FSBL startup: vector table + Reset_Handler (Cortex-M55)
  *
  * The BootROM jumps to the entry point declared in the FSBL image header:
  * 0x34108004 = Reset_Handler below. r0 contains the boot context; it is
  * ignored. The MSP is set explicitly to the top of the download buffer
  * (0x34180000) so the FSBL works whatever the BootROM left in the stack
  * register. Interrupts stay disabled until the jump to the application.
  *
  * Note: symbols are referenced without `| 1` - the .thumb state already
  * embeds the Thumb bit (same convention as startup_stm32n657xx.s).
  ******************************************************************************
  */

  .syntax unified
  .arch armv8.1-m.main
  .fpu softvfp
  .thumb

  /* Vector table: MUST be placed at the FSBL load address (0x34108000) */
  .section .isr_vector, "a", %progbits
  .global g_pfnVectors
  .type g_pfnVectors, %object
  .size g_pfnVectors, .-g_pfnVectors

g_pfnVectors:
  .word _estack              /* [0]  initial MSP (top of download buffer) */
  .word Reset_Handler        /* [1]  initial PC (Thumb bit embedded)      */
  .word Default_Handler      /* [2]  NMI                                  */
  .word Default_Handler      /* [3]  HardFault                            */
  .word Default_Handler      /* [4]  MemManage                            */
  .word Default_Handler      /* [5]  BusFault                             */
  .word Default_Handler      /* [6]  UsageFault                           */
  .word Default_Handler      /* [7]  Reserved                             */

  .section .text.Reset_Handler, "ax", %progbits
  .thumb_func
  .global Reset_Handler
  .type Reset_Handler, %function
Reset_Handler:
  ldr   r0, =_estack
  msr   msp, r0
  bl    fsbl_main
  b     .                    /* not expected to return */
  .size Reset_Handler, . - Reset_Handler

  .section .text.Default_Handler, "ax", %progbits
  .thumb_func
  .global Default_Handler
  .type Default_Handler, %function
Default_Handler:
  b .
  .size Default_Handler, . - Default_Handler
