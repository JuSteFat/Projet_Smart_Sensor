/**
  ******************************************************************************
  * @file    stm32n6xx_it.c
  * @brief   Interrupt Service Routines for the smart sensor application.
  *
  * @details Only the exceptions are handled here. The application runs in
  *          pure polling mode (no USART2/SPI3/EXTI IRQs are enabled), so no
  *          peripheral IRQ handler is defined: the weak aliases in the
  *          startup file map them to Default_Handler.
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32n6xx_it.h"
#include <stdio.h>
#include "stm32n6xx.h"

/**
  * @brief  Affiche sur la console l'état d'une faute puis bloque.
  *         frame = pile empilée par le cœur : R0-R3, R12, LR, PC, xPSR.
  *         Le PC empilé donne l'instruction fautive : la retrouver avec
  *         arm-none-eabi-addr2line -e build/Project.elf <PC>.
  */
void fault_report(const char *name, const uint32_t *frame)
{
  printf("\r\n*** %s ***\r\n", name);
  printf("PC=0x%08lx LR=0x%08lx xPSR=0x%08lx\r\n",
         (unsigned long)frame[6], (unsigned long)frame[5], (unsigned long)frame[7]);
  printf("CFSR=0x%08lx HFSR=0x%08lx BFAR=0x%08lx MMFAR=0x%08lx\r\n",
         (unsigned long)SCB->CFSR, (unsigned long)SCB->HFSR,
         (unsigned long)SCB->BFAR, (unsigned long)SCB->MMFAR);
  while (1)
  {
  }
}

/* Récupère la pile active (MSP ou PSP selon EXC_RETURN) et appelle fault_report. */
#define FAULT_HANDLER(handler, label)                         \
  __attribute__((naked)) void handler(void)                   \
  {                                                           \
    __asm volatile (                                          \
      "tst lr, #4      \n"                                    \
      "ite eq          \n"                                    \
      "mrseq r1, msp   \n"                                    \
      "mrsne r1, psp   \n"                                    \
      "ldr r0, =" #handler "_name \n"                         \
      "b fault_report  \n");                                  \
  }                                                           \
  const char handler##_name[] = label;

/******************************************************************************/
/*            Cortex-M55 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
FAULT_HANDLER(HardFault_Handler, "HardFault")

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
FAULT_HANDLER(MemManage_Handler, "MemManage")

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
FAULT_HANDLER(BusFault_Handler, "BusFault")

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
FAULT_HANDLER(UsageFault_Handler, "UsageFault")

/**
  * @brief  This function handles Secure Fault exception.
  * @param  None
  * @retval None
  */
void SecureFault_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
void SVC_Handler(void)
{
}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
void PendSV_Handler(void)
{
  while (1)
  {
  }
}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
  HAL_IncTick();
}

/******************************************************************************/
/*               STM32N6xx Peripherals Interrupt Handlers                     */
/*   None used: the application polls the button, the UART and the SPI.       */
/******************************************************************************/
