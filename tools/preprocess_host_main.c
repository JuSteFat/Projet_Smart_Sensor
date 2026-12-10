/*
 * Programme PC de test du prétraitement firmware (Core/Src/preprocess.c).
 * Pour chaque CSV (X,Y) passé en argument, affiche une ligne :
 *   <fichier> TAB <256 valeurs int8>
 * Utilisé par tools/preprocess_check.py.
 */
#include <stdio.h>
#include <stdlib.h>
#include "preprocess.h"

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "usage: %s <scale> <zero_point> <csv>...\n", argv[0]);
        return 1;
    }
    float scale = strtof(argv[1], NULL);
    int zp = atoi(argv[2]);
    static int16_t x[PREPROC_MAX_SAMPLES], y[PREPROC_MAX_SAMPLES];
    float f[PREPROC_SEQ_LEN * PREPROC_CHANNELS];
    int8_t q[PREPROC_SEQ_LEN * PREPROC_CHANNELS];

    for (int a = 3; a < argc; a++) {
        FILE *fp = fopen(argv[a], "r");
        if (!fp) { perror(argv[a]); return 1; }
        char line[128];
        uint32_t n = 0;
        if (!fgets(line, sizeof line, fp)) { fclose(fp); return 1; } /* en-tête */
        int vx, vy;
        while (n < PREPROC_MAX_SAMPLES && fscanf(fp, "%d,%d", &vx, &vy) == 2) {
            x[n] = (int16_t)vx; y[n] = (int16_t)vy; n++;
        }
        fclose(fp);
        if (preprocess_sequence_f32(x, y, n, f) != 0) {
            fprintf(stderr, "%s: erreur\n", argv[a]); return 1;
        }
        preprocess_quantize_s8(f, scale, zp, q);
        printf("%s\t", argv[a]);
        for (unsigned i = 0; i < PREPROC_SEQ_LEN * PREPROC_CHANNELS; i++) printf("%s%d", i ? " " : "", q[i]);
        printf("\n");
    }
    return 0;
}
