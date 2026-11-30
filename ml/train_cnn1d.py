from pathlib import Path
import numpy as np
import tensorflow as tf
from sklearn.metrics import classification_report, confusion_matrix
from sklearn.model_selection import train_test_split

from poc_autokeras import (
    DATA_DIR,
    MODELS_DIR,
    NUM_CLASSES,
    RANDOM_STATE,
    TEST_SIZE,
    evaluate_tflite_int8,
    export_tflite_int8,
    preprocess_sequence,
)

# =============================================================================
# PARAMÈTRES À AJUSTER POUR TES EXPÉRIENCES
# =============================================================================
SEQ_LEN = 128                   # Longueur temporelle fixe (64, 128 ou 256)
EXCLUDE_T1600 = False           # True pour exclure le lot sous-échantillonné T=1600 (~74 pts)

# Architecture CNN 1D (100 % NPU Neural-ART friendly)
FILTERS = (32, 64, 64)          # Nombre de filtres par bloc Conv1D (ex. (16,32,32) pour ultra-léger)
KERNEL_SIZE = 3                 # Taille du noyau de convolution (3 ou 5)
DENSE_UNITS = 32                # 0 pour aller directement de Flatten -> Dense(10)
DROPOUTS = (0.15, 0.20, 0.25)   # Dropout après chaque bloc Conv1D
HEAD_DROPOUT = 0.25             # Dropout avant la couche Dense finale

# Data Augmentation (appliquée uniquement sur X_train)
USE_AUGMENTATION = True         # Passer à False pour mesurer le gain de l'augmentation
AUG_ROT_DEG = 12.0              # Rotation 2D aléatoire [-12°, +12°]
AUG_SHIFT_MAX = 6               # Décalage temporel aléatoire [-6, +6] pas
AUG_SCALE_RANGE = (0.85, 1.15)  # Variation d'amplitude (par axe si AUG_ANISO_SCALE=True)
AUG_ANISO_SCALE = True          # Échelle indépendante sur X et Y (chiffres plus larges/étroits)
AUG_NOISE_MAX = 0.08            # Bruit gaussien aléatoire (sigma max)

# Entraînement
BATCH_SIZE = 32
EPOCHS = 80
LEARNING_RATE = 1e-3
# =============================================================================


def set_seeds(seed: int = RANDOM_STATE) -> None:
    np.random.seed(seed)
    tf.random.set_seed(seed)


def load_dataset_with_meta(
    data_dir: Path, seq_len: int, exclude_t1600: bool = False
) -> tuple[np.ndarray, np.ndarray, list[str]]:
    """Charge et prétraite les CSV en gardant le lot d'origine (other / T=3286 / T=1600)."""
    samples, labels, groups = [], [], []

    for label in range(NUM_CLASSES):
        class_dir = data_dir / str(label)
        for csv_path in sorted(class_dir.glob("*.csv")):
            raw = np.loadtxt(csv_path, delimiter=",", skiprows=1, dtype=np.float32)
            T = len(raw)
            grp = "T=3286" if T == 3286 else ("T=1600" if T == 1600 else "other")
            if exclude_t1600 and grp == "T=1600":
                continue
            samples.append(preprocess_sequence(raw, seq_len))
            labels.append(label)
            groups.append(grp)

    return np.stack(samples, axis=0), np.array(labels, dtype=np.int32), groups


def augment_sample(seq: tf.Tensor, label: tf.Tensor) -> tuple[tf.Tensor, tf.Tensor]:
    """Data augmentation légère à la volée (rotation 2D, décalage temporel, échelle, bruit)."""
    # 1. Rotation 2D aléatoire
    if AUG_ROT_DEG > 0:
        max_rad = AUG_ROT_DEG * np.pi / 180.0
        angle = tf.random.uniform([], -max_rad, max_rad, dtype=tf.float32)
        c, s = tf.cos(angle), tf.sin(angle)
        x = seq[:, 0] * c - seq[:, 1] * s
        y = seq[:, 0] * s + seq[:, 1] * c
        seq = tf.stack([x, y], axis=-1)

    # 2. Léger décalage temporel (padding par 0 sur le bord libéré)
    if AUG_SHIFT_MAX > 0:
        shift = tf.random.uniform([], -AUG_SHIFT_MAX, AUG_SHIFT_MAX + 1, dtype=tf.int32)
        seq = tf.roll(seq, shift=shift, axis=0)
        idx = tf.range(SEQ_LEN)
        mask = tf.where(shift >= 0, idx >= shift, idx < SEQ_LEN + shift)
        seq = seq * tf.cast(mask[:, None], tf.float32)

    # 3. Léger changement d'échelle (indépendant X/Y si AUG_ANISO_SCALE=True)
    if AUG_SCALE_RANGE[0] < AUG_SCALE_RANGE[1]:
        scale_shape = [1, 2] if AUG_ANISO_SCALE else []
        scale = tf.random.uniform(scale_shape, AUG_SCALE_RANGE[0], AUG_SCALE_RANGE[1], dtype=tf.float32)
        seq = seq * scale

    # 4. Bruit gaussien (robustesse aux vibrations / lot T=3286)
    if AUG_NOISE_MAX > 0:
        sigma = tf.random.uniform([], 0.0, AUG_NOISE_MAX, dtype=tf.float32)
        seq = seq + tf.random.normal(tf.shape(seq), stddev=sigma, dtype=tf.float32)

    return seq, label


def build_cnn1d(seq_len: int, num_classes: int) -> tf.keras.Model:
    """Construit un CNN 1D compact (Conv1D + BatchNorm + ReLU + MaxPool + Flatten)."""
    inputs = tf.keras.Input(shape=(seq_len, 2), name="accel_xy")
    x = inputs

    for i, (n_filters, drop) in enumerate(zip(FILTERS, DROPOUTS), start=1):
        x = tf.keras.layers.Conv1D(
            n_filters,
            kernel_size=KERNEL_SIZE,
            padding="same",
            use_bias=False,
            name=f"conv{i}",
        )(x)
        x = tf.keras.layers.BatchNormalization(name=f"bn{i}")(x)
        x = tf.keras.layers.ReLU(name=f"relu{i}")(x)
        x = tf.keras.layers.MaxPooling1D(pool_size=2, name=f"pool{i}")(x)
        if drop > 0:
            x = tf.keras.layers.Dropout(drop, name=f"drop{i}")(x)

    x = tf.keras.layers.Flatten(name="flatten")(x)
    if DENSE_UNITS > 0:
        x = tf.keras.layers.Dense(DENSE_UNITS, activation="relu", name="fc1")(x)
    if HEAD_DROPOUT > 0:
        x = tf.keras.layers.Dropout(HEAD_DROPOUT, name="drop_head")(x)
    outputs = tf.keras.layers.Dense(num_classes, activation="softmax", name="probs")(x)

    return tf.keras.Model(inputs, outputs, name="smart_sensor_cnn1d")


def main() -> None:
    set_seeds(RANDOM_STATE)

    # 1. Chargement & prétraitement
    print(f"Chargement du dataset (SEQ_LEN={SEQ_LEN}, EXCLUDE_T1600={EXCLUDE_T1600})...")
    X, y, groups = load_dataset_with_meta(DATA_DIR, SEQ_LEN, EXCLUDE_T1600)
    print(f"Dataset prêt : X={X.shape}, y={y.shape}")

    # 2. Split stratifié Train / Val / Test (même test set que les POC précédents si EXCLUDE_T1600=False)
    idx = np.arange(len(y))
    idx_trainval, idx_test, y_trainval, y_test = train_test_split(
        idx, y, test_size=TEST_SIZE, stratify=y, random_state=RANDOM_STATE
    )
    idx_train, idx_val, y_train, y_val = train_test_split(
        idx_trainval, y_trainval, test_size=0.2, stratify=y_trainval, random_state=RANDOM_STATE
    )

    X_train, X_val, X_test = X[idx_train], X[idx_val], X[idx_test]

    # 3. Pipeline tf.data (augmentation uniquement sur train)
    ds_train = tf.data.Dataset.from_tensor_slices((X_train, y_train))
    ds_train = ds_train.shuffle(len(X_train), seed=RANDOM_STATE, reshuffle_each_iteration=True)
    if USE_AUGMENTATION:
        ds_train = ds_train.map(augment_sample, num_parallel_calls=tf.data.AUTOTUNE)
    ds_train = ds_train.batch(BATCH_SIZE).prefetch(tf.data.AUTOTUNE)

    # 4. Modèle & compilation
    model = build_cnn1d(SEQ_LEN, NUM_CLASSES)
    model.compile(
        optimizer=tf.keras.optimizers.Adam(learning_rate=LEARNING_RATE),
        loss="sparse_categorical_crossentropy",
        metrics=["accuracy"],
    )
    model.summary()

    MODELS_DIR.mkdir(parents=True, exist_ok=True)
    keras_path = MODELS_DIR / "best_cnn1d_manual.keras"
    callbacks = [
        tf.keras.callbacks.ReduceLROnPlateau(
            monitor="val_loss", factor=0.5, patience=4, min_lr=1e-5, verbose=1
        ),
        tf.keras.callbacks.EarlyStopping(
            monitor="val_loss", patience=12, restore_best_weights=True, verbose=1
        ),
        tf.keras.callbacks.ModelCheckpoint(
            filepath=str(keras_path),
            monitor="val_accuracy",
            save_best_only=True,
            verbose=0,
        ),
    ]

    # 5. Entraînement
    history = model.fit(
        ds_train,
        validation_data=(X_val, y_val),
        epochs=EPOCHS,
        callbacks=callbacks,
        verbose=2,
    )

    # Recharger les meilleurs poids val_loss (déjà restaurés par EarlyStopping) et sauvegarder
    model.save(keras_path)

    # 6. Évaluation FP32 + diagnostic par lot + matrice de confusion
    loss, acc = model.evaluate(X_test, y_test, verbose=0)
    preds = np.argmax(model.predict(X_test, verbose=0), axis=1)

    print("\n--- Matrice de confusion (Test FP32) ---")
    print(confusion_matrix(y_test, preds))
    print("\n--- Rapport par classe ---")
    print(classification_report(y_test, preds, digits=3))

    print("--- Accuracy par lot d'élèves (Test FP32) ---")
    for grp in ["other", "T=3286", "T=1600"]:
        mask = np.array([groups[i] == grp for i in idx_test])
        if mask.sum() == 0:
            continue
        n_err = int(np.sum((preds != y_test) & mask))
        print(f"  Lot {grp:6s}: {n_err:2d}/{int(mask.sum()):3d} erreurs -> accuracy = {100 * (1 - n_err / mask.sum()):.2f}%")

    # 7. Export et évaluation TFLite INT8
    tflite_path = MODELS_DIR / "best_cnn1d_manual_int8.tflite"
    export_tflite_int8(model, X_train, tflite_path)
    tflite_acc = evaluate_tflite_int8(tflite_path, X_test, y_test)
    tflite_kb = tflite_path.stat().st_size / 1024

    best_val_acc = max(history.history["val_accuracy"])
    print("\n" + "=" * 70)
    print("  RÉCAPITULATIF CNN 1D MANUEL (STM32N6 / NEURAL-ART)")
    print("=" * 70)
    print(f"  Config            : FILTERS={FILTERS}, K={KERNEL_SIZE}, DENSE={DENSE_UNITS}, AUG={USE_AUGMENTATION}")
    print(f"  Best val_accuracy : {best_val_acc:.4f}")
    print(f"  Test FP32         : accuracy={acc:.4f} (loss={loss:.4f})")
    print(f"  Test TFLite INT8  : accuracy={tflite_acc:.4f} (écart={tflite_acc - acc:+.4f})")
    print(f"  Paramètres        : {model.count_params():,}")
    print(f"  Taille TFLite INT8: {tflite_kb:.1f} Ko")
    print(f"  Fichier Keras     : {keras_path.resolve()}")
    print(f"  Fichier TFLite    : {tflite_path.resolve()}")
    print("=" * 70 + "\n")


if __name__ == "__main__":
    main()
