/**
 * @file    preprocess.c
 * @brief   Prétraitement X/Y avant l'inférence : portage de
 *          preprocess_sequence() (ml/poc_autokeras.py).
 *
 * @details Chaque fonction reprend la fonction Python du même nom. Les
 *          calculs suivent les types numpy (float32 pour les données,
 *          float64 pour les seuils et les grilles de temps) afin que la
 *          sortie quantifiée soit identique à celle de l'entraînement.
 *          Les séquences sont stockées entrelacées : s[i * 2 + c].
 */

#include "preprocess.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

/* Tampons de travail (statiques : pas de malloc, ~80 Ko en .bss). */
static float s_buf_a[PREPROC_MAX_SAMPLES * PREPROC_CHANNELS];
static float s_buf_b[PREPROC_MAX_SAMPLES * PREPROC_CHANNELS];
static float s_tmp[PREPROC_MAX_SAMPLES];

static int cmp_float(const void *a, const void *b)
{
    float fa = *(const float *)a;
    float fb = *(const float *)b;
    return (fa > fb) - (fa < fb);
}

/** np.median d'un axe (moyenne des deux valeurs centrales si n pair). */
static float median_axis(const float *seq, uint32_t n, uint32_t c)
{
    for (uint32_t i = 0U; i < n; i++)
    {
        s_tmp[i] = seq[i * PREPROC_CHANNELS + c];
    }
    qsort(s_tmp, n, sizeof(float), cmp_float);
    if ((n % 2U) != 0U)
    {
        return s_tmp[n / 2U];
    }
    return (s_tmp[n / 2U - 1U] + s_tmp[n / 2U]) * 0.5f;
}

/** np.percentile(v, q) avec interpolation linéaire (v est trié en place). */
static double percentile_sorted(float *v, uint32_t n, double q)
{
    qsort(v, n, sizeof(float), cmp_float);
    double h = (q / 100.0) * (double)(n - 1U);
    uint32_t lo = (uint32_t)floor(h);
    if (lo + 1U >= n)
    {
        return (double)v[n - 1U];
    }
    double frac = h - (double)lo;
    return (double)v[lo] + frac * ((double)v[lo + 1U] - (double)v[lo]);
}

/**
 * strip_zero_padding : supprime les lignes (0, 0) en début et en fin.
 * @return nouvelle longueur ; *start = premier indice conservé.
 */
static uint32_t strip_zero_padding(const float *seq, uint32_t n, uint32_t *start)
{
    uint32_t first = n;
    uint32_t last = 0U;
    for (uint32_t i = 0U; i < n; i++)
    {
        if ((seq[i * 2U] != 0.0f) || (seq[i * 2U + 1U] != 0.0f))
        {
            if (first == n)
            {
                first = i;
            }
            last = i;
        }
    }
    if (first == n)
    {
        *start = 0U;     /* que des zéros : séquence inchangée */
        return n;
    }
    *start = first;
    return last - first + 1U;
}

/**
 * trim_quiet_margins : recadre sur la zone active
 * (|seq - médiane| > 0.12 * p95, plus une marge de 2 % de chaque côté).
 */
static uint32_t trim_quiet_margins(const float *seq, uint32_t n, uint32_t *start)
{
    const double threshold_ratio = 0.12;
    const double margin_frac = 0.02;

    *start = 0U;
    if (n < 16U)
    {
        return n;
    }

    float med_x = median_axis(seq, n, 0U);
    float med_y = median_axis(seq, n, 1U);

    /* Norme de chaque point centré : gardée dans s_buf_b (libre ici). */
    float *mag = s_buf_b;
    for (uint32_t i = 0U; i < n; i++)
    {
        float dx = seq[i * 2U] - med_x;
        float dy = seq[i * 2U + 1U] - med_y;
        mag[i] = sqrtf(dx * dx + dy * dy);
        s_tmp[i] = mag[i];
    }

    double p95 = percentile_sorted(s_tmp, n, 95.0);
    if (p95 <= 1e-6)
    {
        return n;
    }

    double thr = threshold_ratio * p95;
    uint32_t count = 0U;
    uint32_t first = 0U;
    uint32_t last = 0U;
    for (uint32_t i = 0U; i < n; i++)
    {
        if ((double)mag[i] > thr)
        {
            if (count == 0U)
            {
                first = i;
            }
            last = i;
            count++;
        }
    }
    if (count < 8U)
    {
        return n;
    }

    /* int(round(...)) de Python = arrondi au pair : rint(). */
    int32_t margin = (int32_t)rint(margin_frac * (double)n);
    if (margin < 1)
    {
        margin = 1;
    }
    int32_t s = (int32_t)first - margin;
    int32_t e = (int32_t)last + 1 + margin;
    if (s < 0)
    {
        s = 0;
    }
    if (e > (int32_t)n)
    {
        e = (int32_t)n;
    }
    *start = (uint32_t)s;
    return (uint32_t)(e - s);
}

/**
 * lowpass_moving_average : moyenne glissante centrée, bords répétés
 * (np.pad mode="edge"), fenêtre impaire max(3, round(n / SEQ_LEN)).
 * @return 1 si out est rempli, 0 si la séquence est trop courte
 *         (inchangée, comme en Python).
 */
static int lowpass_moving_average(const float *seq, uint32_t n, float *out)
{
    int32_t win = (int32_t)rint((double)n / (double)PREPROC_SEQ_LEN);
    if (win < 3)
    {
        win = 3;
    }
    if ((win % 2) == 0)
    {
        win += 1;
    }
    if (n <= (uint32_t)win)
    {
        return 0;
    }

    const float k = 1.0f / (float)win;
    const int32_t pad = win / 2;
    for (uint32_t c = 0U; c < PREPROC_CHANNELS; c++)
    {
        for (int32_t i = 0; i < (int32_t)n; i++)
        {
            float acc = 0.0f;
            for (int32_t j = i - pad; j <= i + pad; j++)
            {
                int32_t jj = (j < 0) ? 0 : ((j >= (int32_t)n) ? (int32_t)n - 1 : j);
                acc += seq[jj * 2 + (int32_t)c] * k;
            }
            out[i * 2 + (int32_t)c] = acc;
        }
    }
    return 1;
}

/** Valeur i de np.linspace(0, 1, n, dtype=float32). */
static float linspace01_f32(uint32_t i, uint32_t n)
{
    if (i == n - 1U)
    {
        return 1.0f;
    }
    return (float)((double)i * (1.0 / (double)(n - 1U)));
}

/**
 * resample_sequence : interpolation linéaire (np.interp) vers SEQ_LEN
 * points, sur les grilles float32 de np.linspace.
 */
static void resample_sequence(const float *seq, uint32_t n, float *out)
{
    if (n == PREPROC_SEQ_LEN)
    {
        memcpy(out, seq, PREPROC_SEQ_LEN * PREPROC_CHANNELS * sizeof(float));
        return;
    }
    if (n == 1U)
    {
        for (uint32_t t = 0U; t < PREPROC_SEQ_LEN; t++)
        {
            out[t * 2U] = seq[0];
            out[t * 2U + 1U] = seq[1];
        }
        return;
    }

    uint32_t j = 0U;   /* t est croissant : on avance j sans recherche */
    for (uint32_t t = 0U; t < PREPROC_SEQ_LEN; t++)
    {
        double tt = (double)linspace01_f32(t, PREPROC_SEQ_LEN);

        while ((j + 2U < n) && ((double)linspace01_f32(j + 1U, n) <= tt))
        {
            j++;
        }

        double x0 = (double)linspace01_f32(j, n);
        double x1 = (double)linspace01_f32(j + 1U, n);
        for (uint32_t c = 0U; c < PREPROC_CHANNELS; c++)
        {
            double v0 = (double)seq[j * 2U + c];
            double v1 = (double)seq[(j + 1U) * 2U + c];
            double v;
            if (tt >= x1)
            {
                v = v1;   /* dernier point (t == 1) */
            }
            else
            {
                v = (v1 - v0) / (x1 - x0) * (tt - x0) + v0;
            }
            out[t * 2U + c] = (float)v;
        }
    }
}

/** normalize_sample : retrait de la moyenne par axe puis / RMS commune. */
static void normalize_sample(float *seq)
{
    double mean[PREPROC_CHANNELS] = {0.0, 0.0};
    for (uint32_t t = 0U; t < PREPROC_SEQ_LEN; t++)
    {
        for (uint32_t c = 0U; c < PREPROC_CHANNELS; c++)
        {
            mean[c] += (double)seq[t * 2U + c];
        }
    }
    float mx = (float)(mean[0] / (double)PREPROC_SEQ_LEN);
    float my = (float)(mean[1] / (double)PREPROC_SEQ_LEN);

    double sumsq = 0.0;
    for (uint32_t t = 0U; t < PREPROC_SEQ_LEN; t++)
    {
        seq[t * 2U] -= mx;
        seq[t * 2U + 1U] -= my;
        sumsq += (double)seq[t * 2U] * (double)seq[t * 2U]
               + (double)seq[t * 2U + 1U] * (double)seq[t * 2U + 1U];
    }
    double rms = (double)sqrtf((float)(sumsq / (double)PREPROC_SEQ_LEN)) + 1e-8;

    for (uint32_t i = 0U; i < PREPROC_SEQ_LEN * PREPROC_CHANNELS; i++)
    {
        seq[i] = (float)((double)seq[i] / rms);
    }
}

int preprocess_sequence_f32(const int16_t *x, const int16_t *y, uint32_t n,
                            float out[PREPROC_SEQ_LEN * PREPROC_CHANNELS])
{
    if ((x == NULL) || (y == NULL) || (out == NULL) ||
        (n == 0U) || (n > PREPROC_MAX_SAMPLES))
    {
        return -1;
    }

    /* Copie entrelacée en float (np.loadtxt(..., dtype=float32)). */
    for (uint32_t i = 0U; i < n; i++)
    {
        s_buf_a[i * 2U] = (float)x[i];
        s_buf_a[i * 2U + 1U] = (float)y[i];
    }

    uint32_t start;
    float *seq = s_buf_a;

    n = strip_zero_padding(seq, n, &start);
    seq += start * PREPROC_CHANNELS;

    n = trim_quiet_margins(seq, n, &start);
    seq += start * PREPROC_CHANNELS;

    if (lowpass_moving_average(seq, n, s_buf_b))
    {
        seq = s_buf_b;
    }

    resample_sequence(seq, n, out);
    normalize_sample(out);
    return 0;
}

void preprocess_quantize_s8(const float *in, float scale, int32_t zero_point,
                            int8_t *out)
{
    for (uint32_t i = 0U; i < PREPROC_SEQ_LEN * PREPROC_CHANNELS; i++)
    {
        float q = rintf(in[i] / scale + (float)zero_point);
        if (q < -128.0f)
        {
            q = -128.0f;
        }
        if (q > 127.0f)
        {
            q = 127.0f;
        }
        out[i] = (int8_t)q;
    }
}
