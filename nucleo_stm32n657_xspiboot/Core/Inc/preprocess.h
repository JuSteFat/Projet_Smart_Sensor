/**
 * @file    preprocess.h
 * @brief   Prétraitement d'une séquence X/Y brute avant l'inférence NPU.
 *
 * @details Portage C, à l'identique, de preprocess_sequence() de
 *          ml/poc_autokeras.py (pipeline utilisé à l'entraînement) :
 *            1. strip_zero_padding
 *            2. trim_quiet_margins (seuil 0.12 * p95, marge 2 %)
 *            3. lowpass_moving_average (fenêtre impaire adaptative)
 *            4. resample_sequence (interpolation linéaire vers PREPROC_SEQ_LEN)
 *            5. normalize_sample (retrait DC + norme RMS commune X/Y)
 *          puis quantification int8 : clip(round(v / scale + zero_point)).
 *
 *          Module sans dépendance matérielle : il compile aussi sur PC
 *          (tools/preprocess_check.py compare sa sortie à celle de Python).
 *          Les arrondis suivent numpy (arrondi au pair le plus proche,
 *          rint()).
 */

#ifndef PREPROCESS_H
#define PREPROCESS_H

#include <stdint.h>

#if defined(__cplusplus)
extern "C" {
#endif

/*! Longueur de la séquence en entrée du réseau (SEQ_LEN côté Python). */
#define PREPROC_SEQ_LEN 128U

/*! Nombre d'axes (X, Y). */
#define PREPROC_CHANNELS 2U

/*! Nombre maximal d'échantillons bruts acceptés (>= APP_LIST_SIZE). */
#define PREPROC_MAX_SAMPLES 4096U

/**
 * @brief Prétraite une séquence brute (unités capteur) en float.
 *
 * @param x    Échantillons X bruts.
 * @param y    Échantillons Y bruts.
 * @param n    Nombre d'échantillons valides (1..PREPROC_MAX_SAMPLES).
 * @param out  Sortie (PREPROC_SEQ_LEN x PREPROC_CHANNELS), canal en
 *             dernier : out[t * 2 + 0] = X, out[t * 2 + 1] = Y.
 * @return 0 si OK, -1 si n est invalide.
 */
int preprocess_sequence_f32(const int16_t *x, const int16_t *y, uint32_t n,
                            float out[PREPROC_SEQ_LEN * PREPROC_CHANNELS]);

/**
 * @brief Quantifie la sortie float en int8 (paramètres du tenseur d'entrée).
 *
 * @param in         PREPROC_SEQ_LEN * PREPROC_CHANNELS valeurs float.
 * @param scale      Échelle du tenseur d'entrée.
 * @param zero_point Zéro du tenseur d'entrée.
 * @param out        PREPROC_SEQ_LEN * PREPROC_CHANNELS valeurs int8.
 */
void preprocess_quantize_s8(const float *in, float scale, int32_t zero_point,
                            int8_t *out);

#if defined(__cplusplus)
}
#endif

#endif /* PREPROCESS_H */
