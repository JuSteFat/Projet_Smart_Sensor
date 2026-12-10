"""Évaluation d'un modèle TFLite INT8 dans les conditions de la carte.

Mesure, pour un ou plusieurs modèles :
  - le jeu de test du dataset (même découpage que train_cnn1d.py) ;
  - le même jeu de test tracé « à l'envers » (séquences lues à rebours) ;
  - les tracés étiquetés de l'utilisateur (user_dataset/<chiffre>/*.csv,
    enregistrés par tools/console.py --label) ;
avec et sans l'inversion à l'inférence du firmware (APP_TTA_REVERSE : deux
passes, la plus confiante gagne) et avec le seuil de refus (APP_REJECT_PCT).

Usage :
  venv/bin/python ml/evaluate_model.py                       # modèle actuel (models/)
  venv/bin/python ml/evaluate_model.py models/a.tflite models/b.tflite
  venv/bin/python ml/evaluate_model.py --user-only           # seulement user_dataset/
"""
import argparse
import os
import sys
from pathlib import Path

os.environ.setdefault("TF_CPP_MIN_LOG_LEVEL", "3")

import numpy as np  # noqa: E402
from sklearn.model_selection import train_test_split  # noqa: E402

sys.path.insert(0, str(Path(__file__).resolve().parent))
from preprocessing import SEQ_LEN, preprocess_sequence  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT / "Pro_S9_Smart_Sensor_Project"
USER_DIR = ROOT / "user_dataset"
MODELS_DIR = ROOT / "models"
DEFAULT_MODEL = MODELS_DIR / "best_cnn1d_manual_int8.tflite"
NUM_CLASSES = 10
TEST_SIZE = 0.2
RANDOM_STATE = 42
REJECT_PCT = 60          # même seuil que APP_REJECT_PCT (firmware, main.h)


def load_csv(path: Path) -> np.ndarray:
    return preprocess_sequence(np.loadtxt(path, delimiter=",", skiprows=1, dtype=np.float32), SEQ_LEN)


def load_dataset_test():
    """Jeu de test du dataset, identique à celui de train_cnn1d.py."""
    X, y = [], []
    for c in range(NUM_CLASSES):
        for f in sorted((DATA_DIR / str(c)).glob("*.csv")):
            X.append(load_csv(f))
            y.append(c)
    X, y = np.stack(X), np.array(y)
    idx = np.arange(len(y))
    _, idx_test = train_test_split(idx, test_size=TEST_SIZE, stratify=y, random_state=RANDOM_STATE)
    return X[idx_test], y[idx_test]


def load_user(user_dir: Path = USER_DIR, files=None):
    """Tracés étiquetés de l'utilisateur : (X, y, chemins)."""
    paths = files if files is not None else sorted(user_dir.glob("[0-9]/*.csv"))
    X, y, names = [], [], []
    for p in paths:
        p = Path(p)
        X.append(load_csv(p))
        y.append(int(p.parent.name))
        names.append(p)
    if not X:
        return np.zeros((0, SEQ_LEN, 2), np.float32), np.zeros(0, int), []
    return np.stack(X), np.array(y), names


class TFLiteModel:
    def __init__(self, path):
        import tensorflow as tf
        self.path = Path(path)
        self.it = tf.lite.Interpreter(model_path=str(path))
        self.it.allocate_tensors()
        self.inp = self.it.get_input_details()[0]
        self.out = self.it.get_output_details()[0]
        self.in_scale, self.in_zp = self.inp["quantization"]
        self.out_scale, self.out_zp = self.out["quantization"]

    def quantize(self, X):
        """Même quantification que preprocess_quantize_s8() (firmware)."""
        return np.clip(np.round(X / np.float32(self.in_scale) + self.in_zp), -128, 127).astype(np.int8)

    def proba_q(self, Q):
        out = []
        for q in Q:
            self.it.set_tensor(self.inp["index"], q[None])
            self.it.invoke()
            out.append(self.it.get_tensor(self.out["index"])[0].astype(np.int32))
        out = np.array(out)
        return (out - self.out_zp) * self.out_scale, out

    def predict(self, X, tta_reverse=False):
        """Probabilités retenues + indicateur « passe inversée retenue ».

        Reproduit le firmware : séquence quantifiée puis inversée en int8 ;
        la passe inversée n'est retenue que si son maximum quantifié est
        strictement supérieur.
        """
        Q = self.quantize(X)
        p, q = self.proba_q(Q)
        if not tta_reverse:
            return p, np.zeros(len(X), bool)
        p2, q2 = self.proba_q(Q[:, ::-1].copy())
        use = q2.max(1) > q.max(1)
        return np.where(use[:, None], p2, p), use


def scores(p, y):
    pred = p.argmax(1)
    conf = p.max(1)
    unsure = conf * 100 < REJECT_PCT
    acc = float(np.mean(pred == y)) if len(y) else float("nan")
    kept = ~unsure
    acc_kept = float(np.mean(pred[kept] == y[kept])) if kept.any() else float("nan")
    return acc, float(unsure.mean()) if len(y) else float("nan"), acc_kept, pred


def confusions(pred, y, top=6):
    from collections import Counter
    c = Counter((int(a), int(b)) for a, b in zip(y, pred) if a != b)
    return ", ".join(f"{a}→{b}×{n}" for (a, b), n in c.most_common(top)) or "aucune"


def report(model_paths, user_only=False, user_files=None, quiet=False):
    """Affiche le tableau de comparaison ; renvoie {modèle: {jeu: (acc, acc_tta)}}."""
    sets = []
    if not user_only:
        Xt, yt = load_dataset_test()
        sets += [("test dataset", Xt, yt), ("test à l'envers", Xt[:, ::-1].copy(), yt)]
    Xu, yu, names = load_user(files=user_files)
    if len(yu):
        sets.append((f"vos tracés ({len(yu)})", Xu, yu))
    elif not quiet:
        print("(aucun tracé utilisateur dans user_dataset/ : lancer tools/console.py --label)")

    results = {}
    for mp in model_paths:
        m = TFLiteModel(mp)
        print(f"\n=== {Path(mp).name} ===")
        print(f"{'jeu':22s} {'n':>5} | {'1 passe':>8} | {'2 passes':>8} {'(inv.)':>6} | "
              f"{'incertains':>10} {'précision hors incertains':>26}")
        results[str(mp)] = {}
        for name, X, y in sets:
            p1, _ = m.predict(X)
            p2, used = m.predict(X, tta_reverse=True)
            a1, _, _, _ = scores(p1, y)
            a2, uns, akept, pred2 = scores(p2, y)
            results[str(mp)][name] = (a1, a2)
            print(f"{name:22s} {len(y):>5} | {a1:>8.1%} | {a2:>8.1%} {used.mean():>6.0%} | "
                  f"{uns:>10.1%} {akept:>26.1%}")
            if not quiet:
                print(f"{'':22s}   erreurs (2 passes, vrai→prédit) : {confusions(pred2, y)}")
    return results


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("models", nargs="*", default=[str(DEFAULT_MODEL)])
    ap.add_argument("--user-only", action="store_true", help="évalue seulement user_dataset/")
    args = ap.parse_args()
    report(args.models, user_only=args.user_only)


if __name__ == "__main__":
    main()
