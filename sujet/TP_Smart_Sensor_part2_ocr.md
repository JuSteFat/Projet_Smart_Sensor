# TP – Smart Sensor
## Partie 2

3A IATI-TSE
Julien Marc, Blaise MULLIEZ

## Introduction

Ce guide montre comment déployer et exécuter un modèle de Deep Learning sur la carte NUCLEO-N657X0-Q basée sur la série STM32N6 (Fig. 1). Le modèle doit d'abord entraîné hors ligne (première séance du TP) puis optimisé pour l'inférence embarquée, converti au format ONNX, compilé à l'aide des outils d'IA de ST, puis exécuté directement sur la carte.


> **[Figure : img-0.jpeg]**
> **Type de figure :** photographie d'un objet technique, en vue de dessus, sur fond blanc uni. Il s'agit d'une carte de développement électronique, probablement une carte **STMicroelectronics Nucleo** (le logo ST est visible).
> 
> **Description générale :** un circuit imprimé rectangulaire allongé, à dominante **blanche et bleu clair**, couvert de pistes, de composants et de sérigraphies.
> 
> **Éléments visibles :**
> - **Logo ST** (bleu et blanc) en haut à gauche, sur une zone blanche.
> - **Bouton-poussoir bleu** en haut à gauche, à côté du logo.
> - **Deux rangées de connecteurs à broches noires** (headers) le long des bords supérieur et inférieur, avec des broches dorées visibles.
> - **Connecteur noir rectangulaire** sur le bord gauche, probablement un port Ethernet ou USB.
> - **Connecteur USB argenté** sur le bord droit, en partie haute.
> - **Grand microcontrôleur carré noir** au centre de la carte, avec un marquage blanc, entouré de nombreux petits composants (résistances, condensateurs, circuits intégrés).
> - **Petit bloc de connecteurs** en bas à droite, avec des broches noires.
> - **Plusieurs LEDs** et points de test dispersés sur le circuit.
> 
> **Couleurs significatives :** le bleu clair et le blanc du PCB, le noir des composants et des connecteurs, les reflets dorés des broches et le bleu du bouton.
> 
> **Contexte :** la photo, bien éclairée et nette, présente la carte dans son ensemble. Elle sert vraisemblablement d'illustration produit, par exemple pour une fiche technique ou un tutoriel d'électronique embarquée.


FIGURE 1 – Carte de développement STM32 NUCLEO-144 N657X0-Q

## 1 Aperçu du guide

La Fig. 2 résume la méthodologie de travail à suivre pour déployer un modèle entraîné sur une carte embarquant un MCU STM32N6 Nucleo. Après une étape d'entraînement hors ligne du modèle, effectuée sur un PC ou un poste de travail, le modèle est exporté au format ONNX, qui fournit une représentation intermédiaire adaptée au déploiement. Le modèle ONNX est ensuite compilé pour la cible STM32N6 à l'aide de la chaîne d'outils d'IA STM32, générant ainsi le code embarqué requis pour l'application. Enfin, les fichiers générés sont intégrés dans le projet de la carte Nucleo, le MCU est programmé et l'inférence est exécutée directement sur le composant.

Les étapes présentées dans ce guide sont :

- Exportation d'un modèle PyTorch entraîné vers ONNX ;
- Quantification du modèle ONNX en INT8 ;
- Compilation du modèle pour le STM32N6 à l'aide de STEdgeAI ;
- Programmation des données du modèle sur la carte Nucleo ;
- Programmation du MCU à l'aide de STM32CubeIDE ;
- Exécution de l'inférence sur la carte à l'aide d'une interface graphique (GUI) Python via UART.

1

---


> **[Figure : img-1.jpeg]**
> Il s'agit d'un **diagramme de flux horizontal** (pipeline) présentant les étapes d'un projet d'intelligence artificielle, de l'entraînement d'un modèle jusqu'à son exécution sur une carte embarquée.
> 
> **Structure générale**
> Le diagramme est divisé en deux phases, chacune signalée par un bandeau en haut :
> - **Bandeau bleu à gauche** : « 1. MODEL TRAINING & MODEL PREPARATION (OFFLINE) ».
> - **Bandeau vert à droite** : « 2. DEPLOYMENT & INFERENCE (ON-DEVICE) ».
> 
> Les flèches vont de gauche à droite. Les quatre premières étapes (bleues) sont entourées d'un cadre en pointillés.
> 
> **Phase 1 (bleu, offline)**, de gauche à droite :
> 1. **Dataset Preparation** : icône de base de données avec engrenage. Texte : « Collect, clean and organize raw data. Split into training, validation and test sets. »
> 2. **Model Training** : icône de réseau de neurones. Texte : « Train a strong model on the prepared dataset. »
> 3. **Export to ONNX** : icône de polyèdre (logo ONNX). Texte : « Export the optimized model to ONNX format. »
> 4. **Quantization (INT8)** : icône d'histogramme. Texte : « Calibrate and quantize the ONNX model to INT8 to reduce model size and improve inference efficiency. »
> 
> **Phase 2 (vert, on-device)**, de gauche à droite :
> 5. **Compile for STM32N6** : icône de puce « AI ». Texte : « Use STM32Cube.AI / ST Edge AI to optimize and generate embedded code. »
> 6. **Deploy model to Nucleo board** : icône de puce. Texte : « Program the model data (network_data.hex) using STM32CubeProgrammer. »
> 7. **Deploy code to Nucleo board** : icône « </> ». Texte : « Build and flash the application firmware to the NUCLEO-N657X0-Q board. »
> 8. **Run Inference on STM32N6** : icône de jauge (compteur de vitesse). Texte : « Run the model inference directly on the board and get predictions. »
> 
> **Repères sous le diagramme**
> - Sous la phase bleue, un cercle bleu avec une icône de cerveau et le libellé « Offline (PC / Workstation) ».
> - Sous la phase verte, un cercle vert avec une icône de puce et le libellé


FIGURE 2 – Aperçu du guide déployement d’un modèle DL sur STM32N6

Les logiciels dont vous aurez besoin sont :

— Python
— PyTorch
— ONNX
— STM32CubeIDE
— STM32CubeMX
— STEdgeAI
— STM32CubeProgrammer

Les dépendances Python dont vous aurez besoin sont :

— torch
— torchvision
— numpy
— matplotlib
— onnx>=1.17.0
— onnxruntime
— pyserial

Si une dépendance est manquante, installez-la avec les commandes :

$ sudo apt update
$ sudo apt install $NOM_DE_LA_DEPENDANCE$

Vous aurez enfin besoin de votre modèle PyTorch sauvegardé via la commande :

$ torch.save(model.state_dict(), "NOM_DU_MODELE")

2

---

## 2 Exportation vers ONNX


> **[Figure : img-2.jpeg]**
> Il s'agit d'un logo, et non d'une figure scientifique : c'est le logo du format ONNX (Open Neural Network Exchange).
> 
> **Description visuelle :**
> - **Symbole à gauche :** une forme géométrique tridimensionnelle, proche d'un polyèdre ou d'un icosaèdre aplati, composée de triangles. Elle est constituée de facettes gris clair, gris moyen et gris foncé, qui donnent un effet d'ombrage et de profondeur. Plusieurs arêtes sont visibles, et quelques sommets se détachent comme des nœuds reliés entre eux, évoquant un réseau ou un graphe.
> - **Texte à droite :** le mot « ONNX » en lettres majuscules sans empattement (style sans-serif), de couleur gris foncé uniforme. Les traits sont fins et réguliers, ce qui donne une apparence épurée et moderne.
> 
> **Couleurs :** uniquement des nuances de gris, sur fond blanc. Le logo est sobre et monochrome.
> 
> **Informations contextuelles :** aucune légende, axe ou donnée chiffrée n'est présente. Le logo sert à identifier ONNX, un standard ouvert pour représenter des modèles d'apprentissage automatique (deep learning) et permettre leur portabilité entre différents frameworks (PyTorch, TensorFlow, etc.).


Les codes nécessaires à la réalisation de cette étape se trouve dans le notebook stem32n6_model_creation.ipynb disponible sur Moodle.

Après l'entraînement, le modèle PyTorch doit être exporté au format ONNX (ONNX = Open Neural Network Exchange). Ce format fournit une représentation commune pour les réseaux de neurones et facilite le transfert d'un modèle entraîné depuis un framework d'apprentissage profond tel que PyTorch vers une chaîne d'outils de déploiement embarqué.

Cette étape est importante car les outils de déploiement d'IA STM32 n'utilisent pas directement le fichier PyTorch .pth. Ce fichier .pth ne stocke que les poids du modèle entraîné, tandis que la chaîne d'outils de déploiement a besoin d'un graphe de calcul complet qui décrit la structure du modèle, la forme des entrées (input shape), les opérations et les paramètres. L'exportation du modèle vers ONNX crée cette représentation portable.

Après l'entraînement, et avant l'export, il faut :

- vérifier que le modèle est exécuté sur le CPU (et le passer sur CPU si ce n'est pas le cas : si le modèle a été entraîné sur un GPU Nvidia, model et device sont sur "cuda". Pour éviter d'injecter des opérations spécifiques aux cartes graphiques Nvidia dans le graphe ONNX, il est indispensable de disposer d'un modèle exécutable sur CPU.
- passer le modèle du mode Entraînement au mode Inférence ;
- céer un tenseur d'entrée factice pour figer l'architecture. Ce tenseur peut avoir différentes formes en fonction du réseau qu'il alimente (voir Tableau 1)

Le modèle peut finalement être exporté au format ONNX en exécutant la première cellule du notebook.

Après l'exportation du modèle et avant de passer à la chaîne d'outils STM32, il est recommandé de vérifier que le fichier ONNX a bien été créé correctement et que ses prédictions sont quasi-identiques aux prédictions du modèles PyTorch grâce à la sortie ONNX Runtime (2ème et 3ème cellules du notebook).

À l'issue de cette étape, nous obtenons le fichier $NOM_DU_MODELE$.onnx. Ce fichier contient à la fois la structure du réseau de neurones et les paramètres entraînés, ce qui le rend prêt pour l'étape suivante du flux de travail : la compilation pour la cible STM32N6 à l'aide de la chaîne d'outils d'IA STM32.

## 3 Quantification

Après avoir exporté le modèle entraîné au format ONNX, l'étape suivante est la quantification, de valeurs à virgule flottante sur 32 bits à des entiers sur 8 bits. Il s'agit d'une étape d'optimisation clé pour le déploiement d'IA embarquée, car elle réduit l'utilisation de la mémoire, diminue la taille du modèle et peut améliorer la vitesse d'inférence sur des accélérateurs matériels tels que l'accélérateur Neural-ART du STM32N6.

Dans ce guide, nous utilisons la quantification statique post-entraînement (Post-Training Static Quantization). Contrairement à la quantification dynamique, la quantification statique nécessite un petit jeu de données de calibration. Lors de la calibration, des échantillons d'entrée représentatifs sont

3

---

TABLE 1 – Formes (*shapes*) génériques du tenseur factice selon le type de modèle.

|  Type de modèle / donnée | Shape générique | Détail des dimensions | Exemple concret  |
| --- | --- | --- | --- |
|  **Données tabulaires / Capteurs simples** (MLP, réseaux denses) | (N, F) | **N** : Batch size **F** : Nombre de caractéristiques (*features*) | (1, 12) pour 12 valeurs de capteurs à un instant T  |
|  **Séries temporelles / Audio / Signaux** (RNN, LSTM, GRU, Conv1D) | (N, L, F) ou (N, C, L) | **N** : Batch size **L** : Longueur de la séquence (temps) **F** / **C** : Nombre de canaux ou variables | (1, 100, 3) pour 100 mesures d'un accéléromètre 3 axes (X, Y, Z)  |
|  **Texte / NLP** (Transformers, BERT, LLM) | (N, L) | **N** : Batch size **L** : Nombre de *tokens* (mots/sous-mots) | (1, 128) pour une phrase de 128 tokens (entiers torch.randint)  |
|  **Images 2D** (CNN, Vision Transformers) | (N, C, H, W) | **N** : Batch size **C** : Canaux (1 gris, 3 RGB) **H, W** : Hauteur, Largeur | (1, 3, 224, 224) pour une photo couleur standard  |
|  **Vidéo / Imagerie médicale 3D** (Conv3D) | (N, C, D, H, W) | **D** : Profondeur (*Depth*) ou nombre d'images (*frames*) | (1, 3, 16, 112, 112) pour un clip de 16 images  |

passés dans le modèle afin que l'outil de quantification puisse estimer les plages d'activation du réseau. Ces plages sont ensuite utilisées pour insérer des opérations de quantification et de déquantification dans le graphe ONNX.

La Fig. 3 décrit les différentes étapes pour réaliser cette opération.

Cette étape est menée à bien par le code de la 5ème cellule.

Après quantification, il est important de vérifier que le modèle en INT8 fournit toujours des prédictions satisfaisantes (6ème cellule).

À l'issue de cette étape, nous obtenons un modèle ONNX INT8. Comparé au modèle FP32 d'origine, le modèle quantifié est mieux adapté au déploiement embarqué car il réduit l'empreinte mémoire et utilise des opérations sur entiers qui s'alignent mieux avec le pipeline d'accélération du STM32N6. L'étape suivante consiste à importer ce modèle dans la chaîne d'outils d'IA STM32 et à générer le code embarqué pour la carte Nucleo.

## 4 Compilation pour le STM32N6

Après avoir obtenu le modèle ONNX quantifié en INT8, l'étape suivante consiste à le compiler pour la cible STM32N6. Cette étape convertit la représentation ONNX générique en fichiers pouvant être intégrés dans un projet de d'application STM32.

Dans ce guide, nous utilisons l'outil en ligne de commande STEdgeAI pour générer le code d'IA

4

---

### Quantization Workflow

From a trained model to an INT8 ONNX model ready for STM32N6 deployment


> **[Figure : img-3.jpeg]**
> **Type de figure :** Diagramme de flux horizontal (organigramme de processus) composé de six étapes numérotées de 1 à 6, reliées par des flèches allant de gauche à droite. Chaque étape est une boîte arrondie à en-tête coloré, avec un numéro dans un cercle, une icône, un titre, une description et, pour certaines, un nom de fichier.
> 
> **Contenu des étapes :**
> 
> 1. **(cercle bleu) FP32 ONNX Model** : icône d'un réseau de neurones (nœuds reliés). Étiquette « FP32 ». Texte : « Start from the exported ONNX model (float32). » Nom de fichier en bleu : *mnist_small_cnn.onnx*.
> 
> 2. **(cercle vert) ONNX Preprocessing & Shape Inference** : icône d'engrenage avec une coche. Texte : « Optimize the graph and infer shapes to make the model easier to quantize. » Nom de fichier en vert : *mnist_small_cnn_preprocessed.onnx*.
> 
> 3. **(cercle jaune/doré) Calibration Data Preparation** : icône de base de données (cylindres empilés) et petite grille de chiffres (3 7 1 / 5 0 9 / 6 2 8), évoquant des images MNIST. Texte : « Use a representative dataset (e.g., MNIST training set) to calibrate activation ranges. » Étiquette orange « Calibration Loader ».
> 
> 4. **(cercle violet) Calibration (Range Estimation)** : icône d'histogramme (barres) surmonté d'une double flèche horizontale indiquant une plage. Texte : « Run the model on the calibration data to estimate activation min/max ranges. »
> 
> 5. **(cercle turquoise) INT8 Quantization (Static)** : icônes de deux blocs « Q » et « DQ » reliés par une flèche. Texte : « Insert Quantize (Q) and Dequantize (DQ) nodes and convert weights and activations to INT8 (QDQ format). »
> 
> 6. **(cercle rouge) INT8 ONNX Model** : icône de réseau de neurones avec étiquette « INT8 ». Texte : « Obtain the quantized model ready for STM32 AI toolchain compilation. » Nom de



> **[Figure : img-4.jpeg]**
> Il s'agit d'une bannière horizontale, de type infographie, sur fond blanc.
> 
> **À gauche** : un encadré arrondi bleu foncé (teal) contient le titre en blanc, « Key Benefits » (avantages clés).
> 
> **À droite**, quatre blocs disposés côte à côte, chacun avec une icône colorée à gauche, un titre en gras et une courte description :
> 
> 1. **Icône bleue** (puce électronique ou circuit) : « **Smaller model size** » (modèle plus petit), avec la précision « ~4x smaller than FP32 » (environ 4 fois plus petit qu'en FP32).
> 2. **Icône verte** (jauge ou compteur de vitesse) : « **Faster inference** » (inférence plus rapide), décrit par « Better performance on integer accelerators » (meilleures performances sur les accélérateurs entiers).
> 3. **Icône violette** (batterie dont la jauge est presque pleine) : « **Lower power consumption** » (consommation électrique réduite), décrit par « More efficient on-device inference » (inférence embarquée plus efficace).
> 4. **Icône violette** (puce mémoire) : « **Reduced memory footprint** » (empreinte mémoire réduite), décrit par « Lower RAM and Flash usage » (utilisation de la RAM et de la mémoire Flash réduite).
> 
> Le texte est en noir ou gris foncé, sobre et lisible. Le message général présente les bénéfices d'une quantification des modèles d'apprentissage automatique (passage de FP32 à des entiers) pour le déploiement sur appareil embarqué (edge, microcontrôleurs).


Goal: Convert the FP32 ONNX model into an INT8 ONNX model with minimal accuracy loss, optimized for efficient inference on the STM32N6 Nucleo board.

FIGURE 3 – Etapes de quantification pour le déployement sur STM32N6

embarquée. L'entrée est le modèle ONNX INT8 produit dans la section précédente. La cible est définie sur stm32n6, et la configuration de l'accélérateur Neural-ART est fournie via un fichier JSON spécifique à la carte NUCLEO-N657X0-Q.

L'étape de compilation produit plusieurs fichiers générés, notamment le code source du réseau, les fichiers d'en-tête (header files) et les données binaires requises par l'application embarquée. Ces fichiers sont ensuite copiés dans le dossier du projet de micrologiciel. Dans ce flux de travail, les données du réseau générées sont également converties en un fichier .hex afin de pouvoir être programmées à la bonne adresse mémoire externe.

Le script pour compiler votre modèle est sur Moodle (Compilation.sh). Pour l'exécuter :

$ cd $CHEMIN_VERS_LE_SCRIPT$

$ sudo chmod +x Compilation.sh

$ sudo ./Compilation.sh

Les fichiers nécessaires à la compilation, situés dans le dossier du projet STM32, sont :

— user_neuralart_NUCLEO-N657X0-Q.json
— my_mpools/stm32n6-app2_NUCLEO-N657X0-Q.mpool

Dans le script :

--model désigne le modèle ONNX quantifié généré à l'étape précédente;
--target stm32n6 spécifie de générer du code pour la famille de MCU STM32N6;
--st-neural-art fournit la configuration de l'accélérateur Neural-ART pour la carte cible;
--input-data-type uint8 définit le type des données du tenseur d'entrées attendues par le réseau.

Les fichiers générés sont placés dans le dossier st_ai_output. Le script copie ensuite les dossiers essentiels dans le dossier de projet d'application NUCLEO-N657X0-Q. A la fin de l'exécution du script,

5

---

### STM32N6 Compilation Workflow

From INT8 ONNX model to firmware-ready files


> **[Figure : img-5.jpeg]**
> # Description de la figure
> 
> **Type de figure :** Infographie en organigramme vertical (flux de travail), composé de six étapes numérotées dans des cercles bleus, reliées par des flèches descendantes. Le fond est clair et les titres sont en gras.
> 
> **Contenu, étape par étape :**
> 
> 1. **INT8 ONNX model** : « Quantized model obtained after post-training quantization ». Une icône de fichier affiche le nom `BNCH_DU_MODELES_int8.onnx`.
> 
> 2. **STEdgeAI generation for STM32N6** : « Use STEdgeAI to generate optimized AI network files for the STM32N6 target and Neural-ART accelerator ». À droite, une icône de terminal (>_) et un extrait de commande `stedgeai generate` avec les options `--model`, `--target stm32n6`, `--st-neural-art` et `--input-data-type uint8`.
> 
> 3. **Generated network source files** : quatre icônes de fichiers C et h (`network.c`, `network_activations.h`, `stai_network.c`, `stai_network.h`), accompagnées d'une icône binaire (chiffres 1010 0101) nommée `network_atonbuf.xSP2.raw`.
> 
> 4. **Copy files into the Nucleo firmware project** : un dossier `st_ai_output` pointe par une flèche violette vers le dossier `NUCLEO-N657X0-Q`, qui contient les fichiers `network.c`, `network_activations.h`, `stai_network.c`, `stai_network.h` et `network_data.xSP2.bin`.
> 
> 5. **Convert network binary data to HEX** : le fichier binaire `network_data.xSP2.bin` passe par un engrenage portant la commande `arm-none-eabi-objcopy --change-addresses 0x70000000`, puis devient `network_data.hex`, représenté par une icône affichant des lignes hexadécimales.
> 
> 6. **Ready for firmware build and flashing** : une suite de quatre icônes horizontales : « Build Project » (symbole </>), « NUCLEO-N657X0-Q » (icône de puce), « Flash » (éclair bleu) et « Run Inference on STM32N6 » (coche verte). La légende précise : « Build the firmware project and flash the application and AI data to the STM32N6 Nucleo board ».
> 
> **Couleurs


FIGURE 4 – Etapes de compilation pour le déployement sur STM32N6

les fichier suivant doivent apparaître dans ce dossier :

network.c
network_ecblobs.h
stai_network.c
stai_network.h
network_data.xSPI2.bin
network_data.hex

Les fichiers .c et .h contiennent l'interface réseau utilisée par l'application. Le fichier network_data.xSPI2.bin contient les données du modèle générées pour la mémoire externe. Le fichier final network_data.hex est produit à partir du binaire à l'aide de arm-none-eabi-objcopy, avec l'adresse de base définie à 0x70380000. Cette adresse doit correspondre au mappage mémoire attendu par le projet d'application STM32N6.

À l'issue de cette étape, le modèle ONNX a été transformé en fichiers réseau prêts pour le STM32N6. Ces fichiers peuvent désormais être inclus dans le projet d'application Nucleo, compilés avec STM32CubeIDE et programmés sur la carte. L'étape suivante consiste justement à compiler l'ap-

6

---

plication et à programmer à la fois le code de l'application et les données réseau générées sur la carte Nucleo STM32N6.

## 5 Déploiement sur la carte Nucleo

Afin de pouvoir programmer le modèle et le code, les jumpers BOOT0 et BOOT1 doivent être placés dans les positions détaillées dans la Fig. ?? :


> **[Figure : img-6.jpeg]**
> **Type de figure :** Photographie en couleurs, en vue de dessus, d'une carte électronique de développement.
> 
> **Sujet principal :** Une carte de développement de type Nucleo (STMicroelectronics), avec un circuit imprimé blanc/gris clair couvert de composants noirs et de sérigraphies blanches.
> 
> **Éléments visibles :**
> - **Logo ST** (logo STMicroelectronics) en bas à gauche, sur la carte.
> - **Microcontrôleur principal** : un grand boîtier carré noir au centre-gauche, probablement le MCU de la carte.
> - **Autres composants** : plusieurs petits composants électroniques noirs (résistances, condensateurs, circuits intégrés) dispersés sur la carte, ainsi qu'un composant plus grand au centre-droit.
> - **Connecteurs :** des rangées de broches noires (headers) le long des bords supérieur et inférieur. À droite, un connecteur USB de type B noir, relié à un câble USB noir qui sort de l'image vers la droite.
> - **LEDs :** une LED jaune-verte allumée au centre supérieur, près du microcontrôleur, et une LED verte ou jaune-verte allumée en bas à droite, à côté d'une petite LED rouge/orangée.
> - **Sérigraphies :** de nombreux textes et symboles blancs (repères de broches, références de composants) sur le PCB, peu lisibles à cette résolution.
> 
> **Couleurs significatives :** Le blanc/gris clair du PCB, le noir des composants et connecteurs, et les lumières jaune-verte et rouge des LEDs, qui indiquent que la carte est alimentée et en fonctionnement.
> 
> **Contexte :** Arrière-plan gris clair/beige, probablement une surface de travail. L'image est de résolution modeste et légèrement floue sur les détails fins.


FIGURE 5 – Positions des jumpers BOOT0 et BOOT1

### 5.1 Modèle

Après avoir compilé le modèle pour le STM32N6, l'étape suivante consiste à déployer les données du modèle générées sur la carte NUCLEO-N657X0-Q. À ce stade, le modèle a déjà été converti d'ONNX en fichiers compatibles STM32N6, et les données binaires du réseau ont été converties en un fichier HEX.

Dans ce guide, le modèle est programmé à l'aide de STM32CubeProgrammer. Le fichier programmé à cette étape est network_data.hex. Ce fichier contient les données compilées du réseau générées à l'étape précédente. Dans le script de compilation, les données binaires du modèle ont été converties au format HEX à l'aide de arm-none-eabi-objcopy, avec les données du modèle mappées à l'adresse mémoire externe 0x70380000. Cette adresse est importante car elle doit correspondre à l'emplacement mémoire attendu par l'application pour les données du réseau. Lorsque l'application s'exécute sur la carte STM32N6, elle accède aux poids du modèle et aux données du réseau depuis cette région mémoire programmée.

Pour programmer les données du modèle, connectez la carte Nucleo au PC via USB, ouvrez STM32CubeProgrammer et sélectionnez l'interface de connexion appropriée. Après vous être connecté à la cible, chargez le fichier network_data.hex et lancez l'opération de programmation. Une fois la programmation terminée, STM32CubeProgrammer peut vérifier que les données ont bien été écrites dans la mémoire cible.

À l'issue de cette étape, les données compilées du modèle sont stockées sur la carte et prêtes à être utilisées par l'application. L'étape suivante consiste à compiler et flasher le micrologiciel de l'application, qui chargera l'interface réseau générée et exécutera l'inférence à l'aide des données du modèle programmées.

Avant de flasher le code sur la carte, celle-ci doit être placée en mode développement en configurant les broches BOOT0 et BOOT1 comme indiqué sur l'image ci-dessous.

### 5.2 Code

Après avoir programmé les données du modèle sur la carte, l'étape suivante consiste à déployer l'application. Ce code initialise le matériel du STM32N6, configure l'environnement d'exécution (run-

7

---

Deploy to Nucleo Board – Programming Model Data

Program the generated network_data.hex to the NUCLEO-N657X0-Q board using STM32CubeProgrammer


> **[Figure : img-7.jpeg]**
> **Type de figure :** infographie verticale en six étapes numérotées (1 à 6), présentant un flux de travail pour déployer un modèle de réseau de neurones sur une carte de développement.
> 
> **Fond et couleurs :** fond blanc, cadres gris clair, numéros dans des pastilles bleues, flèches bleues et grises, et une coche verte pour la validation.
> 
> **Contenu par étape :**
> 
> 1. **Generated network_data.hex** : à gauche, une icône de fichier « BIN » (suite de 0 et de 1) nommée *network_data.xSP2.bin*. Une flèche mène à un engrenage portant la commande *arm-none-eabi-objcopy --change-addresses 0x70380000*. Une seconde flèche mène à une icône de fichier « HEX » nommée *network_data.hex*. Le texte indique que le binaire du modèle a été converti en HEX lors de la compilation.
> 
> 2. **Open STM32CubeProgrammer** : logo STM32 CubeProgrammer et écran d'ordinateur portable affichant le menu de l'application (Connect, Open file, Erasing & Programming, Verify).
> 
> 3. **Connect to the NUCLEO-N657X0-Q board** : photo de la carte NUCLEO-N657X0-Q reliée au PC par un câble USB et une connexion ST-LINK.
> 
> 4. **Program the HEX file** : maquette d'interface avec un panneau « File » (bouton *Open file*, fichier *network_data.hex*), un panneau « Target memory settings » (champs *Start address* et *Length*) et une option « Erase before programming » activée (interrupteur bleu). Un bouton bleu *Start Programming* clôt l'étape.
> 
> 5. **Verify the programmed memory** : maquette d'un panneau *Verify* avec les champs *Start address* et *Length* et un bouton *Verify*. À droite, un cercle vert avec une coche et le texte « Verification successful – The memory content is valid ».
> 
> 6. **Model data ready for firmware execution** : schéma d'une puce « External Memory (Octo-SPI / XSPI2) » contenant « Model Data (network_data.hex) », à l'adresse 0x70380000. Une flèche mène à la carte, où une puce représente le « STM32N6 Firmware (Inference Execution) ».
> 
> **Message général :** la chaîne va de la conversion du modèle en HE


FIGURE 6 – Etapes du déployement du modèle sur STM32N6

time) Neural-ART, connecte l'interface réseau générée aux poids du modèle programmés, reçoit les données d'entrée, exécute l'inférence et renvoie le résultat.

Dans ce guide, le code de l'application est programmé sur la carte NUCLEO-N657X0-Q à l'aide de STM32CubeIDE. Alors que l'étape précédente programmait le fichier de données du modèle network_data.hex, cette étape programme l'application elle-même, générée et compilée à partir du projet STM32CubeIDE.

Un code source générique, à compléter, est disponible sur Moodle. Dans les paragraphes qui suivent, les parties essentielles nécessaires à la compréhension de la méthodologie de déploiement sont détaillées.

Le fichier main.c définit l'application embarquée exécutée par le STM32N6. Au démarrage, le code, par la fonction Hardware_Init, initialise le matériel de la carte configure le système d'horloge, active les mémoires RAM du NPU, initialise la console UART, configure la mémoire externe XSPI NOR, active l'accès mappé en mémoire (memory-mapped access) et prépare les paramètres de sécurité et de cache requis par le NPU.

Un point clé de l'application est l'adresse des poids du modèle :

#define NETWORK_WEIGHTS_XSPI2_BASE_ADDR ((uintptr_t)0x70380000U)

Cette adresse doit correspondre à celle utilisée lors de la conversion et de la programmation de network_data.hex. À l'étape précédente, les données du modèle ont été programmées à l'adresse

8

---

### Deploy Code to Nucleo Board – Workflow

Program the firmware application using STM32CubeIDE


> **[Figure : img-8.jpeg]**
> **Type de figure :** infographie verticale en 6 étapes numérotées, reliées par des flèches bleues. Elle décrit un flux de travail pour déployer un réseau de neurones sur une carte de développement.
> 
> **Étape 1 : « main.c and generated network files »**
> Cinq icônes de fichiers représentent le code source : trois fichiers C (« main.c », « network.c », « stm32_network.c » environ) et deux fichiers d'en-tête « .h » (« network_ecblob.h » et un autre fichier d'en-tête). Ces fichiers sont prêts à être utilisés dans le projet.
> 
> **Étape 2 : « Open the STM32CubeIDE project »**
> Logo bleu « STM32 CubeIDE » à droite. Une capture d'écran de l'IDE montre l'explorateur de projet à gauche (arborescence de dossiers) et un éditeur de code à droite. Le texte indique d'ouvrir le projet « NUCLEO-N657X0-Q ».
> 
> **Étape 3 : « Build the firmware application »**
> Icône d'un marteau au-dessus du texte « Build Project ». À droite, une capture de la console de compilation (« Build Console ») affiche : « Building target: NUCLEO-N657X0-Q.elf », « Invoking: GNU C Linker », « Finished building: NUCLEO-N657X0-Q.elf », puis « Build finished. 0 errors, 0 warnings » en bleu.
> 
> **Étape 4 : « Connect the NUCLEO-N657X0-Q board »**
> Illustration d'un ordinateur portable relié par un câble USB à une photo de la carte NUCLEO-N657X0-Q (carte verte avec puce et connecteurs).
> 
> **Étape 5 : « Program and debug/run the application »**
> Trois icônes en ligne : une puce (« Program (Firmware Download) »), un insecte (« Debug (Optional) »), un bouton de lecture vert (« Run (Application) »). Le texte précise d'utiliser STM32CubeIDE. À droite, une capture de la console de débogage affiche des messages en anglais : application arrêtée, attente de données d'entrée, exécution de l'inférence, inférence terminée.
> 
> **Étape 6 : « Firmware ready to receive data and run inference »**
> À gauche, un PC hôte (« Host P


FIGURE 7 – Etapes du déployement de l'application sur STM32N6

0x70380000. Dans l'application, cette même adresse est transmise au réseau STAI généré à l'aide de stai_network_set_weights(), ce qui permet à l'application d'accéder aux poids du modèle stockés dans la mémoire externe.

Le réseau de neurones est initialisé dans la fonction NeuralNetwork_init(). Cette fonction initialise l'environnement d'exécution (runtime) STAI, crée l'instance du réseau, attribue les poids externes du modèle, récupère les informations sur les tenseurs d'entrée et de sortie, et connecte les tampons (buffers) d'entrée et de sortie au réseau généré.

À l'exécution, l'application entre dans une boucle d'inférence. L'accéléromètre envoie des données SPI, qui doivent être prétraitées, puis copiées dans le tampon d'entrée du réseau de neurones. L'application exécute le réseau à l'aide de :

stai_network_run(network_context, STAI_MODE_SYNC);

et renvoie enfin le tenseur de sortie ainsi que le temps d'inférence au PC via UART.

9

---

Dans STM32CubeIDE, cette étape peut être réalisée comme suit :

1. Ouvrez le projet de micrologiciel NUCLEO-N657X0-Q.
2. Assurez-vous que les fichiers générés sont inclus dans le projet (ils doivent se trouver dans "Model/NUCLEO-N657X0-Q") :

— network.c
— network_ecblobs.h
— stai_network.c
— stai_network.h

3. Assurez-vous que le fichier source de l'application, main.c, fait partie du projet.
4. Compilez le projet (Build).
5. Connectez la carte NUCLEO-N657X0-Q au PC.
6. Cliquez sur « Run » ou « Debug » dans STM32CubeIDE pour programmer l'application.

À l'issue de cette étape, la carte contient les deux composants requis pour l'inférence : les données du modèle programmées dans la mémoire externe et l'application programmée via STM32CubeIDE. Le STM32N6 est désormais prêt à traiter des données issues de l'accéléromètre et à exécuter l'inférence du réseau de neurones directement sur la carte.

# Annexe

La souris a été conçue pour une carte NXP. Son brochage n'est pas adapté à la carte STM32 NUCLEO-N657X0-Q. Les broches devront donc être reroutées grâce à des fils selon le schéma suivant :


> **[Figure : img-9.jpeg]**
> **Type de figure :** Schéma de brochage (pinout) d'un module électronique, présenté comme une grille de cellules rectangulaires bleu foncé sur deux rangées et sept colonnes, avec des flèches vertes indiquant les connexions.
> 
> **Rangée supérieure (bleu foncé, texte blanc, en majuscules) :** de gauche à droite : VDD, GND, SCK, MISO, MOSI, CS, INT.
> 
> **Rangée inférieure (bleu foncé, texte blanc) :** de gauche à droite : NC, BTN, NC, NC, LED_RED, LED_GREEN, LED_BLUE. « NC » signifie « non connecté ».
> 
> **Étiquettes et flèches vertes :**
> - **Au-dessus de la rangée supérieure**, des flèches vertes pointant vers le haut portent les étiquettes suivantes, de gauche à droite : VDDIO5 (au-dessus de VDD), GND, PC10 (au-dessus de SCK), PC14 (au-dessus de MISO), une flèche sans étiquette visible au-dessus de MOSI, PC15 (au-dessus de CS) et PC3 (au-dessus de INT).
> - **Sous la rangée inférieure**, des flèches vertes portent les étiquettes suivantes : PC13 (sous BTN), PF6 (sous LED_GREEN), PA2 (sous LED_BLUE) et PF5 (sous la colonne LED_RED). Ces flèches indiquent les broches physiques du microcontrôleur correspondant à chaque signal.
> 
> **Couleurs :** bleu foncé pour les cellules de fon


FIGURE 8 – Rebrochage de la souris

10