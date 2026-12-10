from pathlib import Path
import numpy as np
import tensorflow as tf
import keras
import autokeras as ak
from keras_tuner.engine import hyperparameters as hp
from sklearn.model_selection import train_test_split

from preprocessing import (  # noqa: F401  (réexportés pour les autres scripts)
    SEQ_LEN,
    lowpass_moving_average,
    normalize_sample,
    preprocess_sequence,
    resample_sequence,
    strip_zero_padding,
    trim_quiet_margins,
)


@keras.utils.register_keras_serializable(package="poc_autokeras")
class SafeClassificationHead(ak.ClassificationHead):
    """Contourne un bug AutoKeras 3 + Keras 3.15 où self.shape[-1] est un np.int64."""

    def build(self, hp, inputs=None):
        if self.shape is not None:
            self.shape = tuple(int(d) if d is not None else None for d in self.shape)
        return super().build(hp, inputs)


# --- Configuration ---
ROOT_DIR = Path(__file__).resolve().parent.parent
DATA_DIR = ROOT_DIR / "Pro_S9_Smart_Sensor_Project"
MODELS_DIR = ROOT_DIR / "models"
NUM_CLASSES = 10
TEST_SIZE = 0.2
RANDOM_STATE = 42
MAX_TRIALS = 15
EPOCHS = 40
BATCH_SIZE = 32


def load_dataset(data_dir: Path, seq_len: int) -> tuple[np.ndarray, np.ndarray]:
    """Charge et prétraite tous les CSV (colonnes X, Y) depuis les sous-dossiers 0..9."""
    samples = []
    labels = []

    for label in range(NUM_CLASSES):
        class_dir = data_dir / str(label)
        csv_files = sorted(class_dir.glob("*.csv"))
        if not csv_files:
            raise FileNotFoundError(f"Aucun fichier CSV trouvé dans {class_dir}")

        for csv_path in csv_files:
            seq = np.loadtxt(csv_path, delimiter=",", skiprows=1, dtype=np.float32)
            if seq.ndim != 2 or seq.shape[1] != 2:
                raise ValueError(f"Format inattendu dans {csv_path}: shape={seq.shape}")
            samples.append(preprocess_sequence(seq, seq_len))
            labels.append(label)

    X = np.stack(samples, axis=0)            # (N, SEQ_LEN, 2) en float32
    y = np.array(labels, dtype=np.int32)     # (N,) avec labels 0..9
    return X, y


def export_tflite_int8(
    model: tf.keras.Model,
    X_calib: np.ndarray,
    output_path: Path,
    num_calib_samples: int = 200,
) -> None:
    """Convertit le modèle Keras en TFLite quantifié INT8 (compatible NPU Neural-ART)."""
    def representative_dataset():
        for i in range(min(num_calib_samples, len(X_calib))):
            yield [X_calib[i : i + 1].astype(np.float32)]

    converter = tf.lite.TFLiteConverter.from_keras_model(model)
    converter.optimizations = [tf.lite.Optimize.DEFAULT]
    converter.representative_dataset = representative_dataset
    converter.target_spec.supported_ops = [tf.lite.OpsSet.TFLITE_BUILTINS_INT8]
    converter.inference_input_type = tf.int8
    converter.inference_output_type = tf.int8

    tflite_model = converter.convert()
    output_path.write_bytes(tflite_model)
    print(f"Modèle TFLite INT8 sauvegardé : {output_path} ({len(tflite_model) / 1024:.1f} Ko)")


def evaluate_tflite_int8(tflite_path: Path, X_test: np.ndarray, y_test: np.ndarray) -> float:
    """Évalue l'accuracy du modèle TFLite INT8 sur le jeu de test."""
    interpreter = tf.lite.Interpreter(model_path=str(tflite_path))
    interpreter.allocate_tensors()

    input_details = interpreter.get_input_details()[0]
    output_details = interpreter.get_output_details()[0]
    in_scale, in_zero = input_details["quantization"]

    correct = 0
    for i in range(len(X_test)):
        sample = X_test[i : i + 1]
        q_sample = np.clip(np.round(sample / in_scale + in_zero), -128, 127).astype(np.int8)
        interpreter.set_tensor(input_details["index"], q_sample)
        interpreter.invoke()
        output = interpreter.get_tensor(output_details["index"])[0]
        if int(np.argmax(output)) == int(y_test[i]):
            correct += 1

    acc = correct / len(X_test)
    print(f"TFLite INT8 test accuracy: {acc:.4f}")
    return acc


def main() -> None:
    # 1. Chargement et prétraitement des données (2563 échantillons, 2 axes X/Y)
    print(f"Chargement et prétraitement du dataset depuis {DATA_DIR} (SEQ_LEN={SEQ_LEN})...")
    X, y = load_dataset(DATA_DIR, SEQ_LEN)
    print(
        f"Dataset prêt : X={X.shape}, y={y.shape}, "
        f"min={X.min():.2f}, max={X.max():.2f}, std={X.std():.2f}"
    )

    X_train, X_test, y_train, y_test = train_test_split(
        X, y, test_size=TEST_SIZE, stratify=y, random_state=RANDOM_STATE
    )

    # 2. Espace de recherche contraint (NPU-friendly, léger, préserve l'ordre temporel)
    input_node = ak.Input()
    x = ak.ConvBlock(
        kernel_size=hp.Choice("kernel_size", [3, 5], default=3),
        num_blocks=hp.Choice("num_blocks", [2, 3], default=3),
        num_layers=hp.Choice("num_layers", [1, 2], default=1),
        filters=hp.Choice("filters", [16, 32, 64], default=32),
        max_pooling=True,
        separable=None,   # Laisse AutoKeras tester Conv standard et Depthwise Separable
        dropout=0.2,
    )(input_node)
    # Flatten (et non GlobalAveragePooling) pour conserver l'ordre chronologique du tracé
    x = ak.Flatten()(x)
    output_node = SafeClassificationHead(num_classes=NUM_CLASSES)(x)

    # 3. Recherche d'architecture
    clf = ak.AutoModel(
        inputs=input_node,
        outputs=output_node,
        overwrite=True,
        max_trials=MAX_TRIALS,
        objective="val_accuracy",
    )

    callbacks = [
        tf.keras.callbacks.EarlyStopping(
            monitor="val_loss", patience=6, restore_best_weights=True
        )
    ]

    clf.fit(
        X_train,
        y_train,
        validation_split=0.2,
        epochs=EPOCHS,
        batch_size=BATCH_SIZE,
        callbacks=callbacks,
    )

    # 4. Évaluation et export du meilleur modèle Keras
    loss, acc = clf.evaluate(X_test, y_test)
    best_model = clf.export_model()
    best_model.summary()

    MODELS_DIR.mkdir(parents=True, exist_ok=True)
    keras_path = MODELS_DIR / "best_autokeras_model.keras"
    best_model.save(keras_path)

    # 5. Export et validation TFLite INT8 (cible NPU Neural-ART)
    tflite_path = MODELS_DIR / "best_autokeras_model_int8.tflite"
    export_tflite_int8(best_model, X_train, tflite_path)
    tflite_acc = evaluate_tflite_int8(tflite_path, X_test, y_test)
    tflite_kb = tflite_path.stat().st_size / 1024

    # 6. Récapitulatif bien visible du meilleur modèle retenu
    best_trial = clf.tuner.oracle.get_best_trials(num_trials=1)[0]
    best_hp = best_trial.hyperparameters.values
    print("\n" + "=" * 70)
    print("  MEILLEUR MODÈLE RETENU PAR AUTOKERAS")
    print("=" * 70)
    print(f"  Trial ID          : {best_trial.trial_id}")
    print(f"  Best val_accuracy : {best_trial.score:.4f}")
    print(f"  Test FP32         : accuracy={acc:.4f} (loss={loss:.4f})")
    print(f"  Test TFLite INT8  : accuracy={tflite_acc:.4f} (écart={tflite_acc - acc:+.4f})")
    print(f"  Paramètres        : {best_model.count_params():,}")
    print(f"  Taille TFLite INT8: {tflite_kb:.1f} Ko")
    print(f"  Fichier Keras     : {keras_path.resolve()}")
    print(f"  Fichier TFLite    : {tflite_path.resolve()}")
    print("  Hyperparamètres   :")
    for k, v in best_hp.items():
        print(f"    - {k}: {v}")
    print("=" * 70 + "\n")


if __name__ == "__main__":
    main()
