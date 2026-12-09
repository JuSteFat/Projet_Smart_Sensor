/**
 * @file    boot_led.h
 * @brief   Repères de démarrage sur les LED de la NUCLEO-N657X0-Q.
 *
 * Diagnostic du boot NOR sans console ni débogueur : registres bruts
 * (utilisable dans le FSBL, sans HAL, et dans l'app avant les horloges).
 * LED actives à l'état bas : LD1 = PG8, LD2 = PG10, LD3 = PG0.
 *
 * Lecture de l'état final des LED :
 *   aucune         : le FSBL n'a jamais démarré (BootROM / en-tête)
 *   LD1 seule      : FSBL bloqué (lecture XSPI1 ou taille de l'app)
 *   LD1 + LD2      : FSBL a sauté vers l'app, mais main() jamais atteint
 *   LD2 seule      : app démarrée, bloquée dans SystemClock_Config()
 *   LD2 + LD3      : horloges OK, bloquée dans board_init() / timer_init()
 *   LD3 seule      : board_init() OK, la console devrait fonctionner
 */
#ifndef BOOT_LED_H
#define BOOT_LED_H

#include "stm32n657xx.h"

#define BOOT_LED1 8U   /* PG8  */
#define BOOT_LED2 10U  /* PG10 */
#define BOOT_LED3 0U   /* PG0  */

static inline void boot_led_init(void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOGEN;
    (void)RCC->AHB4ENR;
    /* LED éteintes (niveau haut) avant de passer les broches en sortie. */
    GPIOG->BSRR = (1UL << BOOT_LED1) | (1UL << BOOT_LED2) | (1UL << BOOT_LED3);
    GPIOG->MODER = (GPIOG->MODER
                    & ~((3UL << (2U * BOOT_LED1)) | (3UL << (2U * BOOT_LED2)) |
                        (3UL << (2U * BOOT_LED3))))
                   | (1UL << (2U * BOOT_LED1)) | (1UL << (2U * BOOT_LED2)) |
                     (1UL << (2U * BOOT_LED3));
}

static inline void boot_led_on(uint32_t pin)  { GPIOG->BSRR = 1UL << (pin + 16U); }
static inline void boot_led_off(uint32_t pin) { GPIOG->BSRR = 1UL << pin; }

#endif /* BOOT_LED_H */
