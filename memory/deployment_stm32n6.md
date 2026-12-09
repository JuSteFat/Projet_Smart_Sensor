# Déploiement STM32N6 (Partie 2) — état et décisions

Note de suivi du déploiement du CNN 1D INT8 sur la NUCLEO-N657X0-Q (NPU Neural-ART).
Dernière mise à jour : 30/11/2026 (commit `b8e3d18`, branche `kylian`).

---

## 1. Chaîne complète

```text
ml/train_cnn1d.py
  └─> models/best_cnn1d_manual_int8.tflite        (INT8, entrée/sortie int8)
deployment/compilation.sh
  ├─> stedgeai generate (profil Neural-ART + memory pool Nucleo)
  ├─> copie network.c, stai_network.c/.h, network.h dans le firmware
  └─> network_data.hex  (poids, à flasher à 0x70380000)
nucleo_stm32n657_xspiboot/  (make)
  ├─> build/Project.elf     (mode dev : chargé par l'IDE / SWD)
  └─> build/nor_image.bin   (boot NOR : FSBL + app)
```

À chaque relance de `compilation.sh`, il faut **reflasher `network_data.hex` ET
recompiler le firmware** : `network.c` contient les adresses des poids dans la
NOR, les deux doivent venir de la même génération.

---

## 2. Modèle retenu

- `ml/train_cnn1d.py` : Conv1D (32, 64, 64), noyau 3, Dense 32, augmentation.
- Résultats : val 97.56 %, test FP32 97.08 %, **test INT8 96.88 %**, 52 394 paramètres, 67.0 Ko.
- Pas d'export ONNX : STEdgeAI 3.0 accepte directement le TFLite INT8.
- `--input-data-type int8 --output-data-type int8` : on garde les types natifs du
  modèle (uint8 ajouterait une couche de conversion).
- Train/inférence : en Keras le mode est géré automatiquement (`training`).
  L'augmentation n'existe qu'à l'entraînement et n'est **pas** reproduite en C.

### Quantification des entrées/sorties (à respecter en C)

| Tenseur | Forme | Type | scale | zero_point |
|---|---|---|---|---|
| Entrée `accel_xy` | `[1, 128, 2]` | int8 | `0.031149696558713913` | `11` |
| Sortie | `[1, 10]` | int8 | `0.00390625` | `-128` |

- Entrée : `q = clip(round(x / 0.031149697) + 11, -128, 127)`, disposition
  *channel-last*, x et y entrelacés (`x0, y0, x1, y1, …`), 256 octets.
- Sortie : `p = (q + 128) * 0.00390625` (probabilités après Softmax).

---

## 3. Compilation STEdgeAI

- Fichiers : `deployment/user_neuralart_NUCLEO-N657X0-Q.json` et
  `deployment/my_mpools/stm32n6-app2_NUCLEO-N657X0-Q.mpool`.
- Options = profil `default` fourni sur Moodle :
  `--native-float --cache-maintenance --Ocache-opt --enable-virtual-mem-pools --Os --Oauto-sched`.
- Premier lancement : STEdgeAI pose une question sur les statistiques → `echo n | ./compilation.sh`.
- Résultat : 9 epochs (8 sur le NPU, 1 logicielle : le Softmax), poids 51.8 Ko,
  activations 4 Ko.

### Le memory pool (`.mpool`) et pourquoi on ne prend pas celui de ST

Le `.mpool` est le plan mémoire donné au compilateur : il décide où vont les
poids et les activations, et ces adresses sont écrites en dur dans `network.c`.

Le JSON du prof référence `./stm32n6.mpool`, **non fourni sur Moodle** →
erreur `E011(ConfigurationError) ... stm32n6.mpool is not a valid file`.
Le fichier ST du même nom (`<STEdgeAI>/scripts/N6_scripts/my_mpools/stm32n6.mpool`)
est fait pour la carte **DK** :

- poids placés à **`0x71000000`** au lieu de `0x70380000` → incohérent avec le
  `.hex` et le firmware, l'inférence renvoie n'importe quoi sans erreur ;
- PSRAM `hyperRAM` à `0x90000000` (absente sur la Nucleo).

Notre `.mpool` change seulement :

| Pool | ST (DK) | Nucleo (nous) |
|---|---|---|
| octoFlash (poids) | `0x71000000`, 112 Mo | **`0x70380000`**, 16 Mo |
| hyperRAM (PSRAM) | `0x90000000`, 32 Mo | taille 0 |
| flexMEM / AXISRAM1 | 0 | 0 (réservée à l'application) |

Placement obtenu : activations `0x342E0000-0x342E1000` (npuRAM5), poids
`0x70380000-0x7038CF70`.

---

## 4. Carte mémoire

Adresses de la puce : `Drivers/CMSIS/Device/ST/STM32N6xx/Include/stm32n657xx.h`
(`SRAMx_AXI_BASE_S`, `XSPI2_BASE`). Documentation officielle : RM0486 (st.com).

| Zone | Adresse | Usage |
|---|---|---|
| AXISRAM1 | `0x34000000` (1 Mo) | application (code + données, `STM32N657xx.ld`) |
| AXISRAM2 | `0x34100000` (1 Mo) | libre |
| AXISRAM3..6 | `0x34200000`… (4 × 448 Ko) | RAM du NPU (activations) |
| NOR XSPI2 | `0x70000000` | FSBL + app (`nor_image.bin`, jusqu'à ~`0x106730`) |
| NOR XSPI2 | `0x70380000` | poids (`network_data.hex`) |

**Ne jamais effacer la NOR au-delà de `0x106730` en flashant l'app.**

---

## 5. Firmware : ce qui a été ajouté

### Makefile (compatible Linux et Windows)
- Toolchain trouvée automatiquement (`/opt/st/stm32cubeide_*` sous Linux), `PYTHON`
  selon l'OS, `mkdir`/`clean` portables.
- Runtime Neural-ART : `Middlewares/ST/AI` (copié de STEdgeAI 3.0), sources
  `ll_aton*`, bibliothèque `NetworkRuntime1100_CM55_GCC.a` (kernels logiciels,
  dont le Softmax).
- Defines : `LL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6`, OSAL bare metal,
  `LL_ATON_RT_ASYNC`, `LL_ATON_SW_FALLBACK`, `LL_ATON_DBG_BUFFER_INFO_EXCLUDED=1`.

### Init matérielle du NPU : `Core/Src/hw_init.c` (= `Hardware_Init` du sujet)
Appelée dans `main.c` avant `stai_model_init()`, dans cet ordre :

1. `NPU_Config()` : horloge + reset du NPU, cache AXI (`npu_cache_enable()`),
   droits RIF (RIMC maître + RISC périphérique, secure + privileged).
2. `XSPI_NOR_Config()` : NOR MX25UM51245G en octal DTR, puis **mode memory-mapped**
   (le NPU lit les poids comme de la RAM). Retourne -1 en cas d'échec ; le modèle
   n'est alors pas initialisé.
3. `RISAF_Config()` : pare-feux mémoire ouverts (RISAF 2..8, 12 = XSPI2, 15).
   En dernier, car chaque mémoire doit être horlogée avant.

Adapté de `<STEdgeAI>/Projects/STM32N6570-DK/Applications/NPU_Validation/Core/Src/misc_toolbox.c`.

### Pilotes ajoutés
- BSP Nucleo : `Drivers/BSP/STM32N6xx_Nucleo/stm32n6xx_nucleo_xspi.c/.h` et
  `Drivers/BSP/Components/mx25um51245g/`.
- HAL : XSPI, RIF, PWR (VDDIO3 1.8 V de la NOR), CACHEAXI, activés dans
  `stm32n6xx_hal_conf.h`.

### Pièges rencontrés
- **Versions HAL** : le dépôt utilise la HAL **v1.3.0**, STEdgeAI 3.0 une plus
  ancienne (prototypes `const` différents). Les `.c` ont été pris sur
  `github.com/STMicroelectronics/stm32n6xx-hal-driver` (tag `v1.3.0`), après
  vérification que leurs `.h` sont identiques à ceux du dépôt.
- **`npu_cache.c`** inclut `stm32n6xx_hal_cacheaxi.h` en premier → boucle
  d'includes avec `USE_HAL_DRIVER`. Contourné par `Core/Src/model/npu_cache_hal.c`
  (inclut la HAL puis `npu_cache.c`, sans modifier le fichier ST).
- **`npu_cache_enable_clocks_and_reset()`** n'existe qu'en version `__weak` vide
  chez ST : sans notre version (dans `hw_init.c`), le cache n'est jamais horlogé.
- STEdgeAI 3.0 génère `network.h` (pas `network_ecblobs.h` comme dans le sujet).
- TensorFlow n'a pas de wheel pour Python 3.14 → `venv` en Python 3.12 (`uv venv --python 3.12 venv`).

### Taille
Mode inférence : AXISRAM1 85.8 Ko utilisés (8.2 %).

---

## 6. Vérifications faites

- Poids sur la carte : NOR relue à `0x70380000` (53 089 octets) avec
  STM32CubeProgrammer + loader `MX25UM51245G_STM32N6570-NUCLEO.stldr` →
  **identique** à `deployment/network_data.xSPI2.bin`. Début : `f1 36 0f f1`.
  Commande (lecture seule) :
  `STM32_Programmer_CLI -c port=SWD mode=UR reset=HWrst -el <loader> -u 0x70380000 53089 dump.bin`
  (`mode=HOTPLUG` échoue en lecture).
- Firmware compilé en `APP_INFERENCE_MODE 1` sans nouvel avertissement.
- **Pas encore testé sur la carte** : `hw_init.c`, l'inférence, le FSBL.

---

## 7. Boot : mode dev ou NOR

- **Mode dev** (flux du sujet) : l'IDE charge `Project.elf` en RAM par SWD.
  À utiliser pendant le développement (débogueur).
- **Boot NOR** : BootROM → FSBL (NOR `0x70000000`) → copie l'app (NOR `0x70100000`)
  en AXISRAM1 → saut. À utiliser pour la démo finale ; même `make`, il suffit
  de flasher `nor_image.bin` et de changer les jumpers (cf. README §6).
- Dans les deux cas, l'app configure elle-même la NOR et le NPU (`hw_init.c`).

---

## 8. Reste à faire

> Mise à jour du 01/12/2026 : console déplacée sur USART1/PE5, horloge passée
> sur HSI, flash NOR uniquement en mode dev. Détails et nouvelle liste de
> tâches dans `bringup_stm32n6_console_horloges.md`.

1. **Test sur la carte** avec `APP_DEBUG 1U` (`main.h`) : la console (USART6,
   460800 8N1) doit afficher `NOR @0x70380000: f1 36 0f f1`, puis
   `stai_model_init()` doit réussir et `RESULT/OUTi/TIME_US` s'afficher.
2. **Écrire `app_preprocess_sequence()`** (`Core/Src/sensor_app.c`) à l'identique
   de `ml/poc_autokeras.py` (cf. `data_analysis_and_preprocessing.md`), puis
   quantifier en int8 avec les paramètres du §2.
3. Valider le C contre le Python : même CSV → mêmes 256 valeurs int8.
4. Test complet avec la souris, puis passage au boot NOR pour la démo.
5. Mettre à jour la section « Sous Linux » du README firmware (les recettes
   `mkdir`/`clean` sont désormais portables).
