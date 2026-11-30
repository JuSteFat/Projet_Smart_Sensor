## 1. Contenu du dossier

nucleo_stm32n657_xspiboot/
├── Makefile                  # build unique : app + FSBL + images NOR
├── STM32N657xx.ld            # script de liaison de l'app (AXI SRAM1 @ 0x34000000)
├── startup_stm32n657xx.s     # startup de l'app (inchangé)
├── FSBL/
│   ├── fsbl.c                # FSBL bare-metal : regs bruts, XSPI1, copie, saut
│   ├── fsbl_startup.s        # vector table 0x34108000 + Reset_Handler
│   └── fsbl.ld               # LMA=VMA=0x34108000, 480 KB
├── tools/
│   └── mk_nor_image.py       # header 512 B (entrée lue depuis l'ELF) + assemblage
├── Core/                     # l'application (Inc/ + Src/)
└── Drivers/                  # CMSIS (Core + Device) + HAL  —  voir ci-dessous
```

## 2. Importer dans CubeIDE

1. `File → Import → General → Makefile Project` → Next.
2. **Root folder** : ce dossier (`nucleo_stm32n657_xspiboot`).
3. **Makefile location** : `./Makefile`.
4. **Build target** : `all`.
5. Finish.

L'IDE lance ensuite `make` (sauf `External Tools` modifiés). Pas de configuration
CubeMX : tout est dans le Makefile.

## 3. Compiler

### Depuis CubeIDE
Clic droit sur le projet → **Build project** (exécute `make all`).

Artefacts générés (tailles du build de référence) :

| Fichier | Rôle | Taille |
|---|---|---|
| `build/Project.elf` / `.hex` / `.bin` | application | `0x672C` (26 412 B) |
| `build/fsbl/Project_fsbl.elf` / `.bin` | FSBL | payload `0x260` B |
| `build/fsbl_nor.bin` | image FSBL programmable @ `0x0` | `0x460` B |
| `build/nor_image.bin` | FSBL + section app @ `0x100000` | `0x106730` B |

Les tailles évoluent avec le code ; l'assemblage est auto (le `u32` de taille
dans la section app est écrit par `mk_nor_image.py`).

Warnings attendus et inoffensifs :
`_close/_fstat/_isatty/_lseek/_read is not implemented` (newlib nosys) et
`LOAD segment with RWX permissions`.

Autres cibles : `make release` (sans infos debug), `make clean` (supprime `build/`).

### En console (Windows)
Utiliser le `make` fourni avec CubeIDE :

```bat
C:\ST\STM32CubeIDE_2.1.1\STM32CubeIDE\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_2.2.100.202601091506\tools\bin\make.exe -C <chemin du dossier>
```

### Sous Linux
Le Makefile est portable :

```sh
make GCC_PATH=/chemin/arm-none-eabi/bin    # ex. /opt/gcc-arm-none-eabi/bin
```

Le Makefile définit `GCC_PATH ?= <outillage ST>` par défaut ; l'override en
ligne de commande suffit. Limites :
- les recettes `clean` (`rmdir /s /q`) et `mkdir` sont en style Windows —
  sous Linux utiliser GNU make et adapter ces deux recettes (`rm -rf build`,
  `mkdir -p`), ou faire les builds sous Windows ;
- le `python` appelé par le Makefile doit être Python 3.

## 4. Programmer la sNOR (STM32CubeProgrammer, via SWD)

Le NOR est adressé dans la fenêtre mémoire XSPI2 `0x70000000`
(c'est la même fenêtre que l'app utilise pour lire les poids à `0x70380000` ;
adresse fenêtre = `0x70000000` + offset physique NOR).

1. **Image de boot** : programmer `build/nor_image.bin` à l'adresse **`0x70000000`**
   (le fichier couvre `0x000000..0x106730` de la NOR, donc FSBL @ `0x0` et
   section app @ `0x100000` d'un coup).
   - Alternative en deux fichiers : `build/fsbl_nor.bin` @ `0x70000000` + un
     fichier `[u32 LE taille][app.bin]` @ `0x70100000` (non nécessaire,
     `nor_image.bin` fait les deux).
2. **Poids NPU** (inchangé par rapport au projet d'origine) :
   `network_data.hex` déjà décalé par
   `arm-none-eabi-objcopy -O ihex --change-addresses 0x70380000`
   → programmer à **`0x70380000`**.
3. **Ne jamais effacer au-delà de `0x106730`** (les poids sont à `0x380000`).
4. Mettre la board en reset. La chaîne BootROM → FSBL → app démarre.

## 5. Run / Debug depuis l'IDE

Le flux standard fonctionne maintenant :

1. Configuration de débogage (ST-LINK GDB server) : **décocher « Download code »**.
   L'app est déjà dans la NOR/SRAM ; un téléchargement SWD du `.elf` serait
   inutile car le reset suivant relance la chaîne BootROM (la copie FSBL
   écraserait la mémoire de toute façon).
2. **Run** / **Debug** : l'IDE réinitialise le cœur → BootROM → FSBL → app.
   Les points d'arrêt fonctionnent dès `main()`.

Si l'on souhaite charger l'app **sans** reset (débogage sans réinitialisation),
il faut laisser « Download code » coché et lancer un debug sans reset —
ce n'est plus le flux recommandé.

## 6. Jumpers (aucun changement requis)

Schéma MB1940 (p.12) : `JP1 = BOOT0`, `JP2 = BOOT1` ;
pin 1 = GND, pin 2 = BOOTx (10 k), pin 3 = VDDIO.
`1-2` = BAS, `2-3` = HAUT.

| JP1 | JP2 | BOOT0/BOOT1 | Config. [UM3234 Table 9] |
|-----|-----|-------------|--------------------------|
| 1-2 | 1-2 | 0 / 0 | **6 = sNOR XSPIM_P2 (défaut — état actuel)** |
| 2-3 | 1-2 | 1 / 0 | 1 = serial boot (USB DFU 1.1 + USART) |
| 1-2 | 2-3 | 0 / 1 | 0 = dev boot |

En cas de doute, laisser en position par défaut (1-2 / 1-2).
Si la NOR est vide ou invalide, le BootROM retombe automatiquement sur le
serial boot (DFU 1.1 sur USB, ou USART) — utile pour reprogrammer la board.

## 7. Console série

- TX de l'app : **PG14, AF7 (USART6)**, St-Link VCP.
- **460800 8N1**, TX uniquement (pas de RX câblé).

## 8. Mode inférence STEdgeAI (STAI)

- `#if APP_INFERENCE_MODE` dans `Core/Src/main.c` :
  `0` (défaut) = app capteur seule ; `1` = init + inférence NPU par boucle.
- Placement des artefacts STEdgeAI :
  - `stai.h`, `stai_network.h` → `Core/Inc`
  - `<network>.c` généré → `Core/Src` + ajout dans `APP_SOURCES` du Makefile
  - wrapper `Core/Inc/model/stai_model.h` + `Core/Src/model/stai_model.c` (présent)
- Poids : région `0x380000` de la NOR (fenêtre XSPI2 `0x70380000`), voir §5.
- Prétraitement : `app_preprocess_sequence()` dans `Core/Src/sensor_app.c`
  (placeholder à remplir avec la conversion de la séquence capteur en entrée du réseau).

## 9. Protocole de résultat (UART)

```
RESULT: <n>
OUT<i>: <len>
<valeurs int8 séparées par espaces>
TIME_US: <t>
End
```

Le timing par inférence est mesuré au cycle par le DWT.