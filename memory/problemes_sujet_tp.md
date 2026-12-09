# Problèmes venant du sujet et du code fourni (à signaler au professeur)

Comparaison entre le code de base du TP (commit `ee382a5`, « Réorganise le repo
et ajoute les fichiers de la partie 2 ») et notre version (`9c447eb`), plus les
écarts trouvés dans le sujet (`sujet/TP_Smart_Sensor_part2_ocr.md`).
Détails des diagnostics : `bringup_stm32n6_console_horloges.md` et
`deployment_stm32n6.md`.

---

## A. Erreurs dans le sujet (énoncé, schémas, fichiers Moodle)

| # | Ce que dit le sujet | Problème | Ce qu'on a fait |
|---|---|---|---|
| A1 | Figure 8 (annexe) : MISO → **PC14**, CS → **PC15** | Sur la NUCLEO-N657X0-Q d'usine, PC14/PC15 sont reliées au quartz 32 kHz (LSE) et **pas** au connecteur : résistances R36/R39 non montées (UM3417 §7.5.1). CS n'arrive jamais au capteur, MISO flotte → `WHO_AM_I = 0xFF`, aucune mesure. Vérifié : le quartz démarre bien. | MISO → **PE4**, CS → **PH4** (broches libres), dans `board.c` (`g_accel_pins`). Autre solution : souder R36/R39 et retirer R37/R38. |
| A2 | Le JSON Neural-ART fourni référence `./stm32n6.mpool` | Fichier **non fourni** sur Moodle → erreur STEdgeAI `E011 ... stm32n6.mpool is not a valid file`. Le fichier ST du même nom est fait pour la carte **DK** : poids à `0x71000000` (et non `0x70380000`) et PSRAM à `0x90000000` (absente sur la Nucleo). Avec lui, l'inférence renvoie n'importe quoi sans erreur. | `.mpool` écrit pour la Nucleo : poids à `0x70380000`, PSRAM taille 0 (`deployment/my_mpools/stm32n6-app2_NUCLEO-N657X0-Q.mpool`). |
| A3 | « `main.c` … par la fonction `Hardware_Init`, configure la mémoire XSPI NOR, active l'accès memory-mapped, prépare sécurité et cache du NPU » | Le `main.c` fourni **ne contient pas** cette fonction : ni horloge/RIF du NPU, ni NOR en memory-mapped, ni pare-feux RISAF. Le modèle ne peut donc pas lire ses poids. | `Core/Src/hw_init.c` écrit (`NPU_Config`, `XSPI_NOR_Config`, `RISAF_Config`), adapté de l'exemple ST `NPU_Validation`. |
| A4 | Fichier généré `network_ecblobs.h` | STEdgeAI 3.0 génère `network.h`. | Le script copie celui qui existe. |
| A5 | `compilation.sh` fourni | `NOM_DU_MODELE="$NOM_DU_MODELE"` (variable jamais définie) ; `"$NOM_DU_MODELE$_int8.onnx"` (`$_` = faute de frappe) ; copie vers un dossier `NUCLEO-N657X0-Q` qui n'existe pas dans le projet. | Script réécrit : chemin du modèle en argument, copie dans `Core/Src` et `Core/Inc`, `.hex` à `0x70380000`. |
| A6 | Console sur **USART6 / PG14** (code et README) | PG14 n'est pas reliée au ST-Link sur cette carte : **aucun caractère** reçu. | Console sur **USART1 / PE5** (VCP_TX d'après le fichier carte CubeMX). |

---

## B. Bugs dans le code de base fourni

| # | Fichier | Bug | Correction |
|---|---|---|---|
| B1 | `board.h` / `board.c` | Console sur USART6 / PG14 (cf. A6). | USART1 / PE5, AF7. |
| B2 | `system_clock_config.c` | Démarre le HSE 24 MHz en mode **quartz** (`RCC_HSE_ON`) alors que la Nucleo a un **oscillateur externe** : la carte se fige dans `SystemClock_Config()` (débogueur compris). En boot NOR, la HAL refuse en plus de reprogrammer une PLL déjà utilisée par la BootROM. | Configuration HSI de l'exemple ST `hello_world`, après être repassé sur HSI. CPU 600 MHz, SYSCLK 400 MHz. |
| B3 | `tools/mk_nor_image.py` + `FSBL/fsbl.ld` | En-tête de boot maison (checksum 0, en-tête 0x200, chargement 0x34108000) **refusé par la BootROM** : le FSBL ne démarre jamais en boot NOR. | En-tête généré par l'outil officiel `STM32_SigningTool_CLI` (`-hv 2.3 -align`), FSBL lié à `0x34180400` comme les exemples ST (`Makefile`). |
| B4 | `FSBL/fsbl.c` | Relecture de l'app dans la NOR via XSPI1 (registres bruts) : **reste bloquée**. | L'app est incluse dans l'image du FSBL (`FSBL/app_blob.s`) : la BootROM charge tout, le FSBL ne fait plus que copier en RAM. |
| B5 | `board.c` | Bouton bleu B1 lu **actif bas**, alors qu'il est **actif haut** (UM3417) : l'acquisition se lance en boucle sans appui. | Lecture active haut + pull-down. |
| B6 | `board.h` / `board.c` | LED RGB de la souris pilotées **actives bas**, alors qu'elles sont **actives haut** : on voit cyan/magenta/jaune au lieu de rouge/vert/bleu. | `LED_ON` = niveau haut. |
| B7 | `Core/Src/model/stai_model.c` | `stai_network_run(..., STAI_MODE_SYNC)` attend avec `WFE` et **ne se réveille jamais** : l'inférence reste figée sur « Infer state ». | Mode `STAI_MODE_ASYNC` + boucle `stai_ext_network_run_continue()` (délai max 1 s), puis `stai_ext_network_new_inference()`. |
| B8 | `sensor_app.c` | Attente de la ligne INT1 du capteur **sans délai maximal** : sans capteur, la machine à états reste bloquée pour toujours. | Délai de 500 ms et message d'erreur. |
| B9 | `fxls8974.c` | `fxls8974_init()` ne vérifie rien : affiche « initialization completed » même sans souris branchée. | Lecture de `WHO_AM_I` et relecture de la configuration. |
| B10 | `Makefile` | Avertissements `libnosys` (`_xxx is not implemented`) comptés comme **erreurs** par STM32CubeIDE : build affiché en échec alors qu'il réussit. | Stubs des appels système dans `retarget.c` et `fsbl.c`. |
| B11 | `board.h` (commentaires) | Numéros de broches « p19..p34 » décalés de 2 par rapport à l'UM3417 (broches 21..36). | Commentaires corrigés. |

---

## Comment corriger, point par point (pour que le TP marche du premier coup)

### Sujet

- **A1, broches de la souris (figure 8)** : remplacer PC14 par **PE4** (MISO)
  et PC15 par **PH4** (CS) dans la figure et dans `board.h`. Il faut aussi
  activer l'horloge du port H dans `board_init_periph_clocks()` :
  `__HAL_RCC_GPIOH_CLK_ENABLE();`.
  Autre solution, matérielle : souder R36 et R39, et retirer R37 et R38. Le
  quartz 32 kHz est alors perdu, mais le firmware ne s'en sert pas.
- **A2, `.mpool` manquant** : fournir sur Moodle un `.mpool` pour la Nucleo.
  Partir de celui de ST (`<STEdgeAI>/scripts/N6_scripts/my_mpools/stm32n6.mpool`)
  et y changer deux choses :
  - pool `octoFlash` (xSPI2) : `offset` = **`0x70380000`**, `size` = 16 Mo ;
  - pool `hyperRAM` (PSRAM à `0x90000000`) : taille 0.

  Puis le référencer dans le JSON
  (`"memory_pool": "./my_mpools/stm32n6-app2_NUCLEO-N657X0-Q.mpool"`).
  Modèle prêt à l'emploi : `deployment/my_mpools/stm32n6-app2_NUCLEO-N657X0-Q.mpool`
  et `deployment/user_neuralart_NUCLEO-N657X0-Q.json`.
- **A3, `Hardware_Init` absente** : ajouter au code fourni l'équivalent de notre
  `Core/Src/hw_init.c`, appelé dans `main.c` avant `stai_model_init()`, dans
  cet ordre :
  1. `NPU_Config()` : horloge et reset du NPU, cache AXI, droits RIF du NPU.
  2. `XSPI_NOR_Config()` :
     - activer les horloges XSPI2 **et XSPIM** ;
     - appeler `BSP_XSPI_NOR_Init()` (octal DTR) ;
     - passer en memory-mapped avec `BSP_XSPI_NOR_EnableMemoryMappedMode()`.
  3. `RISAF_Config()` : ouvrir les pare-feux mémoire (dont celui de XSPI2).

  Ajouter aussi au projet :
  - les HAL XSPI, RIF, PWR et CACHEAXI (à activer dans `stm32n6xx_hal_conf.h`) ;
  - le BSP NOR de la Nucleo (`stm32n6xx_nucleo_xspi.c` et `mx25um51245g.c`) ;
  - le runtime Neural-ART (`Middlewares/ST/AI`, sources `ll_aton*` et
    `NetworkRuntime1100_CM55_GCC.a`) dans le `Makefile`.

  Source : exemple ST `NPU_Validation` (`misc_toolbox.c`).
- **A4, `network_ecblobs.h`** : écrire `network.h` dans le sujet (STEdgeAI 3.0),
  ou faire copier par le script le fichier qui existe.
- **A5, `compilation.sh`** :
  - définir le modèle, par exemple `MODEL="${1:-modele_int8.tflite}"` ;
  - remplacer `"$NOM_DU_MODELE$_int8.onnx"` par `"${NOM_DU_MODELE}_int8.onnx"` ;
  - copier les `.c` dans `Core/Src` et les `.h` dans `Core/Inc` du projet,
    et non dans `NUCLEO-N657X0-Q/` ;
  - mettre `--input-data-type` au type réel du modèle (`int8` pour un TFLite
    quantifié int8).
- **A6, console** : corriger le sujet, le README et le code : la console est
  sur **USART1 / PE5** (AF7), voir B1.

### Code fourni

- **B1, console** : dans `board.h`, `CONSOLE_UART_INSTANCE USART1`,
  `CONSOLE_UART_TX_GPIO GPIOE`, `CONSOLE_UART_TX_PIN GPIO_PIN_5`,
  `CONSOLE_UART_AF GPIO_AF7_USART1`. Dans `board.c`, activer
  `__HAL_RCC_GPIOE_CLK_ENABLE()` et `__HAL_RCC_USART1_CLK_ENABLE()` (au lieu
  de GPIOG / USART6).
- **B2, horloge** : ne pas utiliser le HSE en mode quartz. Dans
  `SystemClock_Config()` :
  1. si le CPU tourne sur IC1/IC2 (cas du boot NOR), le repasser d'abord sur
     HSI avec `HAL_RCC_ClockConfig()` ;
  2. configurer ensuite les PLL à partir du **HSI 64 MHz**, comme
     `SystemClock_Config_HSI_no_overdrive()` de l'exemple ST `hello_world`.

  Pour utiliser malgré tout le HSE, il faudrait le mode bypass (oscillateur
  externe), pas `RCC_HSE_ON`.
- **B3, en-tête de boot** : abandonner `tools/mk_nor_image.py`. Lier le FSBL à
  `0x34180400` (`fsbl.ld` : `ORIGIN = 0x34180400, LENGTH = 0x7FC00`) et
  générer l'en-tête avec l'outil officiel :
  `STM32_SigningTool_CLI -bin fsbl.bin -nk -of 0x80000000 -t fsbl -hv 2.3 -align -s -o fsbl_signed.bin`.
- **B4, FSBL qui bloque** : inclure l'app dans l'image du FSBL
  (`.incbin "build/Project.bin"`, cf. `FSBL/app_blob.s`). Le FSBL n'a plus qu'à
  copier ce blob à `0x34000000`, puis à sauter à la table des vecteurs de
  l'app, sans aucun accès NOR. Limite : FSBL + app ≤ 511 Ko.
- **B5, bouton** : `board_button_is_pressed()` doit tester `GPIO_PIN_SET`, et
  `board_init_button()` doit mettre `GPIO_PULLDOWN`.
- **B6, LED de la souris** : inverser `LED_ON` (niveau haut) et `LED_OFF`
  (niveau bas). Initialiser les broches au niveau bas.
- **B7, inférence figée** : dans `stai_model_run()`, remplacer
  `stai_network_run(ctx, STAI_MODE_SYNC)` par :
  ```c
  ret = stai_network_run(ctx, STAI_MODE_ASYNC);
  while (ret == STAI_RUNNING_WFE || ret == STAI_RUNNING_NO_WFE)
      ret = stai_ext_network_run_continue(ctx);      /* + délai max */
  if (ret == STAI_DONE) ret = stai_ext_network_new_inference(ctx);
  ```
- **B8, attente INT1 sans fin** : ajouter un délai maximal (500 ms avec
  `HAL_GetTick()`), puis revenir à l'état INIT avec un message d'erreur.
- **B9, init capteur** : lire `WHO_AM_I` (trame `[reg|0x80, 0, 0]`, valeur
  dans le 3e octet) et afficher une erreur si le capteur ne répond pas.
- **B10, faux échecs dans STM32CubeIDE** : ajouter les stubs newlib (`_close`,
  `_fstat`, `_isatty`, `_lseek`, `_read`, `_getpid`, `_kill`) dans
  `retarget.c`, et `-Wl,--no-warn-rwx-segments` dans le `Makefile`.
- **B11, numéros de broches** : corriger les commentaires de `board.h` avec la
  numérotation CN3 de l'UM3417 (tableau 20).
- **C, horloge XSPIM** : ajouter `__HAL_RCC_XSPIM_CLK_ENABLE();` avant
  `BSP_XSPI_NOR_Init()`.
- **D, NOR bloquée après un flash** : indiquer dans le sujet qu'il faut
  débrancher puis rebrancher l'USB après chaque flash, avant RESET.

---

## C. Problème venant des fichiers ST (pas du professeur), à connaître

- Le BSP NOR de la Nucleo (`stm32n6xx_nucleo_xspi.c`) **n'active pas l'horloge
  de XSPIM** (le multiplexeur entre XSPI2 et les broches de la NOR), alors que
  celui de la carte DK le fait. En mode dev, le loader de CubeProgrammer
  l'avait laissée active, donc ça marchait ; en boot NOR, la NOR reste BUSY.
  Correction : `__HAL_RCC_XSPIM_CLK_ENABLE()` dans `XSPI_NOR_Config()`.

## D. Problèmes rencontrés qui ne viennent pas du sujet

- Après un flash, la NOR reste BUSY tant qu'on n'a pas **coupé l'alimentation**
  (bouton RESET insuffisant) : débrancher/rebrancher l'USB.
- `WHO_AM_I` lu à `0x80` au lieu de `0x86` : non expliqué, sans conséquence
  (config relue correcte, mesures correctes).
- Première souris probablement défectueuse (non prouvé).
- Poids NPU effacés une fois dans la NOR : reflash de `network_data.hex`.
