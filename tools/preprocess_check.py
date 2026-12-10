"""Vérifie que le prétraitement C du firmware (Core/Src/preprocess.c) donne
la même entrée int8 que le prétraitement Python d'entraînement
(ml/poc_autokeras.py) sur tous les CSV du dataset.

Usage : venv/bin/python tools/preprocess_check.py
Nécessite gcc sur le PC.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "ml"))
from preprocessing import SEQ_LEN, preprocess_sequence  # noqa: E402

DATA_DIR = ROOT / "Pro_S9_Smart_Sensor_Project"

FW = ROOT / "nucleo_stm32n657_xspiboot"
# Paramètres du tenseur d'entrée, lus dans stai_network.h (STAI_NETWORK_IN_1_*)
sys.path.insert(0, str(ROOT / "tools"))
from stai_quant import read_quant  # noqa: E402

_scale, ZERO_POINT = read_quant("IN_1", 0.0311496965587139, 11)
SCALE = np.float32(_scale)


def quantize(x: np.ndarray) -> np.ndarray:
    # Identique à evaluate_tflite_int8() de poc_autokeras.py
    return np.clip(np.round(x / SCALE + ZERO_POINT), -128, 127).astype(np.int8)


def main() -> int:
    files = sorted(DATA_DIR.glob("*/*.csv"))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "preprocess_host"
        subprocess.run(
            ["gcc", "-O2", "-std=c99", "-Wall", "-Wextra", "-I", str(FW / "Core/Inc"),
             str(ROOT / "tools/preprocess_host_main.c"), str(FW / "Core/Src/preprocess.c"),
             "-lm", "-o", str(exe)],
            check=True,
        )
        c_out = {}
        for i in range(0, len(files), 200):
            res = subprocess.run(
                [str(exe), repr(float(SCALE)), str(ZERO_POINT)] + [str(f) for f in files[i:i + 200]],
                check=True, capture_output=True, text=True,
            )
            for line in res.stdout.splitlines():
                name, vals = line.split("\t")
                c_out[name] = np.array(vals.split(), dtype=np.int8)

    n_exact = 0
    max_diff = 0
    n_vals_diff = 0
    for f in files:
        raw = np.loadtxt(f, delimiter=",", skiprows=1, dtype=np.float32)
        ref = quantize(preprocess_sequence(raw, SEQ_LEN)).reshape(-1)
        diff = np.abs(ref.astype(int) - c_out[str(f)].astype(int))
        n_vals_diff += int((diff > 0).sum())
        max_diff = max(max_diff, int(diff.max()))
        n_exact += int(diff.max() == 0)

    total = len(files) * SEQ_LEN * 2
    print(f"Fichiers identiques : {n_exact}/{len(files)}")
    print(f"Valeurs int8 différentes : {n_vals_diff}/{total} (écart max = {max_diff})")
    return 0 if max_diff <= 1 else 1


if __name__ == "__main__":
    sys.exit(main())
