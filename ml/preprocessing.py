"""Prétraitement des séquences X/Y (numpy uniquement, sans TensorFlow).

Pipeline de référence de l'entraînement, reproduit à l'identique en C dans
le firmware (nucleo_stm32n657_xspiboot/Core/Src/preprocess.c, vérifié par
tools/preprocess_check.py). Module séparé pour être importé rapidement par
les outils PC (tools/console.py, tools/trace_view.py).
"""
import numpy as np

SEQ_LEN = 128          # Puissance de 2 : léger sur MCU, conserve l'ordre temporel après pooling


def strip_zero_padding(seq: np.ndarray) -> np.ndarray:
    """Supprime les lignes (0, 0) de padding en début et fin de fichier."""
    nonzero = np.where((seq[:, 0] != 0.0) | (seq[:, 1] != 0.0))[0]
    if len(nonzero) == 0:
        return seq
    return seq[nonzero[0] : nonzero[-1] + 1]


def trim_quiet_margins(
    seq: np.ndarray, threshold_ratio: float = 0.12, margin_frac: float = 0.02
) -> np.ndarray:
    """Recadre la séquence sur la zone active (supprime les temps morts début/fin)."""
    if len(seq) < 16:
        return seq

    centered = seq - np.median(seq, axis=0)
    mag = np.linalg.norm(centered, axis=1)
    p95 = float(np.percentile(mag, 95))
    if p95 <= 1e-6:
        return seq

    active = np.where(mag > threshold_ratio * p95)[0]
    if len(active) < 8:
        return seq

    margin = max(1, int(round(margin_frac * len(seq))))
    start = max(0, int(active[0]) - margin)
    end = min(len(seq), int(active[-1]) + 1 + margin)
    return seq[start:end]


def lowpass_moving_average(seq: np.ndarray, target_len: int) -> np.ndarray:
    """Filtre passe-bas (moyenne glissante) anti-aliasing et réduction du bruit HF."""
    # Fenêtre adaptée au facteur de sous-échantillonnage, avec un minimum de 3 points
    win = max(3, int(round(len(seq) / target_len)))
    if win % 2 == 0:
        win += 1
    if len(seq) <= win:
        return seq

    kernel = np.ones(win, dtype=np.float32) / win
    pad = win // 2
    out = np.empty_like(seq, dtype=np.float32)
    for c in range(seq.shape[1]):
        padded = np.pad(seq[:, c], (pad, pad), mode="edge")
        out[:, c] = np.convolve(padded, kernel, mode="valid")
    return out


def resample_sequence(seq: np.ndarray, target_len: int) -> np.ndarray:
    """Rééchantillonne une séquence (T, C) vers (target_len, C) par interpolation linéaire."""
    orig_len, num_channels = seq.shape
    if orig_len == target_len:
        return seq.astype(np.float32)

    orig_t = np.linspace(0.0, 1.0, orig_len, dtype=np.float32)
    target_t = np.linspace(0.0, 1.0, target_len, dtype=np.float32)
    resampled = np.empty((target_len, num_channels), dtype=np.float32)
    for c in range(num_channels):
        resampled[:, c] = np.interp(target_t, orig_t, seq[:, c])
    return resampled


def normalize_sample(seq: np.ndarray) -> np.ndarray:
    """Centre chaque axe (retire l'offset DC) et normalise par une norme RMS commune X/Y."""
    centered = seq - seq.mean(axis=0, keepdims=True)
    rms = float(np.sqrt(np.mean(np.sum(centered**2, axis=1)))) + 1e-8
    return (centered / rms).astype(np.float32)


def preprocess_sequence(seq: np.ndarray, target_len: int) -> np.ndarray:
    """Pipeline complet de nettoyage et normalisation (reproductible en C sur STM32)."""
    seq = strip_zero_padding(seq)
    seq = trim_quiet_margins(seq)
    seq = lowpass_moving_average(seq, target_len)
    seq = resample_sequence(seq, target_len)
    seq = normalize_sample(seq)
    return seq
