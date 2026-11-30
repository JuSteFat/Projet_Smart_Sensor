# AGENTS.md — Projet Smart Sensor (STM32N657 / Neural-ART)

## 1. Contexte du projet
Reconnaissance embarquée de chiffres tracés (`0..9`) à partir d'une souris accélérométrique **NXP FXLS8974CF** (2 axes `X, Y`, SPI) déployée sur **STM32 NUCLEO-N657X0-Q** (Arm Cortex-M55 @ 800 MHz, 4.2 Mo SRAM, NPU Neural-ART).

- **Partie 1 (terminée)** : analyse du dataset, prétraitement robuste aux lots hétérogènes, entraînement et quantification INT8 d'un CNN 1D (`96.88 %` en test INT8, `67.0 Ko`).
- **Partie 2 (en cours)** : export/quantification INT8 (ONNX ou TFLite), compilation via **STEdgeAI** pour Neural-ART, flash des poids en mémoire externe sNOR (`0x70380000`) et intégration du prétraitement + inférence dans le firmware STM32N6.

---

## 2. Arborescence du dépôt
```text
Projet_Smart_Sensor/
├── ml/                            # Scripts ML Séance 1 (prétraitement, POCs, entraînement)
│   ├── poc_autokeras.py           # Prétraitement de référence + POC CNN 1D AutoKeras
│   ├── train_cnn1d.py             # Modèle retenu : CNN 1D manuel + BN + augmentation (96.88 % INT8)
│   ├── poc_mlp.py                 # POC MLP
│   ├── poc_hodographe.py          # POC CNN 2D sur hodographe
│   └── poc_cnn1d_acc_vel.py       # POC CNN 1D 4 canaux (ax, ay, vx, vy)
├── deployment/                    # Outils Partie 2 (export ONNX, quantification, compilation STEdgeAI)
│   ├── stem32n6_model_creation.ipynb
│   └── compilation.sh
├── nucleo_stm32n657_xspiboot/     # Firmware STM32N657 (Makefile + FSBL + app capteur/STAI)
│   ├── Core/Src/main.c            # Flag APP_INFERENCE_MODE (0 = capteur seul, 1 = inférence NPU)
│   ├── Core/Src/sensor_app.c      # Machine à états capteur + app_preprocess_sequence() à compléter
│   ├── Core/Src/model/stai_model.c# Wrapper runtime STAI
│   ├── Makefile                   # Build unique : app + FSBL + images NOR
│   └── README.md                  # Détails build, flash sNOR, jumpers BOOT0/BOOT1, UART
├── Pro_S9_Smart_Sensor_Project/   # Dataset (2563 CSV, classes 0..9, colonnes X,Y)
├── sujet/                         # Sujets TP Parties 1 & 2 (PDF + Markdown)
├── memory/                        # Notes techniques, diagnostics données & benchmarks
│   └── data_analysis_and_preprocessing.md
├── models/                        # Modèles générés localement (*.keras, *.tflite, *.onnx — ignoré Git)
├── requirements.txt               # Dépendances Python
└── .gitignore
```

---

## 3. Règles techniques critiques

### Cohérence Python ↔ C (règle d'or)
Tout prétraitement appliqué à l'entraînement (`ml/poc_autokeras.py`) **doit être reproduit à l'identique en C** dans `app_preprocess_sequence()` (`nucleo_stm32n657_xspiboot/Core/Src/sensor_app.c`) avant l'appel au NPU :
1. `strip_zero_padding` (suppression des zéros de fin)
2. `trim_quiet_margins` (seuillage des silences début/fin)
3. `lowpass_moving_average` (filtrage passe-bas adaptatif)
4. Rééchantillonnage vers `SEQ_LEN = 128`
5. `normalize_sample` (retrait offset DC + normalisation par norme RMS commune `sqrt(mean(x² + y²))`)
6. Quantification en entrée selon le type attendu par le réseau généré (`int8` / `uint8`).

### Contraintes NPU Neural-ART & mémoire STM32N6
- **Opérations NPU** : privilégier `Conv1D/2D`, `BatchNorm`, `ReLU`, `MaxPooling`, `Flatten`, `Dense`, `Softmax`. Éviter `RNN`/`LSTM`/`Transformers`.
- **Cartographie sNOR (fenêtre XSPI2 `0x70000000`)** :
  - `0x70000000` (`0x000000`) : FSBL + app (`build/nor_image.bin`, jusqu'à ~`0x106730`).
  - `0x70380000` (`0x380000`) : poids NPU (`network_data.hex`, `NETWORK_WEIGHTS_XSPI2_BASE_ADDR`).
  - **Ne jamais effacer la NOR au-delà de `0x106730`** lors du flash de l'app (sous peine d'effacer les poids NPU).
- **Console série** : USART6 (`PG14`), **460800 8N1**, TX uniquement.

---

## 4. Commandes utiles

### Python (Windows, environnement virtuel `venv/`)
```powershell
# Lancer l'entraînement du modèle retenu (exporte dans models/)
.\venv\Scripts\python.exe ml\train_cnn1d.py

# Vérifier la syntaxe des scripts ML
.\venv\Scripts\python.exe -m py_compile ml\poc_autokeras.py ml\train_cnn1d.py
```

### Firmware STM32N6 (Windows, `make` de STM32CubeIDE)
```powershell
C:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.100.202601091506\tools\bin\make.exe -C nucleo_stm32n657_xspiboot
```
Voir `nucleo_stm32n657_xspiboot/README.md` pour l'intégration des fichiers générés par STEdgeAI (`stai.h`, `stai_network.h`, `<network>.c` dans `APP_SOURCES` du `Makefile`).

---

## 5. Conventions de travail
- **Langue** : français pour les messages de commit, commentaires explicatifs et documentation projet.
- **Git** : ne jamais commiter les modèles binaires (`*.keras`, `*.tflite`, `*.onnx`, `*.pth`, `*.raw`), les dossiers de build (`build/`, `st_ai_output/`), `venv/` ni les caches `auto_model*/`.
- **Documentation** : consulter `memory/data_analysis_and_preprocessing.md` avant de modifier le prétraitement ou l'architecture du modèle, et `sujet/TP_Smart_Sensor_part2_ocr.md` pour le flux de déploiement Partie 2.
