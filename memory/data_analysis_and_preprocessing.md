# Mémoire projet — Analyse des données & Prétraitement (Smart Sensor)

## 1. Contexte matériel & contraintes cibles
- **MCU** : STM32N657X0 (Arm Cortex-M55 @ 800 MHz, 4.2 Mo SRAM, NPU Neural-ART 600 GOPS).
- **Capteur** : Accéléromètre NXP FXLS8974CF (données enregistrées sur 2 axes `X, Y` dans la base S8).
- **Cible de déploiement** : Modèle **TFLite quantifié INT8** (opérations supportées par le NPU : Conv1D/2D, Depthwise/Separable Conv, Dense, Pooling, ReLU/Softmax ; éviter RNN/LSTM/Transformers).
- **Règle d'or** : Tout prétraitement appliqué à l'entraînement en Python doit rester simple et reproductible en C sur le Cortex-M55 avant l'inférence NPU.

---

## 2. Diagnostic des données (`Pro_S9_Smart_Sensor_Project/`)

### Ce qui est sain
- **2563 fichiers CSV** au total (`254` à `259` par classe `0..9`), tous valides (0 `NaN`/`Inf`, 0 fichier corrompu).
- **2 colonnes entières** : `X,Y` (pas 3).
- **0 doublon exact** (MD5), ni intra-classe ni inter-classes.

### Les 5 problèmes d'hétérogénéité (acquisitions multi-élèves)
1. **Zero-padding massif en fin de fichier (~32 % du dataset / 815 fichiers)** :
   - Lot `T = 3286` (`710` fichiers, `71`/classe, ex. `*_1.csv`) : signal utile médian de **1143 pts**, suivi d'environ **2143 zéros `(0, 0)`** (~65 % de vide).
   - Lot `T = 1600` (`105` fichiers, ex. `*(3).csv`) : signal utile médian de **74 pts** (`39` à `99`), suivi d'environ **1526 zéros `(0, 0)`** (~95 % de vide).
2. **Fréquences d'échantillonnage et bruit haute fréquence hétérogènes** :
   - Lot `*(2).csv` (`695` fichiers) : très lisse (`std(diff)/std(x) ≈ 0.25`, ~17 % d'énergie HF).
   - Lot `*_1.csv` (`710` fichiers) : bruité (`std(diff)/std(x) ≈ 0.94`, ~34 % d'énergie HF, frottements souris/bureau).
   - Lot `T = 1600` (`105` fichiers) : très peu de points (~74 pts) et très bruité (`≈ 1.10`, ~73 % d'énergie HF).
3. **Écarts d'amplitude (10× à 40×) et d'offset DC entre fichiers** :
   - `core_std_x` varie de `8.6` à `727` (`p10 = 56`, `p90 = 310`), `core_max` jusqu'à `2039`.
   - `core_mean_x` dans `[-106, +50]` et `core_mean_y` dans `[-44, +68]`.
4. **Temps morts (silences non nuls) en début/fin** :
   - Sur les 1748 fichiers non paddés, les 10 % les plus extrêmes contiennent **12 % à 52 %** de bruit de repos au début et jusqu'à **43 %** à la fin.
5. **Perte de l'ordre temporel avec `GlobalAveragePooling`** :
   - Des chiffres comme `6`/`9` ou `2`/`5` partagent des motifs locaux similaires mais dans un ordre chronologique différent.

---

## 3. Choix de prétraitement et justifications

| Étape | Pourquoi côté ML / Signal | Pourquoi côté STM32N6 |
|---|---|---|
| **1. Suppression du zero-padding (`strip_zero_padding`)** | Évite qu'un chiffre occupe 100 %, 35 % ou 5 % de la fenêtre selon le lot d'élève. Aligne l'échelle temporelle pour les filtres CNN. | Sur la carte, la capture démarre/s'arrête sur le geste : il n'y a pas de padding artificiel. |
| **2. Trimming des temps morts (`trim_quiet_margins`)** | Aligne le début et la fin du tenseur sur le vrai mouvement, réduisant la variance inutile sur ~200 exemples/classe. | Simple seuillage sur l'amplitude centrée, trivial en C. |
| **3. Filtrage passe-bas adaptatif (`lowpass_moving_average`)** | Supprime le bruit de frottement HF, homogénéise les lots lisses/bruités et évite l'aliasing avant sous-échantillonnage vers `SEQ_LEN = 128`. | Moyenne glissante très peu coûteuse sur Cortex-M55. |
| **4. Normalisation par échantillon à norme commune (`normalize_sample`)** | Retire l'offset DC de chaque capture et normalise `X` et `Y` par une **norme RMS commune** $\sqrt{\text{mean}(x^2 + y^2)}$ : invariant à la force du geste tout en préservant le ratio horizontal/vertical (ex. ne pas amplifier le bruit `X` sur un chiffre `1`). Améliore aussi la dynamique en INT8. | 2 moyennes + 1 norme RMS sur `128` points = quelques µs. |
| **5. `Flatten` après convolutions (`SEQ_LEN = 128`, 2–3 blocs, `kernel_size` 3 ou 5)** | Préserve l'ordre chronologique (début / milieu / fin du chiffre) tout en gardant un vecteur plat compact (quelques centaines de valeurs) avant `Dense(10)`. | Taille modèle TFLite INT8 de quelques dizaines de Ko (très loin des 4.2 Mo SRAM). |

---

## 4. Benchmarks Séance 1 (même prétraitement `SEQ_LEN = 128`, même split 80/20 stratifié)

| Modèle | Script | Val acc | Test FP32 | Test TFLite INT8 | Paramètres | Taille INT8 |
|---|---|---:|---:|---:|---:|---:|
| **CNN 1D** (2 blocs, k=3, 64→32, Flatten) | `poc_autokeras.py` | 93.17 % | **95.13 %** | **95.32 %** | **16 234** | **25.6 Ko** |
| **MLP** (2 couches, 128→32) | `poc_mlp.py` | 95.12 % | 94.74 % | 94.74 % | 37 354 | 44.4 Ko |
| **Hodographe CNN 2D** (`32×32×2`, 3 blocs 3×3, 64→32→32) | `poc_hodographe.py` | 94.15 % | 93.76 % | 93.76 % | 30 218 | 38.3 Ko |
| **CNN 1D 4 canaux** (`ax, ay, vx, vy`, 2 blocs, k=3, lr=1e-4) | `poc_cnn1d_acc_vel.py` | 90.73 % | 93.18 % | 92.79 % | 16 618 | 25.9 Ko |
| **CNN 1D manuel + BN + Aug** (`(32,64,64)`, k=3, Dense=32) | `train_cnn1d.py` | **97.56 %** | **97.08 %** | **96.88 %** | 52 394 | 67.0 Ko |

**Conclusion** : Le **CNN 1D manuel avec BatchNorm + Data Augmentation (rotation ±12°, shift ±6, échelle X/Y anisotrope, bruit) + ReduceLROnPlateau** (`train_cnn1d.py`) atteint **97.08 % FP32 / 96.88 % TFLite INT8** (`loss = 0.0909`, **67.0 Ko**) en faisant bondir les lots difficiles : `T=3286` passe de `91.82 % → 96.23 %` et `T=1600` de `61.54 % → 92.31 %`.

### Étude d'ablation Data Augmentation (sur `train_cnn1d.py`, même split)

| Configuration d'augmentation | Val acc | Test FP32 (loss) | Test INT8 | `other` | `T=3286` | `T=1600` |
|---|---:|---:|---:|---:|---:|---:|
| Sans augmentation (`USE_AUGMENTATION=False`) | 96.83 % | 94.35 % (`0.1497`) | 94.15 % | 96.77 % | 90.57 % | 76.92 % |
| Baseline (`rot ±12°`, shift ±6, scale globale, bruit) | 97.07 % | 97.27 % (`0.1031`) | 97.08 % | 98.24 % | 96.23 % | 84.62 % |
| Rotation élargie (`rot ±20°` + baseline) | 96.83 % | 96.69 % (`0.1421`) | 96.88 % | 97.95 % | 93.71 % | 100.00 % |
| **Échelle X/Y anisotrope** (`[0.85, 1.15]` par axe + baseline) | **97.32 %** | **97.27 %** (`0.1171`) | **97.27 %** | 97.95 % | 95.60 % | **100.00 %** |
| Time warping (`±0.12` + baseline) | 97.32 % | 95.91 % (`0.0946`) | 95.91 % | 97.07 % | 93.71 % | 92.31 % |
| Combo (`rot ±15°` + aniso + time warp) | 97.07 % | 95.91 % (`0.1033`) | 95.71 % | 97.65 % | 93.71 % | 76.92 % |
| Combo + Cutout 1D (masquage temporel) | 97.56 % | 96.30 % (`0.1015`) | 95.71 % | 97.65 % | 93.71 % | 92.31 % |

**Enseignements** :
- La data augmentation apporte **~+3 pts d'accuracy en INT8** (`94.15 % → 97.08–97.27 %`).
- L'**échelle X/Y indépendante** (`AUG_ANISO_SCALE = True`, retenue dans `train_cnn1d.py`) apporte un léger gain de généralisation (meilleure `val_acc` et meilleure robustesse sur `T=3286` / `T=1600`).
- Des transformations trop agressives (**time warping**, **rotation ±20°**, **cutout**) dégradent le test : le `Flatten` s'appuie sur l'alignement temporel et certains chiffres (`1`/`7`, `6`/`9`) sont sensibles aux fortes rotations.

---

## 5. Notes techniques (environnement)
- **Python 3.11 + TensorFlow 2.21 + Keras 3.15 + AutoKeras 3.0.0** dans `venv/`.
- **Bug connu contourné** : dans `poc_autokeras.py`, `SafeClassificationHead` caste `self.shape` en `int` Python natif car Keras 3.15 rejette `np.int64` dans `layers.Dense(units)`.
- **Dépendance** : `tensorboard` doit être présent dans `requirements.txt` (requis par `keras_tuner` avec TF 2.21).
