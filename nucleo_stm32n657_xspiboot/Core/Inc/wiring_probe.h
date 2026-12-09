/**
 * @file    wiring_probe.h
 * @brief   Détection automatique du câblage de la souris (FXLS8974) sur CN3.
 *
 * @details Au démarrage, essaie toutes les affectations SCK / MISO / MOSI / CS
 *          possibles sur les broches GPIO candidates de CN3 jusqu'à lire
 *          WHO_AM_I = 0x86, puis met à jour g_accel_pins (board.h). Le
 *          firmware fonctionne alors quel que soit l'ordre des fils de
 *          signal. Si VDD/GND de la souris ne sont pas sur les bonnes
 *          broches, essaie aussi d'alimenter la souris par une GPIO.
 */
#ifndef WIRING_PROBE_H
#define WIRING_PROBE_H

#include <stdint.h>

/*!
 * @brief Cherche le capteur et met à jour g_accel_pins.
 * @return 1 si le capteur répond (WHO_AM_I = 0x86), 0 sinon.
 */
int wiring_probe_run(void);

/*!
 * @brief À appeler juste avant fxls8974_init() : mémorise l'état des
 *        broches libres (INT1 au repos = haut).
 */
void wiring_probe_int1_before(void);

/*!
 * @brief À appeler juste après fxls8974_init() : la broche passée de 1 à 0
 *        (data-ready actif bas) est INT1 ; met à jour g_accel_pins.int1.
 */
void wiring_probe_int1_after(void);

#endif /* WIRING_PROBE_H */
