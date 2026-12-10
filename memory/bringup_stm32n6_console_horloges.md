# Mise en route de la carte STM32N6 : console, horloges, flash (01/12/2026)

Journal de la session de débogage qui a permis d'obtenir les premiers messages
de la carte NUCLEO-N657X0-Q. Complète `deployment_stm32n6.md`, qui décrit la
chaîne de déploiement.

État de départ : modèle et poids déjà en place (poids flashés et vérifiés à
`0x70380000`), firmware compilé avec `APP_INFERENCE_MODE 1` et `APP_DEBUG 1U`,
mais **aucun caractère reçu** sur la console série, en boot NOR comme en mode dev.

---

## 1. Résumé

| Problème | Cause | Correction | Vérifié sur carte |
|---|---|---|---|
| `pip install` impossible dans `venv/` | venv créé par `uv` : pas de pip | `venv/bin/python -m ensurepip` | oui |
| Console muette | printf envoyé sur **PG14 / USART6**, non relié au ST-Link | console sur **PE5 / USART1** (AF7) | oui |
| Carte figée au démarrage | `SystemClock_Config()` démarrait le HSE en mode quartz | configuration **HSI** de ST (`hello_world`) | oui |
| XSPI2 inaccessible après le FSBL (supposé) | FSBL laisse XSPIM en mode « échangé » | reset XSPI1 + XSPIM dans `XSPI_NOR_Config()` | non (sans effet visible en mode dev) |
| Flash NOR refusé (`failed to erase memory`) | carte en boot NOR | flasher en **mode dev** (BOOT1 sur 2-3) | oui |
| HardFault intermittent après l'init | inconnue | handlers de faute qui affichent PC/CFSR/BFAR | **à analyser** |

---

## 2. Environnement Python

- `venv/pyvenv.cfg` contient `uv = 0.13.10` : les venv créés par `uv` n'ont
  pas `pip`. Réparé avec `venv/bin/python -m ensurepip --upgrade`, puis
  `pip install --force-reinstall pip` pour créer la commande `pip`.
- Alternative sans pip : `uv pip install --python venv/bin/python <paquet>`.
- `pyserial` ajouté à `requirements.txt` (utilisé par `tools/console.py`).

---

## 3. Jumpers et flash de la NOR

Rappel (README firmware §6) : `1-2` = BAS, `2-3` = HAUT.

| BOOT0 (JP1) | BOOT1 (JP2) | Mode |
|---|---|---|
| 1-2 | 1-2 | boot NOR (FSBL → app) : utilisation normale |
| 1-2 | 2-3 | mode dev : la BootROM attend le débogueur, **rien ne s'exécute seul** |

- En mode dev, la carte reste muette tant que l'IDE ou GDB n'a pas chargé l'app.
- **La NOR ne se programme qu'en mode dev.** En boot NOR, STM32CubeProgrammer
  échoue avec `Error: failed to erase memory` (secteurs 0 à 17).
- Commande de flash de l'app (n'efface que les secteurs couverts par le
  fichier ; les poids à `0x70380000` ne sont pas touchés) :
  ```bash
  /tools/ST/STM32CubeProgrammer/bin/STM32_Programmer_CLI -c port=SWD mode=UR reset=HWrst \
    -el /tools/ST/STM32CubeProgrammer/bin/ExternalLoader/MX25UM51245G_STM32N6570-NUCLEO.stldr \
    -d nucleo_stm32n657_xspiboot/build/nor_image.bin 0x70000000 -v
  ```
- Vérification des poids après flash : relecture de 53 089 octets à
  `0x70380000` (`-u 0x70380000 53089 w.bin`), identique à
  `deployment/network_data.xSPI2.bin`, début `f1 36 0f f1`.
- `nor_image.bin` fait maintenant ~`0x111400` octets (le README indique encore
  `0x106730`) : toujours très en dessous de `0x380000`.

---

## 4. Outil `tools/console.py`

Console série + flash guidé, sans dépendance autre que `pyserial`.

```bash
venv/bin/python tools/console.py                  # console seule
venv/bin/python tools/console.py --build --flash  # make, flash guidé, puis console
venv/bin/python tools/console.py --flash --weights  # + poids (network_data.hex)
venv/bin/python tools/console.py --raw --log session.txt
```

- Détection automatique du port du ST-Link (VID `0x0483`), reconnexion auto.
- Couleurs par type de message ; contrôle de la ligne `NOR @0x70380000`
  (attendu `f1 36 0f f1`).
- Bloc `RESULT / OUTi / TIME_US / End` affiché en chiffre prédit + barres de
  probabilité (`p = (q + 128) / 256`) + temps NPU.
- `--flash` dit quand mettre BOOT1 sur 2-3 puis le remettre sur 1-2, et
  rappelle le jumper en cas d'échec d'effacement. Pas d'effacement complet.
- Après le flash (et avec `--replug` seul), coupure d'alimentation guidée :
  le script détecte le débranchement puis le rebranchement du ST-Link (VID
  `0x0483`) avant d'ouvrir la console. Nécessaire pour débloquer XSPI2
  (cf. §12, NOR BUSY après RESET). Sur `NOR tentative … failed`, la console
  rappelle de débrancher l'USB.
- **Journal automatique** : chaque session va dans
  `tools/logs/console_AAAAMMJJ_HHMMSS.log` et `tools/logs/latest.log` (écrasé à
  chaque lancement ; c'est celui à relire pour diagnostiquer). En-tête
  `=== Session … nor_image.bin : taille, date ===` pour vérifier quelle image
  tournait. `--no-log` pour désactiver ; `tools/logs/` est ignoré par Git.
- **Reconstitution des tracés** (`tools/trace_view.py`, 10/12/2026) :
  `console.py --plot` (direct) ou `trace_view.py [journal]` (relecture,
  défaut `tools/logs/latest.log`). Double intégration de l'accélération,
  vitesse ramenée à 0 au début et à la fin, **axes X et Y inversés** (sinon
  les chiffres du dataset apparaissent tournés de 180°). Utilise le bloc
  `RAW: n` (firmware, `APP_DUMP_RAW 1U` dans `main.h`, ~1 s d'envoi) et la
  ligne `IN:` (entrée int8 du NPU). `--save` : touches 0-9 = CSV `X,Y` dans
  `user_dataset/<chiffre>/`. Le prétraitement Python est dans
  `ml/preprocessing.py` (numpy seul) pour ne pas charger TensorFlow.
- Fermer toute autre console avant : deux programmes ne peuvent pas lire le
  même port proprement (les octets sont partagés entre lecteurs).

---

## 5. Bug 1 : la console n'était pas reliée au ST-Link

- Le firmware écrivait sur **USART6 / PG14**. Le commentaire de `board.h`
  citait le schéma MB1940, mais notait aussi que PG9/PG14 sont « DNF ».
- Le fichier carte officiel de CubeMX
  (`/tools/ST/STM32CubeMX/db/plugins/boardmanager/boards/M04_Nucleo_NUCLEO-N657X0-Q_STM32N657X0H_Board_AllConfig.ioc`)
  donne `PE5 = VCP_TX`, `PE6 = VCP_RX`.
- Base GPIO CubeMX : PE5 = `USART1_TX` sur `GPIO_AF7_USART1`.
- Modifié :
  - `Core/Inc/board.h` : `CONSOLE_UART_INSTANCE USART1`, `GPIOE`,
    `GPIO_PIN_5`, `GPIO_AF7_USART1`, handle renommé `huart_console`.
  - `Core/Src/board.c` : horloges `GPIOE` + `USART1` (au lieu de `GPIOG` +
    `USART6`).
- Vérifié : texte reçu sur `/dev/ttyACM0` à 460800 8N1.
- **À mettre à jour** : `AGENTS.md`, `README.md` du firmware et
  `deployment_stm32n6.md` mentionnent encore USART6 / PG14.

---

## 6. Bug 2 : la carte se figeait dans `SystemClock_Config()`

- Symptôme : rien sur la console, et après le démarrage de l'app le débogueur
  ne peut plus lire les registres (`DEV_CONNECT_ERR`, `Failed to read all
  registers`). Il faut alors **débrancher/rebrancher l'USB** pour récupérer
  l'accès SWD.
- Localisation par points d'arrêt matériels GDB : `main.c:116` (avant
  `SystemClock_Config()`) atteint, `main.c:119` (après) jamais atteint.
- Cause probable : `clock_osc_config_hse()` démarrait le HSE 24 MHz en mode
  quartz (`RCC_HSE_ON`). Le fichier carte CubeMX le décrit comme
  `HSE-External-Oscillator`, et l'exemple ST n'utilise pas le HSE.
- Correction (`Core/Src/system_clock_config.c`) : `SystemClock_Config()`
  utilise uniquement `clock_osc_config_hsi()` + `clock_clk_config()`, soit
  exactement `SystemClock_Config_HSI_no_overdrive()` de
  `/opt/ST/STEdgeAI/3.0/Projects/STM32N6570-DK/Applications/hello_world/Src/main.c`.
  La variante HSE reste dans le fichier (marquée `unused`).
- Vérifié : la console affiche
  `CLOCK: CPUCLK = 600000000 Hz, SYSCLK = 400000000 Hz, HCLK = 100000000 Hz`.
- `system_init_post()` a été comparé à la version ST : identique.

---

## 7. Passage FSBL → app (correction préventive)

- `FSBL/fsbl.c` lit la NOR avec **XSPI1** et écrit `XSPIM->CR = 2`
  (MODE=1 : XSPI1 sur le port P2 de la NOR). L'app utilise **XSPI2** via le
  BSP Nucleo.
- Ajouté au début de `XSPI_NOR_Config()` (`Core/Src/hw_init.c`) : reset de
  XSPI1 et de XSPIM. `SystemInit()` remettait déjà XSPIM et XSPI2 à zéro,
  donc cette correction n'est peut-être pas nécessaire ; elle est sans effet
  en mode dev.

---

## 8. Messages de diagnostic ajoutés (`APP_DEBUG 1U`)

- `main.c` : `App started` + fréquences d'horloge juste après `board_init()`
  / `timer_init()`, `NPU_Config OK`, puis `MODEL: init OK` ou
  `MODEL: init failed (NOR OK|KO), acquisition seule.` (ce dernier toujours
  affiché).
- `stm32n6xx_it.c` : HardFault, MemManage, BusFault et UsageFault affichent
  ```
  *** HardFault ***
  PC=0x... LR=0x... xPSR=0x...
  CFSR=0x... HFSR=0x... BFAR=0x... MMFAR=0x...
  ```
  Retrouver la ligne fautive :
  `arm-none-eabi-addr2line -e nucleo_stm32n657_xspiboot/build/Project.elf <PC>`.

---

## 9. Déboguer sans l'IDE (mode dev, BOOT1 sur 2-3)

Ce qui ne marche **pas** :
- `STM32_Programmer_CLI ... -d Project.elf -s 0x34000000` ou `-run` : le cœur
  repart par la BootROM, l'app n'est jamais exécutée.
- Écrire `PC` avec `-coreReg` puis se déconnecter : même résultat.
- Se connecter en `mode=HOTPLUG` pendant que l'app tourne : `DEV_CONNECT_ERR`.

Ce qui marche : serveur GDB de STM32CubeIDE avec le CubeProgrammer v2.22 :
```bash
GS=$(ls /opt/st/stm32cubeide_1.19.0/plugins/*stlink-gdb-server*/tools/bin/ST-LINK_gdbserver)
$GS -p 61234 -d -cp /tools/ST/STM32CubeProgrammer/bin -m 1 -k -e   # -m 1 = AP du Cortex-M55
```
Script GDB (`arm-none-eabi-gdb -q -batch -x script.gdb build/Project.elf`) :
```gdb
target remote :61234
load
set $sp = 0x34100000
set $pc = Reset_Handler
set $xpsr = 0x01000000
hbreak main
continue
```
- Utiliser `hbreak` (l'app est en RAM, mais les breakpoints matériels
  survivent au `load`).
- Avec le CubeProgrammer embarqué dans CubeIDE 1.19, le serveur échoue avec
  `Target not halted`.
- Après une carte figée, le serveur perd la cible : débrancher/rebrancher.
- Pour arrêter le serveur sans tuer son propre shell :
  `pkill -f "ST-LINK_gdbserver -p 6123[4]"`.

---

## 10. Résultat obtenu et reste à faire

Sortie console obtenue en mode dev (app chargée par GDB) :
```
App started
CLOCK: CPUCLK = 600000000 Hz, SYSCLK = 400000000 Hz, HCLK = 100000000 Hz
FXLS8974: starting initialization...
FXLS8974: initialization completed
NPU_Config OK
NOR @0x70380000: f1 36 0f f1
Starting state machine...
```

Reste à faire :
1. **Tester le boot NOR** (image avec toutes les corrections flashée le
   01/12 et vérifiée) : BOOT1 sur 1-2, `console.py`, RESET.
2. **HardFault intermittent** : vu une fois sur deux en mode dev, adresse non
   capturée. Lire le bloc `*** HardFault ***` sur la console s'il réapparaît.
3. Vérifier `MODEL: init OK`, puis une inférence (bouton bleu + tracé) :
   `RESULT/OUT0/TIME_US`. Sans prétraitement, la classe prédite n'a pas de sens.
4. Écrire `app_preprocess_sequence()` (cf. `deployment_stm32n6.md` §8).
5. Mettre à jour `AGENTS.md`, le README firmware et `deployment_stm32n6.md`
   (USART1/PE5, horloge HSI, flash en mode dev, taille de `nor_image.bin`).
6. Commiter les modifications (non commitées à ce jour) : `board.c/.h`,
   `system_clock_config.c`, `main.c`, `main.h` (`APP_DEBUG 1U`), `hw_init.c`,
   `stm32n6xx_it.c`, `tools/console.py`, `requirements.txt`.

---

## 11. Boot NOR : le FSBL ne démarrait pas (01/12/2026, suite)

- Test boot NOR : console muette, **aucune LED utilisateur** allumée malgré
  les repères LED (`Core/Inc/boot_led.h`) placés dès l'entrée du FSBL.
  Seules LD1 (5V_PWR), LD4 (PWR ST-LINK) et LD9 (COM, rouge = repos) sont
  allumées : ce sont des LED d'alimentation / ST-Link.
- Noms des LED (UM3417) : utilisateur **LD7 bleue = PG8**, **LD5 rouge =
  PG10**, **LD6 verte = PG0** (actives à l'état bas) ; LD3 verte = PB15.
  Dans le BSP ST : LED1 = PG8, LED2 = PG10, LED3 = PG0.
- Hypothèse retenue : l'en-tête maison de `tools/mk_nor_image.py` (checksum 0,
  en-tête 0x200, chargement 0x34108000, type binaire 0) n'est pas accepté par
  la BootROM. Correction : FSBL lié à `0x34180400` comme les exemples ST, et
  en-tête généré par `STM32_SigningTool_CLI -nk -of 0x80000000 -t fsbl -hv 2.3
  -align` (Makefile, variable `SIGNING_TOOL`). **À vérifier sur la carte.**
- Correctif aussi appliqué : `SystemClock_Config()` repasse CPU/SYSCLK sur HSI
  avant de reprogrammer les PLL (cas boot NOR, cf. FSBL de l'exemple ST SNS).
- Le ST-Link ne se connecte pas en boot NOR (`DEV_CONNECT_ERR`, même en
  HOTPLUG) : diagnostic uniquement par LED / console.

### Résultat et suite (même jour)

- Avec l'en-tête ST : **LD7 bleue (PG8) allumée** au RESET → le FSBL démarre
  (l'en-tête maison était donc bien refusé par la BootROM). LD5 rouge jamais
  allumée → le FSBL bloquait dans la relecture de l'app via XSPI1 (registres
  bruts, cause exacte inconnue, pas de débogueur en boot NOR).
- Contournement : l'app (`build/Project.bin`) est **incluse dans l'image du
  FSBL** (`FSBL/app_blob.s`, `.incbin`). La BootROM charge tout en SRAM2, le
  FSBL recopie l'app à `0x34000000` sans aucun accès NOR. `nor_image.bin`
  (~72 Ko) = en-tête ST + FSBL + app, à flasher à `0x70000000`. Limite :
  FSBL + app ≤ 511 Ko. `tools/mk_nor_image.py` n'est plus utilisé.
- **À vérifier sur la carte** (LED attendues : LD7 puis LD6 verte seule).

### Boot NOR validé (01/12/2026, 10:57)

- Avec l'app incluse dans le FSBL : LD6 verte, console OK (`App started`,
  horloges 600/400/100 MHz, FXLS8974 OK, `NPU_Config OK`, machine à états).
- Nouveau problème, boot NOR uniquement : `ERROR: BSP_XSPI_NOR_Init failed.`
  après ~5 s (timeout) → `MODEL: init failed (NOR KO)`.
- Hypothèse : la BootROM laisse l'horloge noyau de XSPI2 sur IC3/IC4 (PLL
  reprogrammée ensuite) ; en mode dev elle vaut HCLK. Correction dans
  `XSPI_NOR_Config()` : `RCC_XSPI2CLKSOURCE_HCLK` imposé, et la fréquence
  laissée par la BootROM est affichée (`XSPI2: horloge laissée par la BootROM`).
  **À vérifier sur la carte.**

### Session 11:12 (tools/logs/console_20261201_111138.log)

- XSPI2 : la BootROM laisse déjà HCLK = 100 MHz → **l'horloge n'était pas la
  cause**. Échec `ret=-5` (commande NOR), `ErrorCode=0x1` (timeout),
  `SR=0x24` (BUSY + FTF), `CR=0x301` (mode écriture indirecte). Ajouté :
  essais successifs OPI DTR → OPI STR → SPI STR, avec ReadID et registres.
- Bouton B1 : PC13 = 0 au repos, 1 appuyé (conforme UM3417 « pressed =
  HIGH »). Le code le lisait actif bas → acquisition lancée en boucle.
  Corrigé (`board.c` : actif haut, pull-down).
- INT1 (PC3) ne bascule jamais. `fxls8974_init()` ne vérifiait rien
  (« completed » même sans souris). Ajouté : lecture WHO_AM_I (0x86 attendu)
  et relecture SENS_CONFIG1 / INT_EN / INT_PIN_SEL.

### Session 11:15 — capteur : cause matérielle trouvée

- `WHO_AM_I = 0xff`, relecture config = `0xff` : le capteur ne répond pas.
- **Cause (UM3417 §7.5.1 + tableau 22)** : le bus SPI logiciel utilise
  **PC15 = CS** et **PC14 = MISO**, qui sont OSC32_OUT/OSC32_IN (quartz LSE).
  Par défaut **R36 et R39 sont OFF** : PC14/PC15 ne sont PAS reliés au
  morpho CN3 (broches 29 et 27). CS n'arrive jamais au capteur et MISO
  flotte → 0xFF, et INT1 ne bascule jamais (capteur jamais configuré).
- Numérotation : les « p19..p34 » de `board.h` = broches CN3 21..36 de
  l'UM3417 (décalage de 2 ; mêmes signaux).
- Solutions : (a) souder R36 + R39 ON et R37 + R38 OFF (LSE perdu, non
  utilisé par le firmware) ; (b) fils volants vers d'autres GPIO + adapter
  `board.h`. **Décision utilisateur en attente.**
- NOR : les 3 modes (OPI DTR, OPI STR, SPI STR) échouent (`ret=-5`,
  timeout). Ajouté `nor_probe()` (étapes une par une en SPI : ReadID avant
  / après reset, AutoPolling).
- Bouton corrigé : `Init state` n'est plus affiché qu'en entrant dans l'état.

### Session 11:21 — NOR : cause probable trouvée ; câblage souris = sujet

- `nor_probe()` : même `ReadID` en SPI 1 fil reste BUSY (`SR=0x20`, timeout).
  XSPI2 ne fait plus aucune transaction après un vrai reset.
- **Cause probable** : l'horloge de **XSPIM** (multiplexeur d'E/S entre XSPI2
  et les broches) n'est activée nulle part. Le BSP Nucleo ne le fait pas
  (celui de la STM32N6570-DK appelle `__HAL_RCC_XSPIM_CLK_ENABLE()`). En
  mode dev, le chargeur externe de CubeProgrammer l'avait laissée active.
  Ajouté dans `XSPI_NOR_Config()`. **À vérifier sur la carte.**
- Souris : le câblage PC14 = MISO / PC15 = CS vient du **sujet** (annexe,
  Figure 8, `sujet/TP_Smart_Sensor_part2_ocr.md`), qui fait relier la souris
  par des fils. La souris a été conçue pour la FRDM-MCXN947
  (`old_dataset_project/`, LPSPI1 matériel ; bouton souris actif haut).
- Ajouté `lse_probe()` (main.c) : si le quartz 32 kHz démarre, PC14/PC15 sont
  sur le quartz (config d'usine, R36/R39 non montées) et n'atteignent pas la
  souris ; s'il ne démarre pas, la carte a été modifiée pour le TP.

### Session 11:33 — NOR OK en OPI DTR ; souris : fils à déplacer

- Avec l'horloge XSPIM : `XSPI2: NOR OPI DTR OK`. **Cause confirmée.**
- Échec suivant du memory-mapped : causé par mon `BSP_XSPI_NOR_ReadID()` de
  diagnostic (3 octets en DTR = impair → XSPI2 reste BUSY). Retiré.
- `lse_probe()` : « DEMARRE » → PC14/PC15 sur le quartz, pas sur CN3. Souris
  muette (WHO_AM_I 0xff, échantillons à 0). Test retiré ensuite.
- Firmware passé à **MISO = PE4 (CN3 broche 21)** et **CS = PH4 (CN3 broche
  26)** (libres dans le fichier carte CubeMX). L'utilisateur doit déplacer les
  deux fils. Bouton OK : un appui donne Send state + 128 échantillons + End.

### Session 11:43 — fils déplacés (PE4/PH4) : capteur toujours muet ; NOR régresse

- `WHO_AM_I = 0xff` malgré MISO → PE4 et CS → PH4. Protocole SPI identique à
  l'ancien projet MCXN947 (lecture `reg|0x80`, données à partir de rx[2],
  mode 0) → problème électrique. Ajouté : relecture avec MISO tiré bas
  (0x00 = MISO flotte) ; `SPI_BITBANG_DELAY` 10 → 200.
- NOR : échec de nouveau dans tous les modes (BUSY dès la 1re commande). Seul
  succès : run 11:32, où `lse_probe()` (backup domain + LSE on/off, ~250 ms)
  tournait avant. Expérience ajoutée : tentatives A directe / B après 300 ms /
  C après LSE on/off, en OPI DTR uniquement ; registres AHB5ENR, XSPIM_CR,
  SVMCR3, DBPCR affichés.

## 12. Session du 09/12/2026 — souris, NOR, inférence, LED

### Bug de la séance précédente (capteur muet, `WHO_AM_I = 0xff`)

- Causes : (1) MISO/CS sur PC14/PC15, non reliées à CN3 (quartz LSE, R36/R39
  absentes) → déplacés sur **PE4 / PH4** (séance du 01/12) ; (2) la souris
  utilisée était probablement défectueuse.
- **Résolu** avec une nouvelle souris et le câblage ci-dessous : les mesures
  suivent les mouvements (repos ≈ ±10, mouvement jusqu'à ±350). L'ancienne
  souris n'a pas été retestée avec ce câblage, donc on ne peut pas prouver
  qu'elle était en panne.

### Câblage final validé (nappe IDC 2x7, figure 8 du sujet)

| Rangée capteur | Broche carte | Rangée LED (même colonne) | Broche carte |
|---|---|---|---|
| VDD | VDDIO5 | NC | — |
| GND | GND | BTN | PC13 (facultatif) |
| SCK | PC10 | NC | — |
| MISO | PE4 | NC | — |
| MOSI | PC12 | LED rouge | PF5 |
| CS | PH4 | LED verte | PF6 |
| INT | PC3 | LED bleue | PA2 |

- La rangée LED de la nappe est celle qui fait clignoter la LED quand on y
  met les fils de signal : ne pas la confondre avec la rangée capteur.
- Sans les fils de la rangée LED, la LED de la souris reste éteinte (rien ne
  la commande) : ce n'est pas un problème d'alimentation.

### Bugs rencontrés et corrections

| Symptôme | Cause | Correction |
|---|---|---|
| Console illisible | firmware inconnu sur la carte | reflash de l'app |
| NOR à `0x70380000` remplie de `0xFF` | poids effacés | reflash `deployment/network_data.hex` (vérifier : `f1 36 0f f1`) |
| `WHO_AM_I = 0x80` (attendu `0x86`) | non expliqué ; la config relue (`SENS_CONFIG1=0x03`, `INT_EN=0x80`, `INT_PIN_SEL=0x00`) et les mesures sont correctes | ignoré ; la détection auto (`wiring_probe.c`) attendait `0x86` et échouait donc à tort (désactivée : `WIRING_PROBE_ENABLE 0` dans `main.c`) |
| `NOR tentative A/B/C failed` (`SR=0x24`, BUSY) après RESET | XSPI2 bloqué dès la 1re commande (même une instruction seule, horloge HCLK ou CLKP) ; état qui survit au bouton RESET après un flash en mode dev ou un plantage | **couper l'alimentation** : après chaque flash, JP2 en 1-2, débrancher/rebrancher l'USB, puis RESET. `nor_diag()` (registres + commandes brutes) gardé dans `hw_init.c` ; reset XSPI1/XSPI2/XSPIM refait horloges actives (séquence ST SNS) |
| Inférence figée dans « Infer state » | `STAI_MODE_SYNC` attend avec WFE et ne se réveille jamais | `STAI_MODE_ASYNC` + `stai_ext_network_run_continue()` en boucle sans WFE (délai max 1 s), puis `stai_ext_network_new_inference()` (`stai_model.c`). Validé : 36 évènements, `RESULT/OUT0/TIME_US/End` |
| Test LED : cyan/magenta/jaune au lieu de rouge/vert/bleu | LED de la souris **actives haut**, le code les pilotait actives bas | `LED_ON` = niveau haut dans `board.h`, état éteint = bas dans `board.c` |
| Lecture console perdue | le port change (`/dev/ttyACM0` ↔ `ACM1`) à chaque rebranchement, et la carte démarre avant l'USB | écouter sur `/dev/ttyACM*` et appuyer sur RESET après branchement |

### Ajouts de diagnostic dans le firmware (`APP_DEBUG`)

- `main.c` : 20 mesures brutes du capteur sur 4 s, puis test LED rouge →
  verte → bleue (1 s chacune) au démarrage.
- `sensor_app.c` : ligne `SEQ: n=… x=[min..max] y=[min..max]` avant
  l'inférence.

### Reste à faire

- `app_preprocess_sequence()` (`sensor_app.c`) est vide : les 10 scores du
  réseau n'ont pas de sens tant que le prétraitement Python n'y est pas
  reproduit.
- Dernière correction (LED actives haut) compilée mais pas encore flashée au
  moment de la rédaction.
