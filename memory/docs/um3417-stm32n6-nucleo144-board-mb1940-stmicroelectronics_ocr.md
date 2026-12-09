[LOGO]

UM3417

User manual

# STM32N6 Nucleo-144 board (MB1940)

## Introduction

The STM32N6 Nucleo-144 board based on the MB1940 reference board (order code NUCLEO-N657X0-Q) provides an affordable and flexible way for users to try out new concepts and build prototypes by choosing from the various combinations of performance and power-consumption features provided by the STM32N6 microcontroller.

The STM32 Nucleo-144 board offers an easy means to expand the functionality of the Nucleo open development platform with a wide choice of specialized shields through several expansion connectors:

- ARDUINO® Uno V3 connector
- ST morpho headers providing access to the MCU I/O pins

The STM32N6 Nucleo-144 board does not require any separate probe as it integrates the STLINK-V3EC debugger/programmer.

The STM32N6 Nucleo-144 board comes with the STM32 comprehensive free software libraries and examples available with the STM32CubeN6 MCU Package.

Figure 1. NUCLEO-N657X0-Q top view


> **[Figure : img-0.jpeg]**
> **Type de figure :** Photographie en vue de dessus d'une carte de développement électronique, prise sur fond blanc.
> 
> **Description générale :** La carte est de couleur blanc-bleu clair, de forme allongée et verticale. Elle est couverte de pistes et de composants électroniques, et son marquage « MB1940C » est imprimé sur le côté gauche.
> 
> **Éléments principaux :**
> - **Logo ST** (STMicroelectronics) en haut à droite, dans un carré bleu.
> - **Microcontrôleur central :** un grand boîtier carré noir, situé au centre de la carte.
> - **Connecteurs de bord :** deux rangées de connecteurs femelles noirs, longues et verticales, sur les bords gauche et droit, typiques du format Nucleo-144.
> - **Connecteurs USB :** un port USB de type B en haut et un autre en bas, de couleur argentée.
> - **Connecteur Ethernet RJ45 :** en bas à droite, de couleur métallique, avec sa prise visible.
> - **Connecteur ruban (nappe) :** un petit connecteur blanc sur le bord gauche, au milieu-bas.
> - **Boutons et LED :** un bouton-poussoir bleu en bas à gauche et une LED ou un bouton en bas à droite.
> - **Autres composants :** plusieurs petits circuits intégrés, condensateurs et résistances, ainsi qu'un petit connecteur doré en bas à gauche.
> 
> **Couleurs significatives :** Fond de la carte blanc-bleu, boîtiers noirs pour les puces et les connecteurs, éléments métalliques argentés (USB, RJ45) et logo ST bleu et blanc.
> 
> **Contexte :** Il s'agit très probablement d'une carte de développement de type STM32 Nucleo-144, destinée au prototypage de systèmes embarqués. Aucun graphe, axe ou tableau n'est présent.


Pictures are not contractual.

Figure 2. NUCLEO-N657X0-Q bottom view


> **[Figure : img-1.jpeg]**
> **Type de figure :** photographie en vue de dessus d'une carte électronique de développement, prise de face sur fond blanc, orientation verticale.
> 
> **Description générale :** Le circuit imprimé blanc est rectangulaire et allongé. Il porte deux rangées de connecteurs femelles dorés sur ses bords gauche et droit, avec des rangées de broches en pas standard. Quatre connecteurs noirs de type barrette sont placés aux coins supérieur et inférieur.
> 
> **Éléments visibles :**
> - **Partie supérieure :** un petit logo bleu d'ST Microelectronics est visible en haut à gauche. Au centre, une zone blanche rectangulaire ressemble à une étiquette ou à un emplacement de marquage. Une petite inscription sérigraphiée est présente à droite.
> - **Marquages de conformité au centre-droit :** le logo **FC** (Federal Communications Commission), **UK CA** et **CE**, tous en bleu.
> - **Partie centrale :** plusieurs composants électroniques de petite taille (circuits intégrés, résistances, condensateurs) sont répartis sur le PCB. Des sérigraphies bleu clair et noires indiquent les repères et les noms des composants. Quelques points dorés ou cuivrés correspondent à des pastilles de soudure ou à des vias.
> - **Partie inférieure :** un connecteur noir rectangulaire, probablement de type USB, est situé en bas à gauche. Un régulateur de tension ou un circuit intégré noir est visible en bas à droite.
> - **Logos en bas :** à gauche, le logo **RoHS** (conformité à la directive sur les substances dangereuses), avec une pastille verte. Au centre-droit, le symbole **WEEE** (poubelle barrée, recyclage des déchets électroniques). À droite, un petit cercle bleu contenant un chiffre.
> 
> **Couleurs dominantes :** blanc du PCB, bleu pour les sérigraphies et logos, dorés pour les connecteurs, noir pour les composants et connecteurs.
> 
> **Contexte :** l'ensemble des marquages et la présence des connecteurs de type Arduino et des barrettes aux coins suggèrent une carte de développement microcontrôleur, probablement de la fa


[LOGO]

UM3417 · Rev 4 · September 2026

For further information, contact your local STMicroelectronics sales office.

www.st.com

---

[LOGO]

UM3417

Features

# 1 Features

- STM32N657X0H3Q Arm® Cortex®-M55-based microcontroller featuring ST Neural-ART Accelerator, H264 encoder, Neo-Chrom 2.5D GPU, and 4.2 Mbytes of contiguous SRAM, in a VFBGA264 package
- USB Type-C® DRP with USB 2.0 high-speed interface, dual-role-power (DRP)
- 512-Mbit Octo-SPI flash memory
- Three user LEDs
- Reset and user push-buttons
- 48 MHz and 32.768 kHz crystal oscillators
- Board connectors:
  - USB Type-C®
  - Ethernet RJ45
  - Camera module
  - MIPI20 compatible connector with trace signals
  - ARDUINO® Uno V3 connector
  - ST morpho extension pin headers for full access to most of STM32 I/Os
- Flexible power-supply options: ST-LINK USB VBUS, USB connector, or external sources
- Onboard STLINK-V3EC debugger/programmer with USB re-enumeration capability: mass storage, Virtual COM port, and debug port
- Comprehensive free software libraries and examples available with the STM32CubeN6 MCU Package
- Support of a wide choice of Integrated Development Environments (IDEs) including IAR Embedded Workbench®, MDK-ARM, and STM32CubeIDE
- Handled by STM32CubeMonitor-UCPD (STM32CubeMonUCPD) software tool

arm

Note: Arm and Cortex are registered trademarks of Arm Limited (or its subsidiaries or affiliates) in the US and/or elsewhere.

The Arm word and logo are trademarks of Arm Limited (or its subsidiaries) in the US and/or elsewhere. All rights reserved.

UM3417 - Rev 4

page 2/46

---

UM3417

Ordering information

## 2 Ordering information

To order the STM32N6 Nucleo-144 board, refer to Table 1. Additional information is available from the datasheet and reference manual of the target STM32.

Table 1. List of available products

|  Order code | Board reference | Target STM32  |
| --- | --- | --- |
|  NUCLEO-N657X0-Q | MB1940^{(1)} | STM32N657X0H3Q  |

1. Subsequently called main board in the rest of the documentation.

### 2.1 Codification

The meaning of the codification is explained in Table 2.

Table 2. Codification explanation

|  NUCLEO-XXYYZT-Q | Description | Example: NUCLEO-N657X0-Q  |
| --- | --- | --- |
|  XX | MCU series in STM32 32-bit Arm Cortex MCUs | STM32N6 series  |
|  YY | MCU product line in the series | STM32N6x7  |
|  Z | STM32 package pin or ball count: • X for 264 pins | 264 pins  |
|  T | STM32 flash memory size: • 0 for 0-1 Kbyte | 0 Kbyte  |
|  -Q | STM32 has an internal SMPS function | Internal SMPS  |

UM3417 - Rev 4

page 3/46

---

UM3417

Development environment

### 3 Development environment

### 3.1 System requirements

- Multi-OS support: Windows® 10 or 11, Linux® 64-bit, or macOS®
- USB Type-A or USB Type-C® to USB Type-C® cable

Note: macOS® is a trademark of Apple Inc., registered in the U.S. and other countries and regions.

Linux® is a registered trademark of Linus Torvalds.

Windows is a trademark of the Microsoft group of companies.

### 3.2 Development toolchains

- IAR Systems® - IAR Embedded Workbench®(1)
- Keil® - MDK-ARM(1)
- STMicroelectronics - STM32CubeIDE

1. On Windows® only.

### 3.3 Demonstration software

The demonstration software, included in the STM32Cube MCU Package corresponding to the on-board microcontroller, is preloaded in the STM32 flash memory for easy demonstration of the device peripherals in standalone mode. The latest versions of the demonstration source code and associated documentation can be downloaded from www.st.com.

### 3.4 EDA resources

All board design resources, including schematics, EDA databases, manufacturing files, and the bill of materials, are available from the NUCLEO-N657X0-Q product page at www.st.com.

UM3417 - Rev 4

page 4/46

---

UM3417

Conventions

# 4 Conventions

Table 3 provides the conventions used for the ON and OFF settings in the present document.

Table 3. ON/OFF convention

|  Convention | Definition  |
| --- | --- |
|  Jumper JPx ON | Jumper fitted  |
|  Jumper JPx OFF | Jumper not fitted  |
|  Jumper JPx [1-2] | Jumper fitted between pin 1 and pin 2  |
|  Solder bridge SBx ON | SBx connections closed by 0 Ω resistor  |
|  Solder bridge SBx OFF | SBx connections left open  |
|  Resistor Rx ON | Resistor soldered  |
|  Resistor Rx OFF | Resistor not soldered  |
|  Capacitor Cx ON | Capacitor soldered  |
|  Capacitor Cx OFF | Capacitor not soldered  |

UM3417 - Rev 4

page 5/46

---

UM3417
Safety recommendations

## 5 Safety recommendations

### 5.1 Targeted audience

This product targets users with at least basic electronics or embedded software development knowledge such as engineers, technicians, or students. This board is not a toy and is not suited for use by children.

### 5.2 Handling the board

This product contains a bare printed circuit board and like all products of this type, the user must be careful about the following points:

- The connection pins on the board might be sharp. Be careful when handling the board to avoid hurting yourself
- This board contains static-sensitive devices. To avoid damaging it, handle the board in an ESD-proof environment.
- While powered, do not touch the electric connections on the board with your fingers or anything conductive. The board operates at a voltage level that is not dangerous, but components might be damaged when shorted.
- Do not put any liquid on the board and avoid operating the board close to water or at a high humidity level.
- Do not operate the board if dirty or dusty.

### 5.3 Delivery recommendations

Before the first use, inspect the board for any damage that may have occurred during shipment. Ensure that all socketed components are securely fixed in their sockets and that nothing is loose in the plastic bag.

### 5.4 Power supply

A power supply unit or auxiliary equipment complying with the EN 62368-1:2014+A11:2017 standard (or the one replacing it) and safety extralow voltage (SELV/ES1) with limited power capability (LPS/PS2) must power this equipment.

UM3417 - Rev 4

page 6/46

---

UM3417

Quick start

# 6 Quick start

The STM32N6 Nucleo-144 board is a low-cost and easy-to-use development kit, to evaluate quickly and start development with an STM32N657X0H3Q microcontroller in a VFBGA264 package. Before installing and using the product, accept the evaluation product license agreement from the www.st.com/epla webpage. For more information on the STM32N6 Nucleo-144 board and demonstration software, visit the www.st.com/stm32nucleo webpage.

# 6.1 Getting started

Follow the sequence below to configure the STM32N6 Nucleo-144 board and launch the demonstration application (refer to Figure 5 for component location):

1. Check the jumper position on the board (refer to Section 6.2 for default board configuration).
2. To identify the device interfaces from the host PC, before connecting the board, install the STLINK-V3EC USB driver available on the www.st.com website.
3. Connect the STM32N6 Nucleo-144 board to a PC with a USB cable (USB Type-A or USB Type-C® to USB Type-C®) through the USB connector (CN10) to power the board.
4. The 5V_PWR (LD1), COM (LD9), and PWR status (LD4) LEDs light up and the red LED (LD5) blinks.
5. Press the blue user button (B1). The LED (LD5) changes blinking at three speeds.
6. Download the demonstration software and several software examples that help to use the STM32 Nucleo features. These are available on the www.st.com website.
7. Develop your application using the available examples.

# 6.2 Default board configuration

By default, the STM32N6 Nucleo-144 board is configured with ST-LINK power.

UM3417 - Rev 4

page 7/46

---

ST

UM3417

Quick start

The default jumper configuration and voltage setting are shown in Table 4.

Table 4. Default jumper configuration

|  Jumper | Definition | Default position | Comment  |
| --- | --- | --- | --- |
|  CN9 | 5V power selection (user USB power source selection) | [1-2] | 5V from STLINK-V3EC  |
|  JP1 | BOOT0 selection | [1-2] | Boot pin flash/serial selection  |
|  JP2 | BOOT1 selection | [1-2] | Boot in flash mode  |
|  JP3 | STLK_RST | OFF | -  |

Figure 3. Default board configuration


> **[Figure : img-2.jpeg]**
> Il s'agit d'une **photo en vue de dessus d'une carte électronique de développement** de type NUCLEO (STMicroelectronics). Le circuit imprimé est **blanc et bleu**, avec des composants noirs et des connecteurs métalliques. La carte est disposée verticalement, avec le connecteur USB en haut et le connecteur Ethernet en bas.
> 
> **Éléments principaux :**
> - **Au centre :** un grand circuit intégré carré noir, le microcontrôleur, marqué du logo ST (ST bleu et blanc). Au-dessus, un petit composant carré noir à logo ST.
> - **Sur les bords gauche et droit :** deux rangées verticales de connecteurs à broches femelles noirs, très visibles, qui servent à brancher des modules d'extension.
> - **En haut :** un connecteur USB de type B métallique (argenté), ainsi que des connecteurs et des composants électroniques.
> - **En bas à droite :** un grand connecteur Ethernet RJ45 métallique.
> - **En bas à gauche :** un connecteur plat à nappe (FFC) pour câble ruban.
> - **Aux extrémités inférieures :** un connecteur USB de type C et des boutons-poussoirs (un bleu en bas à gauche, un rouge ou bleu en bas à droite).
> - **Sur les bords extérieurs :** deux rangées de broches dorées, à l'arrière-plan.
> 
> **Annotations (lignes et textes noirs ajoutés) :**
> - **« ST-LINK RST (JP3) »** : pointe vers un petit bouton ou cavalier près du coin supérieur droit, dans la zone du programmateur ST-LINK.
> - **« JP1 [1-2] »** et **« JP2 [1-2] »** : pointent vers deux cavaliers jaunes et noirs au centre supérieur, qui sélectionnent les modes d'alimentation.
> - **« CN9 [1-2] »** : pointe vers un connecteur à trois broches à droite des cavaliers, près du texte de silkscreen indiquant des tensions (« 3-6V », « USB_5V », « 5-6V »).
> - **« MB1940C »** : étiquette de référence de la carte, partiellement masquée.
> 
> Le schéma montre donc une carte NUCLEO avec ses cavaliers de configuration d'alimentation, son microcontrôleur central et ses connecteurs d'extension.


DT5958SV2

UM3417 - Rev 4

page 8/46

---

ST

UM3417

Hardware layout and configuration

# 7 Hardware layout and configuration

The STM32N6 Nucleo-144 board is designed around the STM32N657X0H3Q microcontroller in a VFBGA264 package.

Figure 4 shows the connections between the STM32 and its peripherals (STLINK-V3EC, flash memory, push-buttons, LEDs, USB, ST morpho headers). Figure 5 shows the location of these features on the STM32N6 Nucleo-144 board.

The mechanical dimensions of the board are shown in Figure 7.

## 7.1 Hardware board diagram and layout

Figure 4. Hardware block diagram


> **[Figure : img-3.jpeg]**
> **Type de figure :** schéma fonctionnel (diagramme en blocs) d'une carte de développement à microcontrôleur STM32, de type Nucleo. Fond blanc, blocs en rectangles, liaisons en traits fins avec flèches.
> 
> **Disposition générale :**
> 
> - **Haut (gris) :** un bloc « USB Type-C® connector » relié vers le bas à un grand bloc blanc « Embedded STLINK-V3EC ». Ce dernier contient deux sous-blocs, « SWD » et « VCP UART ».
> 
> - **Centre :** un grand bloc blanc « STM32 microcontroller », qui occupe la partie médiane. Il contient en haut deux sous-blocs « SWD » et « VCP UART », reliés à ceux du ST-LINK. Sur sa droite, trois sous-blocs « LED1 », « LED2 » et « LED3 ». Sur ses côtés gauche et droit se trouvent des blocs « I/O ». À droite apparaît aussi un bloc « Octo-SPI ». En bas, deux blocs « USB » et « RMII ».
> 
> - **Gauche et droite (gris, verticaux) :** à gauche, un long bloc « ST morpho extension header » en bord extérieur et un bloc « ARDUINO® connector » vers l'intérieur, tous deux reliés aux I/O. À droite, la configuration est symétrique : « ARDUINO® connector » vers l'intérieur et « ST morpho extension header » en bord extérieur.
> 
> - **Bas :** « USB Type-C® connector » sous le bloc USB, « RJ45 connector » sous le bloc RMII. Un bloc « Flash memory » est placé à droite, en dessous du bloc Octo-SPI, avec une liaison vers celui-ci.
> 
> **Éléments colorés significatifs :**
> - Bloc **bleu** « User button (B1) » en bas à gauche.
> - Bloc **noir** à texte blanc « Reset button (B2) » en bas à droite.
> - Tous les connecteurs et en-têtes sont en **gris clair**, les blocs internes en blanc.
> 
> **Informations contextuelles :** le schéma montre l'architecture interne et les interfaces de la carte (programmation et débogage via ST-LINK, port USB, Ethernet RJ45, mémoire Flash externe, connecteurs d'extension Arduino® et ST morpho), sans valeurs numériques ni axes.


ST1M3417

UM3417 - Rev 4

page 9/46

---

ST

UM3417

Hardware layout and configuration

Figure 5. NUCLEO-N657X0-Q board top layout


> **[Figure : img-4.jpeg]**
> **Type de figure :** photographie annotée (vue de dessus) d'une carte de développement électronique STMicroelectronics de type Nucleo, avec des légendes en bleu foncé reliées au composant par des lignes de repère roses ou magenta.
> 
> **Support :** circuit imprimé blanc-bleuté aux dimensions d'une carte de développement, orientée verticalement. Les composants sont noirs, gris ou argentés. Un code de référence, « DT50657V1 », figure en petit texte vertical sur le bord droit.
> 
> **Éléments en haut :**
> - **ST-LINK USB Type-C connector (CN10)** : connecteur USB au centre supérieur.
> - **MIPI20 connector (CN1)**, **5V_PWR LED (LD1)** et **5V power source connector (CN9)** : à gauche.
> - **ST-LINK power status LED (LD4)** : en haut à droite, avec une légende : éteinte = non utilisée ; verte = OK ; orange = court-circuit ; rouge = surintensité ; rouge clignotant = erreur.
> - **ST-LINK COM LED (LD9)** : légende : rouge = initialisation ; verte = initialisation de la communication ; clignotante = communication en cours ; orange = erreur.
> - **Power test connector (CN12)** et **ST-LINK RST (JP3)** : à droite.
> 
> **Éléments au centre :**
> - **BOOT1** et **BOOT0 selection** : cavaliers, avec des indications de tension (3,3 V, 5 V, VIN).
> - Un grand boî


UM3417 - Rev 4

page 10/46

---

UM3417

Hardware layout and configuration

Figure 6. NUCLEO-N657X0-Q board bottom layout


> **[Figure : img-5.jpeg]**
> **Type de figure :** Photo en vue de dessus d'une carte électronique (PCB) de développement, face arrière ou inférieure, sur fond blanc.
> 
> **Description générale :** La carte est rectangulaire, en orientation verticale, avec un fond blanc et des éléments de couleur bleue, grise et argentée. Elle comporte de nombreux composants électroniques : circuits intégrés, condensateurs, résistances, connecteurs et points de soudure.
> 
> **Éléments principaux :**
> - **Bords latéraux (gauche et droite) :** deux rangées verticales de broches ou de connecteurs femelles, alignées sur toute la hauteur. Elles sont marquées de petites étiquettes de sérigraphie (lettres et chiffres, par exemple des identifiants de broches du type « PA », « PB », « PC », « GND »). Le bord droit présente aussi des zones de contacts dorés.
> - **Partie supérieure :** un connecteur métallique gris (type USB), une zone de sérigraphie et un symbole d'avertissement ESD (décharges électrostatiques), un triangle noir et blanc à l'angle supérieur gauche.
> - **Partie centrale :** un grand module ou circuit intégré carré, entouré de composants plus petits. Des trous de fixation circulaires sont visibles, dont certains sont cerclés de métal. Des inscriptions de sérigraphie sont présentes, par exemple « PWR_ON » et d'autres étiquettes techniques illisibles à cette résolution.
> - **Partie inférieure :** un connecteur noir rectangulaire de type USB, à gauche, et un autre connecteur métallique au centre. Un petit composant rouge ou orangé est visible au centre.
> - **Marquages de conformité (haut centre) :** logo **FCC**, logo **UKCA**, logo **CE**. En bas à gauche, le logo **RoHS** (Compliant). En bas au centre, le symbole de poubelle barrée (recyclage DEEE/WEEE). En bas à droite, un cercle bleu contenant le chiffre « 10 ».
> 
> **Couleurs significatives :** blanc (fond du PCB), bleu (sérigraphies, logos et symbole du cercle), gris et argenté (connecteurs et blindages métalliques), noir (connecteurs et composants).
> 
> **Contexte :** l


DT59003V1

UM3417 - Rev 4

page 11/46

---

ST

UM3417

Hardware layout and configuration

## 7.2 Mechanical drawing

Figure 7. Board mechanical drawing (in millimeters)


> **[Figure : img-6.jpeg]**
> **Type de figure :** Photographie en vue de dessus d'une carte électronique de développement, une carte **STM32 Nucleo** de STMicroelectronics, présentée à la verticale sur fond blanc. Deux cotes techniques sont ajoutées en noir.
> 
> **Cotes :** une flèche horizontale en haut indique une largeur de **70,00 mm**. Une flèche verticale à gauche indique une hauteur de **133,35 mm**.
> 
> **Éléments principaux :**
> - **Couleurs :** le circuit imprimé est bleu clair et blanc. Les composants sont noirs, gris et dorés, avec quelques détails bleus.
> - **Microcontrôleur :** un grand boîtier carré noir occupe le centre. Il porte le logo bleu et blanc de **ST**. En haut à gauche, une puce plus petite porte la mention « ARM ».
> - **Connecteurs :** deux rangées de broches noires (en-têtes femelles) longent les bords gauche et droit, avec des connecteurs marqués « CN7 » et « CN10 ». Le bas comporte des rangées de broches dorées.
> - **Connecteurs USB :** deux prises USB Type-C, une en haut à droite et une en bas au centre, marquée « USB ».
> - **Connecteur Ethernet :** un port RJ45 doré et métallique, en bas à droite, étiqueté « ETHERNET ».
> - **Connecteur caméra :** une nappe plate (FFC) en bas à gauche, étiquetée « Camera ».
> - **Boutons :** un bouton bleu « B1 USER » en bas à gauche et un bouton noir « B2 RESET » en bas à droite.
> - **LED et étiquettes :** en haut à droite, une zone « PWR STATUS » avec des LED. Le texte « ST-LINK » apparaît près du haut. Le texte « MB1940C » est imprimé verticalement sur le bord gauche. Des abréviations sérigraphiées (A0 à A5, D0 à D15, GND, VDD) sont visibles sur les broches.
> - **Autres :** nombreux petits composants CMS (résistances, condensateurs, circuits intégrés) répartis sur toute la carte.
> 
> **Informations contextuelles :** l'image sert de document de référence mécanique. Elle indique l'encombrement de la carte et l'emplacement de ses principaux connecteurs et contrôles.


D759588V1

UM3417 - Rev 4

page 12/46

---

ST

UM3417

Hardware layout and configuration

### 7.3 Embedded STLINK-V3EC

STLINK-V3EC is the embedded version of the STLINK-V3 included in the design of the STM32N6 Nucleo-144 board. It allows access to the programming, debugging; and monitoring functions of the STM32 through the USB STLK connector (CN10).

The STLINK-V3EC facility for debugging and programming is integrated into the STM32N6 Nucleo-144. The embedded STLINK-V3EC supports SWD and VCP/JTAG for STM32 devices.

Features supported in STLINK-V3EC

- 5V power supplied by the USB Type-C® connector (CN10)
- USB 2.0 high-speed-compatible interface
- JTAG and SWD protocols compatible with 1.7 to 3.6 V application voltage and 5 V tolerant input I/Os
- MIPI20 compatible connector (CN1)
- COM status LED (LD9) which blinks during communication with the PC
- Power status LED (LD4) power which identifies the status of current output to the board

### 7.3.1 Drivers

Before connecting the STM32N6 Nucleo-144 board to a Windows® PC via USB, the user must install a driver for STLINK-V3EC (not required for Windows® 10). It is available on the www.st.com website.

In case the STM32N6 Nucleo-144 board is connected to the PC before the driver is installed, some board interfaces might be declared as Unknown in the PC device manager. In this case, the user must install the dedicated driver files, and update the driver of the connected device from the device manager as shown in Figure 8.

Note: It is preferable to use the USB Composite Device to handle a full recovery.

Figure 8. USB Composite Device


> **[Figure : img-7.jpeg]**
> Il s'agit de deux captures d'écran Windows (style Windows 7) placées côte à côte, en niveaux de gris ou presque, qui illustrent le diagnostic d'un périphérique USB.
> 
> **À gauche : fenêtre « USB Composite Device Properties »**
> - Onglets en haut : General, Driver, Details (Details est actif).
> - Une petite icône de périphérique USB (connecteur) et le nom « USB Composite Device ».
> - Liste déroulante « Property » réglée sur « Hardware Ids ».
> - Zone « Value » listant deux identifiants matériels, sélectionné sur le premier :
>   - `USB\VID_0483&PID_3748&REV_0100`
>   - `USB\VID_0483&PID_374B`
>   
>   (VID 0483 correspond à STMicroelectronics.)
> 
> **À droite : fenêtre « Device Manager » (Gestionnaire de périphériques)**
> - Barre de menus et barre d'outils à icônes.
> - Arborescence développée sous « Universal Serial Bus controllers » :
>   - Generic USB Hub (deux entrées)
>   - Intel(R) 7 Series/C216 Chipset Family USB Enhanced Host Controller (deux entrées, tronquées)
>   - Intel(R) USB 3.0 eXtensible Host Controller
>   - Intel(R) USB 3.0 Root Hub
>   - USB Composite Device (élément sélectionné, en surbrillance)
>   - USB Mass Storage Device (tronqué)
> - Un menu contextuel s'affiche sous l'élément sélectionné, avec les options « Update Driver Software... » (survolée), « Disable » et « Uninstall ».
> - Dans la barre d'état en bas : « Launches the Update Driver Software wizard... ».
> 
> **Interprétation :** la figure montre comment identifier l'ID matériel (VID/PID) d'un périphérique USB non reconnu ou mal pilote, dans le Gestionnaire de périphériques, puis comment lancer la mise à jour de son pilote. Aucune couleur significative n'est présente, hormis la surbrillance bleue de la sélection.


Note: 37xx

- 374E for STLINK-V3EC without bridge functions
- 374F for STLINK-V3EC with bridge functions.

### 7.3.2 Firmware upgrade

STLINK-V3EC embeds a firmware upgrade (stsw-link007) mechanism for in-place upgrades through the USB port. The firmware might evolve during the lifetime of the STLINK-V3EC product (for example new functionalities, bug fixes, support for new microcontroller families). It is recommended to visit the www.st.com website before using the STM32N6 Nucleo-144 board and periodically, to stay up to date with the latest firmware version.

UM3417 - Rev 4

page 13/46

---

[LOGO]

UM3417

Hardware layout and configuration

# 7.3.3

# Using an external debug tool to program and debug the on-board STM32

The STM32N6 Nucleo-144 board supports an external debug tool through the CN1 connector for SWD/JTAG and trace debugging. Keep the embedded STLINK-V3EC running. Power on the STLINK-V3EC at first until the COM LED turns red. Then connect the external debug tool through the MIPI20 debug connector (CN1).

Table 5 describes the MIPI20 connector (CN1) pinout.

Table 5. MIPI20 debug connector (CN1) pinout

|  MIPI20 pin number | Signal name | STM32 pin | Function  |
| --- | --- | --- | --- |
|  1 | VDD | - | Target VDD  |
|  2 | MCU.SWDIO | PA13 | Target SWDIO using SWD protocol or target JTMS (T_JTMS) using JTAG protocol  |
|  4 | MCU.SWCLK | PA14 | Target SWCLK using SWD protocol or target JTCK (T_JTCK) using JTAG protocol  |
|  6 | MCU.SWO | PB5 | Target SWO using SWD protocol or target JTDO (T_JTDO) using JTAG protocol  |
|  7 | KEY | - | NC  |
|  8 | MCU.JTDI | PA15 | Not used by SWD protocol, target JTDI (T_JTDI) using JTAG protocol (SB22 ON)  |
|  10 | NRST | NRST | Target NRST  |
|  12 | TRACE_CLK | PB3 | Trace clock signal  |
|  14 | TRACE_D0 | PE3 | Trace data0 signal  |
|  16 | TRACE_D1 | PB0 | Trace data1 signal  |
|  18 | TRACE_D2 | PB6 | Trace data2 signal  |
|  20 | TRACE_D3 | PB7 | Trace data3 signal  |
|  11 and 13 | - | - | Through SB35 to GND. By default, SB35 is OFF.  |
|  3, 5, 9, 15, 17, and 19 | GND | - | Ground  |

UM3417 - Rev 4

page 14/46

---

ST

UM3417

Hardware layout and configuration

### 7.4 Power supply

Figure 9 describes the power architecture and the maximum voltage and current limits, under which functions can be safely used on the NUCLEO-N657X0-Q product. In any case, ensure the total power budget of the application always conforms to the selected 5 V power source mode, if not malfunction can occur. For detailed configuration, refer to the relevant function description and technical application notes.

Figure 9. Power supply architecture


> **[Figure : img-8.jpeg]**
> **Type de figure :** schéma-bloc de distribution d'alimentation (diagramme électrique), sur fond blanc.
> 
> **Style :** les liaisons électriques sont tracées en magenta/rose avec des flèches indiquant le sens du courant. Les blocs sont des rectangles blancs à contour noir, et les textes sont en noir.
> 
> **Disposition générale (de gauche à droite) :**
> 
> 1. **Sources d'entrée (colonne de gauche) :**
>    - **ST-LINK USB** : entrée reliée à un **eFuse** (protection), puis « 5 V / up to 3 A ».
>    - **ARDUINO®** : passe par un **LDO**, puis « 5 V / up to 0.8 A ».
>    - **USB Type-C®** : connecté par une flèche double à un bloc **USB-C® protection for DRP**, qui fournit « 5 V / 1.5 A ».
> 
> 2. **Bloc central « 5V SEL »** : grand rectangle gris clair, contenant un connecteur de sélection (jumper) à 8 broches disposées en 4 rangées de 2. La broche supérieure gauche est entourée d'un cadre épais, ce qui indique la position sélectionnée. Ce bloc reçoit les trois entrées de 5 V et renvoie un rail « 5V » vers les sorties. Une flèche « 5 V / up to 1.5 A » retourne vers le b



> **[Figure : img-9.jpeg]**
> **Type de figure :** schéma de brochage et d'alimentation (diagramme de blocs électrique) d'un microcontrôleur.
> 
> **Composant représenté :** le bloc gris clair, à droite, intitulé **« STM32N657X0H3Q MCU »** (écrit en haut à droite, en majuscules).
> 
> **Contenu :**
> - Le bloc principal contient les noms des broches d'alimentation, alignés sur le bord droit du bloc : **VDD**, **VBAT**, **VDDSMPS** et **VDDCORE**.
> - Un sous-bloc rectangulaire blanc, intitulé **« INTERNAL SMPS »** (alimentation à découpage interne), est situé au centre du bloc principal. Il est relié à VDDSMPS et à VDDCORE par des flèches roses/magenta à double sens.
> - Sur le côté gauche, des étiquettes sont reliées au bloc par des lignes horizontales qui se terminent par des points ronds, certains roses et d'autres noirs. Elles indiquent les tensions ou domaines d'alimentation externes : **VDDIO**, **VDD33USB**, **VDDA1V8PMU**, **VDD1V8**, **VDDCORE**, **VDDIO2**, **VDDIO3**, **VDDIO4**, **VDDIO5**, **VDDA1V8**, **VDDA18CSI**, **VDDA18USB**, **VDDA18ADC**, **VDDA18PLL**, **VREF+**, **VDDA1V8_AON**.
> - Les étiquettes sont en police grise et les noms de broches en noir. Certaines broches portent un préfixe de tension, comme « VDDIO » ou « VDD1V8 ».
> 
> **Couleurs significatives :** les connexions et points de broche sont en rose/magenta, ce qui met en évidence le réseau d'alimentation interne (SMPS et cœur). Le corps du bloc est gris clair, et le texte est noir ou gris.
> 
> **Informations contextuelles :** le schéma illustre la topologie d'alimentation du STM32N657, avec son régulateur à découpage interne qui alimente le cœur, et la répartition des tensions entre les entrées/sorties (E/S), l'USB, l'analogique (ADC, PLL, CSI) et la référence de tension VREF+.



> **[Figure : img-10.jpeg]**
> **Type de figure :** schéma électrique ou de blocs d'alimentation, très simplifié, probablement extrait d'une documentation de carte électronique ou de microcontrôleur.
> 
> **Disposition :** quatre blocs rectangulaires empilés verticalement sur la gauche de l'image, à fond blanc ou gris très clair, avec un contour gris foncé et une légère ombre portée. Chaque bloc contient un libellé en texte noir, centré.
> 
> **Contenu des blocs (de haut en bas) :**
> 1. **« Hexa-SPI PSRAM »** (sur deux lignes), alimenté par un fil rose étiqueté **« VDDA1V8 »**.
> 2. **« Octo-SPI flash »**, alimenté par un fil rose étiqueté **« VDDA1V8 »**.
> 3. **« Ethernet »**, alimenté par un fil rose étiqueté **« VDD3V3 »**.
> 4. **« others »** (autres composants), alimenté par deux fils roses étiquetés **« 5V »** (en haut) et **« VDD3V3 »** (en bas).
> 
> **Connexions :** chaque alimentation arrive depuis la gauche sous forme d'une ligne rose (magenta) terminée par une petite flèche ou un crochet pointant vers le bloc. Les libellés des tensions sont écrits en rose, au-dessus ou à côté des lignes.
> 
> **Couleurs significatives :** le rose/magenta est utilisé uniquement pour les lignes d'alimentation et leurs étiquettes, ce qui les distingue des blocs, qui sont en gris et noir.
> 
> **Informations contextuelles :** aucun titre, légende, numéro de référence ni échelle n'est visible. La résolution est faible, donc les détails fins restent approximatifs. Le schéma montre que plusieurs périphériques fonctionnent en 1,8 V (PSRAM et Flash Octo-SPI), que l'Ethernet et d'autres composants fonctionnent en 3,3 V, et qu'un rail 5 V alimente la catégorie « others ».


DT59589V1

UM3417 - Rev 4

page 15/46

---

ST

UM3417

Hardware layout and configuration

# 7.4.1

# External power supply input

The Nucleo board is designed to be powered by several DC power supplies. It is possible to configure the Nucleo board to use any of the following sources for the power supply:

- 5V_STLK from STLINK-V3EC USB Type-C® connector (CN10)
- VIN (7 to 12 V) from the ARDUINO® connector (CN5) or ST morpho connector (CN3)
- 5V_UCPD from the USB Type-C® connector (CN8)

The power supply capabilities are summarized in Table 6.

Table 6. Power source capability

|  Input power name | Connector pins | Voltage range | Max. current | Limitation  |
| --- | --- | --- | --- | --- |
|  5V_STLK | CN9 [1-2] | 4.75 to 5.25 V | 500mA/1.5A/3A | ST-LINK manages the maximum current.  |
|  VIN (5V_VIN) | CN5 pin 8 CN3 pin 24 CN9 [5-6] | 7 to 12 V | 800 mA | From 7 to 12 V only and input current capability is linked to input voltage: • 800 mA input current when VIN = 7 V • 450 mA input current when 7 V < VIN < 9 V • 250 mA input current when 9 V < VIN < 12 V  |
|  5V_UCPD | CN9 [3-4] | 4.75 to 5.25 V | Up to 1.5 A | The maximum current depends on the USB Host used to power the Nucleo board when the user USB connector CN8 is used as a sink port  |

5V_STLK is a DC power with the limitation of the STLINK-V3EC USB Type-C® connector (CN10). In this case, the CN9 jumper must be on pin [1-2] to select the 5V_STLK power source.

This is the default setting. If the USB enumeration succeeds, the 5V_STLK power is enabled, by asserting the T_PWR_EN signal from the STLINK-V3EC MCU (U18). This pin is connected to the power eFuse (U6), which powers the board. This power eFuse also features a fast overvoltage current limitation, to protect the PC in case of an onboard short-circuit. The STLINK-V3EC MCU (U18) determines the maximum current.

The NUCLEO-N657X0-Q Nucleo board with its shield can be powered from the STLINK-V3EC USB connector (CN10), but only the STLINK-V3EC circuit has the power before USB enumeration because the host PC only provides 100 mA to the board. During the USB enumeration, the Nucleo board requires a 500 mA or more current to the USB Host.

If the host can provide the required power, the enumeration finishes with a SetConfiguration command. Then, the power eFuse (U6) is switched ON and the green LED (LD1) is turned ON, thus the Nucleo board with its shield can consume 500 mA or more current determined by ST-LINK.

UM3417 - Rev 4

page 16/46

---

ST

UM3417

Hardware layout and configuration

5V_STLK configuration: The CN9 jumper is set on [1-2] as shown in Figure 10.

Figure 10. CN9 [1-2]: 5V_STLK power source


> **[Figure : img-11.jpeg]**
> **Type de figure :** Photographie en vue de dessus d'une carte électronique de développement (kit de prototypage) de STMicroelectronics, avec des annotations (légendes et flèches roses) ajoutées pour identifier certains composants. Le texte vertical « DT59690V1 » en bordure droite est une référence de document.
> 
> **Carte :** Circuit imprimé blanc et bleu, de forme allongée, orientée verticalement. Le nom « MB1940C » est imprimé sur le côté gauche, près du connecteur supérieur.
> 
> **Éléments annotés :**
> - **En haut à droite :** « ST-LINK USB Type-C® (CN10) », une flèche rose pointe vers le connecteur USB Type-C argenté en haut de la carte.
> - **À gauche, au milieu :** « 5V_PWR LED (LD1) », une flèche rose pointe vers une petite LED de signalisation d'alimentation 5 V.
> - **À droite, au centre-haut :** « CN9 [1-2] », une flèche rose pointe vers deux cavaliers (jumpers) jaunes placés côte à côte, près d'un petit bloc de broches. Une étiquette indique des options de sélection d'alimentation (par exemple « VIN » et « ST-LINK »).
> 
> **Autres éléments visibles :**
> - **Centre :** un grand boîtier carré noir équipé du logo ST (bleu et blanc), qui correspond au microcontrôleur principal.
> - **Bordures gauche et droite :** deux rangées longues de connecteurs femelles noirs (headers), avec des broches dorées alignées le long des bords inférieurs.
> - **Bas :** un connecteur Ethernet RJ45 métallique (étiqueté « ETHERNET »), un connecteur USB de type A, un connecteur à nappe plat (FFC) et un bouton-poussoir noir étiqueté « RESET » à droite ainsi qu'un bouton bleu étiqueté « USER » à gauche.
> - **Zones secondaires :** divers circuits intégrés, condensateurs, résistances et petits composants de couleur sombre, ainsi qu'un logo bleu d'un autre fabricant près du centre inférieur.
> 
> **Couleurs significatives :** blanc et bleu pour le circuit imprimé, noir pour les connecteurs et les composants, jaune pour les cavaliers, rose pour les annotations.


DT59590V1

UM3417 - Rev 4

page 17/46

---

ST

UM3417

Hardware layout and configuration

VIN (5V_VIN) is the 7 to 12 V DC power from the ARDUINO® connector CN5 pin 8 named VIN on the connector silkscreen or from the ST morpho connector CN3 pin 24. In this case, the CN9 jumper must be on pin [5-6] to select the 5V_VIN power source. In that case, the DC power comes from the power supply through the ARDUINO® Uno V3 battery shield (compatible with Adafruit® PowerBoost 500 shield).

5V_VIN configuration: The CN9 jumper must be set on [5-6] as shown in Figure 11.

Figure 11. CN9 [5-6]: 5V_VIN power source


> **[Figure : img-12.jpeg]**
> **Type de figure :** Photographie en vue de dessus d'une carte de développement électronique, une carte **STM32 Nucleo** (format Nucleo-144) de STMicroelectronics, avec des annotations en noir ajoutées sur les côtés.
> 
> **Forme et couleurs :** La carte est allongée, verticale, avec un circuit imprimé blanc et des zones bleues. Les connecteurs femelles et les en-têtes de broches sont noirs, disposés en longues rangées de chaque côté. Quelques composants jaunes (condensateurs ou cavaliers) sont visibles en haut.
> 
> **Éléments principaux :**
> - **Haut :** un connecteur USB Type-C, et une zone avec les en-têtes CN9 et CN4 (rangées de broches). Une petite étiquette « MB1940C » (numéro de référence de la carte) figure sur le bord gauche.
> - **Centre :** un grand circuit intégré carré noir, le microcontrôleur STM32, marqué du logo ST (losange bleu et blanc). Sous ce circuit se trouvent plusieurs petits composants et des connecteurs.
> - **Bas :** un connecteur USB Type-C (ST-LINK), un connecteur RJ45 métallique (Ethernet) et un connecteur FFC à languette (interface caméra). Deux boutons-poussoirs bleus sont placés dans les coins inférieurs.
> - **Côtés :** de longues rangées de broches dorées, typiques des cartes Arduino et ST morpho.
> 
> **Annotations (lignes noires vers la carte) :**
> - « **Green LED (LD3)** » pointe vers une petite zone du bord gauche, près du haut : LED verte utilisateur.
> - « **ST morpho (CN3 pin 24)** » pointe vers le connecteur gauche, à la broche 24 du connecteur CN3.
> - « **ARDUINO® (CN5 pin 8)** » pointe vers le connecteur gauche, à la broche 8 du connecteur CN5.
> - « **CN9 [5-6]** » pointe vers le haut à droite : broches 5 et 6 du connecteur CN9.
> 
> **Informations contextuelles :** Le logo ST et les mentions Arduino indiquent une carte compatible avec les écosystèmes STM32 et Arduino. Ces annotations servent à repérer les broches et les composants utiles au développement.


DT59591V1

UM3417 - Rev 4

page 18/46

---

ST

UM3417

Hardware layout and configuration

5V_USB_SNK is the DC power supply connected to the USB Type-C® user connector (CN8) when it is used as sink port. In this case, the CN9 jumper must be [3-4] to select the USB PD power source. The green LED (LD2) is turned ON. The power to the Nucleo board can be from CN8.

5V_USB_SNK configuration: The CN9 jumper must be on [3-4] as shown in Figure 12.

Figure 12. CN9 [3-4]: 5V_USB_SNK power source


> **[Figure : img-13.jpeg]**
> # Description de la figure
> 
> **Type de figure :** Photographie en vue de dessus d'une carte de développement électronique, avec des annotations (légendes et flèches) ajoutées en rose/magenta.
> 
> **Objet représenté :** Une carte de développement **STMicroelectronics de type Nucleo** (la référence de la carte, **MB1940C**, est imprimée sur le circuit). La carte est verticale, avec un circuit imprimé blanc et bleu clair.
> 
> **Éléments principaux :**
> - **Au centre :** un grand circuit intégré carré noir, marqué du logo ST (bleu et blanc), qui est le microcontrôleur.
> - **En haut :** un connecteur **USB Type-C** et plusieurs petits composants (cavaliers ou jumpers) de couleur noire et jaune.
> - **En bas à droite :** un connecteur **RJ45 Ethernet** (prise métallique grise avec deux LED), marqué « Ethernet ».
> - **En bas à gauche :** un connecteur **USB Type-C** (la prise utilisateur) et un bouton-poussoir bleu.
> - **En bas à droite :** un bouton-poussoir noir (reset).
> - **Sur les bords gauche et droit :** deux rangées de connecteurs femelles noirs (broches de type Arduino et morpho), avec des fiches dorées.
> - **Une LED 5V** est visible en bas à gauche, près du connecteur d'écran.
> 
> **Annotations (en rose, avec flèches vers les éléments) :**
> - « **ST morpho (CN3 pin 24)** » : flèche pointant vers la rangée de connecteurs gauche.
> - « **ARDUINO® (CN5 pin 8)** » : flèche pointant vers la rangée de connecteurs gauche, sous l'annotation morpho.
> - « **CN9 [3-4]** » : flèche pointant vers le cavalier situé en haut à droite du circuit.
> - « **5V LED (LD2)** » : flèche pointant vers la LED de puissance 5V en bas à gauche.
> - « **User USB Type-C® (CN8)** » : flèche pointant vers le connecteur USB en bas.
> 
> **Informations contextuelles :** Il s'agit d'un document de présentation ou de documentation technique, typique des cartes Nucleo, destiné à identifier les connecteurs et les composants de la carte.


DT59592V1

UM3417 - Rev 4

page 19/46

---

ST

UM3417

Hardware layout and configuration

# 7.4.2

# Programing/debugging when the power supply is not from STLINK-V3EC (5V_STLK)

VIN or 5V_UCPD can be used as an external power supply in case the current consumption of the Nucleo with expansion boards exceeds the allowed current on USB. In such a condition, it is still possible to use USB for communication, programming, or debugging only.

In this case, it is mandatory to power the board using VIN, 5V_EXT, or 5V_UCPD then connect the USB cable to the PC. Proceeding this way the enumeration succeeds, thanks to the external power source.

The following power sequence procedure must be respected:

- Connect the CN9 jumper according to the 5V selected external power source.
- Connect the external power source according to CN9.
- Power on the external power supply.
- Check that the 5V_PWR LED (LD1) or 5V LED (LD2) is turned ON.
- Connect the PC to the USB connector (CN8).

If this sequence is not respected, VBUS from STLINK-V3EC might power the board, and the following risks might be encountered:

- If the board needs more than 500 mA current, the PC might be damaged or limit the current. Therefore, the board is not powered correctly.
- Enumeration requires 500 mA. Thus, there is a risk that the request is rejected if the PC does not provide such a current. Consequently, the board is not powered and the LD1 LED remains OFF.

# 7.4.3

# MCU power supply: internal or external SMPS

The board supports two SMPS power supply configurations:

- Internal SMPS configuration: the board uses the internal SMPS.
- External SMPS default configuration: an external SMPS is used. In this configuration, the output power can be set to:
  - Nominal mode: PWR_LP(PB12) = 0, VDDCORE = 0.81 V
  - Overdrive mode: PWR_LP(PB12) = 1, VDDCORE = 0.89 V

Warning:

When using the external SMPS configuration, VDDSMPS and VDDA1V8PMU must be shorted to VSS. Otherwise, an inrush current may be generated, which may irreparably damage the board. The board schematics do not implement this shorting recommendation. For further information on the external SMPS power supply configuration, refer to the application note "Getting started with hardware development for STM32N6 MCUs" (AN5967).

Table 7 shows the solder bridge configuration for the internal and external SMPS power supply configurations.

Table 7. Solder bridge configuration for SMPS power supply

|  Solder bridges | Internal SMPS | External SMPS (default configuration)  |
| --- | --- | --- |
|  R22 | ON | OFF  |
|  R20 | ON | OFF  |
|  R11 | ON | OFF  |
|  R10 | ON | OFF  |
|  R103 | OFF | ON  |
|  R35 | OFF | ON  |

UM3417 - Rev 4

page 20/46

---

ST

UM3417

Hardware layout and configuration

### 7.4.4 Consumption measurement

Use CN12 to measure the current of the MCU powers:

- Pin pair 1/2 can measure the input current for external SMPS(R28 OFF).
- Pin pair 3/4 can measure the current of VDDCORE when in external SMPS mode (R40 OFF).
- Pin pair 5/6 can measure the input current for the internal SMPS (R32 OFF).
- Pin pair 9/10 can measure the current of VDDCORE when in internal SMPS mode (R13 OFF).
- Pin pair 11/12 can measure the current of VDDIO (R112 OFF).
- Pin pair 13/14 can measure the current of VDDA1V8 (R104 OFF).

The power consumption currents can be measured by removing the 0R resistors connected to the pin pairs of CN12. A voltmeter can then be placed between each pair of signals and the measured voltage must be divided by the serial precision shunt value shown in Table 8.

Table 8. CN12 pin pairs and serial shunt values

|  Pin pair | Conditions | Serial shunt value  |
| --- | --- | --- |
|  1/2 | R28 OFF | 330 mR  |
|  3/4 | R40 OFF | 50 mR  |
|  5/6 | R32 OFF | 330 mR  |
|  9/10 | R13 OFF | 50 mR  |
|  11/12 | R112 OFF | 750 mR  |
|  13/14 | R104 OFF | 330 mR  |

The user can measure the current of VDD33USB through R149 and that of VDDA18AON through R53.

### 7.5 Clock sources

Three clock sources are described below:

- LSE is the 32.768 kHz crystal for the STM32 embedded RTC.
- MCO is the 8 MHz clock from STLINK-V3EC for the STM32 microcontroller.
- HSE is the 48 MHz oscillator for the STM32 microcontroller.

### 7.5.1 LSE clock supply

There are three ways to configure the pins corresponding to the low-speed clock (LSE):

LSE on-board oscillator X1 crystal (default configuration)

Refer to the application note Oscillator design guide for STM8AF/AL/S, STM32 MCUs and MPUs (AN2867), with the following characteristics: 32.768 kHz, 6 pF, and 20 ppm. The following configuration is needed:

- R37 and R38 ON
- R36 and R39 OFF

External oscillator on PC14

The input clock comes from an external oscillator via the PC14 signal on the ST morpho connector (CN3 pin 29). The following configuration is needed:

- R37 and R38 OFF
- R36 ON

LSE not used

PC14 and PC15 are used as GPIOs instead of low-speed clocks. The following configuration is needed:

- R37 and R38 OFF
- R36 and R39 ON

UM3417 - Rev 4

page 21/46

---

ST

UM3417

Hardware layout and configuration

### 7.5.2 HSE clock supply

There are four ways to configure the pins corresponding to the external high-speed clock (HSE):

# **HSE on-board oscillator X3 crystal (default configuration)**

For typical frequencies, capacitors, and resistors, refer to the STM32 microcontroller datasheet. Refer to the application note Oscillator design guide for STM8AF/AL/S, STM32 MCUs and MPUs (AN2867). The X3 crystal has the following characteristics: 48 MHz, 7 pF, and 20 ppm. The following configuration applies:

- R72 and R67 ON are connected to external HSE.
- SB37 (MCO) OFF, MCO is not connected to PH0.
- R83 and R62 OFF. ST morpho headers are disconnected

# **MCO from STLINK-V3EC**

The MCO output of the STLINK-V3EC MCU is used as an input clock. This frequency cannot be changed. It is fixed at 8 MHz, and connected to the PH0 OSC_IN pin of the STM32 microcontroller. The following configuration is needed:

- SB37 ON. MCO is connected to PH0 and R45 on the STLINK-V3EC side must be connected to provide the MCO to STLINK-V3EC output.
- R72 and R67 OFF. The external crystal is not connected to HSE.
- R83 and R62 OFF. ST morpho headers are disconnected.

# **External oscillator**

The input clock comes from an external oscillator through PH0, CN3 pin 9. The following configuration is needed:

- R83 ON. The ST morpho connector is connected to PH0.
- SB37 OFF. MCO is not connected to PH0.
- R72 and R67 OFF. The external crystal is not connected to HSE.

# **HSE not used**

PH0 and PH1 are used as GPIOs instead of clocks. The following configuration is needed:

- SB37 OFF. MCO is not connected to PH0.
- R72 and R67 OFF. The external crystal is not connected to HSE.
- R83 and R62 ON. ST morpho headers are connected as GPIOs.

### 7.6 Boot modes

The BOOT0 and BOOT1 pins determine the boot mode as shown in Table 9. For more details, refer to the reference manual STM32N647/657xx Arm®-based 32-bit MCUs (RM0486).

Table 9. Boot modes

|  BOOT0 | BOOT1 | Boot source  |
| --- | --- | --- |
|  - | 1 | Development boot  |
|  0 | 0 | Flash boot  |
|  1 | 0 | Serial boot  |

On the board, BOOT0 and BOOT1 might be configured manually by pushing the mechanical parts: JP1 (BOOT0) and JP2 (BOOT1).

UM3417 - Rev 4

page 22/46

---

UM3417

Hardware layout and configuration

### 7.7 Reset sources

The reset signal of the Nucleo board is active LOW and the reset sources include:

- Reset button (B2)
- Embedded STLINK-V3EC (CN10)
- ARDUINO® connector (CN5 pin 3)
- ST morpho connector (CN3 pin 14)

### 7.8 LEDs

#### 5V_PWR LED (LD1)

The green LED (LD1) indicates that the STM32 part is powered by a 5V source. It also shows the power source of the user USB CN2 when it is used as a source port.

#### USB Type-C® 5V LED (LD2)

The green LED (LD2) shows the presence of VBUS on CN8. Refer to Section 7.10: USB Type-C® (HS, DRP) for more details.

#### User green LED (LD3)

The user green LED (LD3) is connected to PB15 (ARDUINO® D13).

#### PWR status tricolor LED (LD4)

The tricolor (green, orange, and red) LED (LD4) provides information about STLINK-V3EC target power status:

- LED OFF: The target is not powered by STLINK-V3EC.
- Green LED ON: The Nucleo board power request is less or equal to the USB port power capability.
- Orange LED ON: The Nucleo board power request is higher than the USB port power capability. It is recommended to connect to another USB port for full functionality of the board.
- Red LED ON: The Nucleo board power has been automatically switched off after detection of an overcurrent. Switch to a more powerful USB port, and if the issue persists, investigate what might cause an overconsumption of the board.
- Slow blinking red: Internal error due to wrong hardware environment. STLINK-V3EC is not functional.

The three following user LEDs (LD5, LD6, and LD7) are OFF when the I/O is in the HIGH state, and are ON when the I/O is in the LOW state.

#### User red LED (LD5)

The user red LED (LD5) is connected to PG10.

#### User green LED (LD6)

The user green LED (LD6) is connected to PG0.

#### User blue LED (LD7)

The user blue LED (LD7) is connected to PG8.

#### USB OCP red LED (LD8)

The red LED (LD8) indicates that an overcurrent is detected on the user USB.

UM3417 - Rev 4

page 23/46

---

ST

UM3417

Hardware layout and configuration

# COM tricolor LED (LD9)

The tricolor (green, orange, and red) LED (LD9) provides information about the STLINK-V3EC communication status. The LD9 default color is red. LD9 turns green to indicate that the communication is in progress between the PC and STLINK-V3EC, with the following setup:

- Red LED ON: When the initialization between the PC and STLINK-V3EC is complete
- Green LED ON: After a successful target communication initialization
- Blinking red/green: During communication with the target
- Orange ON: Communication failure

# 7.9 Push-buttons

Two buttons are available on the Nucleo board.

# Reset button (B2)

The black button connected to NRST is used to reset the STM32 microcontroller. When the button is pressed the logic state is LOW, otherwise, the logic state is HIGH.

# User button (B1)

The blue button for user and wake-up functions is connected to PC13 to support the default tamper and wake-up functions of the STM32 microcontroller. When the button is pressed the logic state is HIGH, otherwise, the logic state is LOW.

# 7.10 USB Type-C® (HS, DRP)

The STM32N6 Nucleo-144 board supports a USB HS 2.0 interface on the USB Type-C® receptacle connector (CN8). It offers compatibility with USB Type-C® revision 1.3, USB PD 3.0, PPS, and USB BC 1.2 on the USB Type-C® receptacle connector (CN8).

CN8 can be used as a DRP (dual-role port). Its VBUS can be managed for supplying other platforms as a Provider or being supplied as a Consumer. The USB-C® PD protection device is used to manage DRP functions. It is compatible with VBUS current up to 1.5 A and VBUS 5 V only.

The red LED (LD8) indicates the USB OCP status.

By default, the USB-C® PD protection device manages the dead battery (DB) feature of this USB connector.

The green LED (LD2) lights on when one of the following events occurs:

- Source path is open and NUCLEO-N657X0-Q provides up to 1.5 A/5 V power to CN8.
- VBUS is powered by another USB Host when the NUCLEO-N657X0-Q works as a sink device.

Table 10 describes the pinout of the USB function.

Table 10. USB pinout

|  STM32 pin | Signal name | USB connector (CN8) pin | Remark  |
| --- | --- | --- | --- |
|  OTG1_HSDM | USB_HS_N | A7/B7 | -  |
|  OTG1_HSDP | USB_HS_P | A6/B6 | -  |
|  UCPD1_CC1 | CC1 | A5 | -  |
|  UCPD1_CC2 | CC2 | B5 | -  |
|  PD2 | INT | - | Interrupt pin, open drain  |
|  PA7 | PWR_EN | - | PD chip enable pin  |
|  PA5 | ISENSE | - | -  |
|  PA11 | VSENSE | - | -  |
|  PB11 | I2C2_SDA | - | -  |
|  PB10 | I2C2_SCL | - | -  |

UM3417 - Rev 4

page 24/46

---

UM3417

Hardware layout and configuration

### 7.11 Ethernet

The STM32N6 Nucleo-144 board supports 10/100-Mbit Ethernet communication with a PHY and integrates an RJ45 connector (CN11). The Ethernet PHY is connected to the STM32N657X0H3Q microcontroller via an RMII interface.

Table 11 describes the pinout of the Ethernet function.

Table 11. Ethernet pinout

|  STM32 pin | Signal name  |
| --- | --- |
|  PF7 | RMII reference clock  |
|  PF4 | RMII MDIO  |
|  PG11 | RMII MDC  |
|  PF10 | RMII Rx data valid  |
|  PF14 | RMII RXD0  |
|  PF15 | RMII RXD1  |
|  PF11 | RMII Tx enable  |
|  PF12 | RXII TXD0  |
|  PF13 | RMII TXD1  |

### 7.12 Octo-SPI flash memory

The Octo-SPI flash memory has the following characteristics: 512 Mbits, 1.8 V, 200 MHz, DTR, read while writing. It is connected to the Octo-SPI interface of the STM32N657X0H3Q microcontroller. The embedded footprint is also compatible with many other references in the BGA24 package. Check the compatibility of the memory datasheet versus MB1940 schematics.

Note: Since the NRST (system reset) is at 3.3 V level, while the reset of the Octo-SPI flash memory is 1.8 V in this design, a diode(D4) is used to adapt the reset signals.

### 7.13 Virtual COM port (VCP)

The serial interface USART1 (PE5/PE6) is directly available as a Virtual COM port of the PC connected to the STLINK-V3EC USB connector (CN10). The VCP configuration is the following:

- 115200 bit/s
- 8-bit data
- No parity
- One-stop bit
- No flow control

UM3417 - Rev 4

page 25/46

---

ST

UM3417

Board connectors

# 8 Board connectors

Several connectors are implemented on the STM32N6 Nucleo-144 board:

- STLINK-V3EC USB Type-C® connector (CN10)
- User USB Type-C® connector (CN8)
- Camera module connector (CN6)
- Ethernet RJ45 connector (CN11)
- ARDUINO® Uno V3 connectors (CN4, CN5, CN13, and CN14)
- ST morpho connectors (CN2, CN3, CN15, and CN16)

## 8.1 STLINK-V3EC USB Type-C® connector (CN10)

The USB Type-C® connector (CN10) is used to connect the embedded STLINK-V3EC to the PC for programming and debugging purposes.

Figure 13. USB Type-C® connector (CN10) front view


> **[Figure : img-14.jpeg]**
> **Type de figure :** photographie d'un composant électronique (connecteur) sur fond blanc, en vue en perspective légèrement surélevée.
> 
> **Description :**
> - **Objet principal :** un connecteur de type USB Type-C ou similaire, de montage à angle droit (*right-angle*) pour circuit imprimé.
> - **Partie supérieure :** une coque métallique argentée, brillante, avec une ouverture rectangulaire centrale. L'intérieur de cette ouverture est sombre, presque noir.
> - **Petites marques :** on distingue de fines lignes ou inscriptions gravées ou imprimées sur la coque métallique, ainsi que de petits repères, probablement des éléments de marquage ou de détrompage. Leur lecture est impossible à cause de la faible résolution.
> - **Partie inférieure :** un corps en plastique noir, plus massif, d'où sortent plusieurs broches métalliques dorées ou argentées, disposées en deux rangées parallèles. Ces broches sont pliées à angle droit pour être soudées sur une carte.
> - **Pattes de fixation :** de petites pattes ou languettes métalliques latérales servent à fixer mécaniquement le connecteur au circuit.
> 
> **Couleurs dominantes :** argent/gris métallique (coque et broches), noir (intérieur de l'ouverture et corps plastique), fond blanc neutre.
> 
> **Informations contextuelles :** aucune légende, échelle, texte lisible ni référence de fabricant n'est visible. L'image est de petite taille et peu détaillée, ce qui limite l'identification précise du modèle.


The related pinout for the USB STLINK-V3EC connector is listed in Table 12.

Table 12. STLINK-V3EC USB Type-C® connector (CN10) pinout

|  Connector | Pin number | Pin name | Signal name | STM32 pin | Function  |
| --- | --- | --- | --- | --- | --- |
|  CN10 | A1 | GND | GND | - | Ground  |
|   |  A4 | VBUS | VBUS_STLK | - | Power  |
|   |  A5 | CC1 | STLK_UCPD_CC1_C | PC3 | USB PD controller side for the CC1 pin  |
|   |  A6 | D+ | STLK_USB_P | PB15 | USB differential pair P  |
|   |  A7 | D- | STLK_USB_N | PB14 | USB differential pair M  |
|   |  A8 | SBU1 | - | - | -  |
|   |  A9 | VBUS | VBUS_STLK | - | Power  |
|   |  A12 | GND | GND | - | Ground  |
|   |  B1 | GND | GND | - | Ground  |
|   |  B4 | VBUS | VBUS_STLK | - | Power  |
|   |  B5 | CC2 | STLK_UCPD_CC2_C | PC4 | USB PD controller side for the CC2 pin  |
|   |  B6 | D+ | STLK_USB_P | PB15 | USB differential pair P  |
|   |  B7 | D- | STLK_USB_N | PB14 | USB differential pair M  |
|   |  B9 | VBUS | VBUS_STLK | - | Power  |
|   |  B12 | GND | GND | - | Ground  |

UM3417 - Rev 4

page 26/46

---

ST

UM3417

Board connectors

## 8.2 User USB Type-C® connector (CN8)

Figure 14. USB Type-C® connector (CN8) front view


> **[Figure : img-15.jpeg]**
> **Type de figure :** photographie en gros plan d'un composant électronique, sur fond blanc uniforme. Il s'agit très probablement d'un connecteur de type USB Type-C coudé (à angle droit) pour montage sur circuit imprimé.
> 
> **Description générale :** le connecteur est présenté en vue trois quarts, légèrement de côté et de dessus. Il occupe la majeure partie du cadre, centré.
> 
> **Éléments visibles :**
> - **Corps métallique (blindage) :** la partie supérieure et frontale est constituée d'une coque métallique argentée, brillante, aux arêtes nettes et au profil rectangulaire arrondi.
> - **Ouverture frontale :** une fente allongée et horizontale, de couleur sombre, ouvre sur la face avant. Elle correspond à l'entrée du câble ou du connecteur mâle, avec quelques contacts métalliques visibles à l'intérieur.
> - **Marquages :** de petites inscriptions ou symboles sombres sont visibles sur la face supérieure de la coque métallique, mais ils sont trop petits pour être lisibles.
> - **Base plastique :** la partie inférieure et arrière est en plastique noir mat, qui sert d'isolant et de support.
> - **Broches (pattes) :** plusieurs broches métalliques, de couleur argentée ou dorée, sortent de la base noire vers le bas. Elles sont disposées en plusieurs rangées parallèles, destinées à être soudées dans les trous d'un circuit imprimé.
> 
> **Couleurs dominantes :** argent/gris métallique pour la coque, noir pour l'isolant et l'ouverture, fond blanc neutre.
> 
> **Informations contextuelles :** aucune légende, échelle ou texte lisible n'est présent. L'image ne montre que le composant isolé, sans contexte d'utilisation ni dimensions de référence.


The related pinout for the user USB connector is listed in Table 13.

Table 13. User USB Type-C® connector (CN8) pinout

|  Connector | Pin number | Pin name | Signal name | STM32 pin | Function  |
| --- | --- | --- | --- | --- | --- |
|  CN8 | A1 | GND | GND | - | Ground  |
|   |  A4 | VBUS | VBUSc | - | Power  |
|   |  A5 | CC1 | UCPD_CC1 | UCPD1_CC1 | USB PD controller side for the CC1 pin  |
|   |  A6 | D+ | USB_P | OTG1_HSDP | USB differential pair P  |
|   |  A7 | D- | USB_N | OTG1_HSDM | USB differential pair M  |
|   |  A8 | SBU1 | - | - | -  |
|   |  A9 | VBUS | VBUSc | - | Power  |
|   |  A12 | GND | GND | - | Ground  |
|   |  B1 | GND | GND | - | Ground  |
|   |  B4 | VBUS | VBUSc | - | Power  |
|   |  B5 | CC2 | UCPD_CC2 | UCPD1_CC2 | USB PD controller side for the CC2 pin  |
|   |  B6 | D+ | USB_FS_P | OTG1_HSDP | USB differential pair P  |
|   |  B7 | D- | USB_FS_N | OTG1_HSDM | USB differential pair M  |
|   |  B9 | VBUS | VBUSc | - | Power  |
|   |  B12 | GND | GND | - | Ground  |

UM3417 - Rev 4

page 27/46

---

[LOGO]

UM3417

Board connectors

### 8.3 Camera module connector (CN6)

A CSI camera module is supported thanks to the 22-pin dedicated ZIF connector (CN6). The camera module with RPI0 standard can be connected to the Nucleo board through a flexible cable.

Table 14 describes the camera module connector (CN6) pinout.

Table 14. Camera module connector (CN6) pinout

|  MIPI20 pin number | Signal name | STM32 pin | Function  |
| --- | --- | --- | --- |
|  1 | GND | - | -  |
|  2 | CSI_D0_N | CSI_D0N | MIPI-CSI receiver 1 data Lane 1 negative  |
|  3 | CSI_D0_P | CSI_D0P | MIPI-CSI receiver 1 data Lane 1 positive  |
|  4 | GND | - | -  |
|  5 | CSI_D1_N | CSI_D1N | MIPI-CSI receiver 1 data Lane 2 negative  |
|  6 | CSI_D1_P | CSI_D1P | MIPI-CSI receiver 1 data Lane 2 positive  |
|  7 | GND | - | -  |
|  8 | CSI_CLK_N | CSI_CKN | clock Lane negative  |
|  9 | CSI_CLK_P | CSI_CKP | clock Lane positive  |
|  10 | GND | - | -  |
|  11 | TOF_LPn | PG9 | Time-of-Flight low power  |
|  12 | TOF_INT | PB13 | Time-of-Flight interruption  |
|  13 | GND | - | -  |
|  14 | IMU_INT1 | PG12 | Inertial motion unit interruption  |
|  15 | IMU_INT2 | PB1 | Inertial motion unit interruption  |
|  16 | GND | - | -  |
|  17 | NRST_CAM | PO5 | Camera module reset  |
|  18 | PWR_EN | PA0 | Camera module enable  |
|  19 | GND | - | -  |
|  20 | I2C2_SCL | PB10 | I2C2 SCL  |
|  21 | I2C2_SDA | PB11 | I2C2 SDA  |
|  22 | VDD_CAM | - | 3V3  |

UM3417 - Rev 4

page 28/46

---

ST

UM3417

Board connectors

### 8.4 Ethernet RJ45 connector (CN11)

The STM32N6 Nucleo-144 board supports 10 Mbps/100 Mbps Ethernet communication with a PHY (U15) and integrated RJ45 connector (CN11). The Ethernet PHY is connected to the MCU via the RMII interface.

The X4 oscillator generates the 25 MHz clock for the PHY. The 50 MHz clock for the MCU (derived from the 25 MHz crystal oscillator) is provided by the RMII_REF_CLK of the PHY.

Figure 15. Ethernet RJ45 connector (CN11) front view


> **[Figure : img-16.jpeg]**
> **Type de figure :** Photo ou schéma technique en vue frontale d'un connecteur réseau **RJ45** (prise Ethernet femelle), représenté de face, sur fond blanc.
> 
> **Description générale :** Le connecteur a une forme rectangulaire à coins arrondis, avec un contour gris foncé. L'intérieur est gris moyen et présente une zone centrale en relief, où se trouve l'ouverture destinée à la fiche.
> 
> **Éléments visibles :**
> - **Voyant vert** : petit rectangle vert situé en haut à gauche du connecteur, avec un contour sombre.
> - **Voyant jaune** : petit rectangle jaune situé en haut à droite, symétrique du voyant vert.
> - **Contacts (broches)** : dans la partie basse de l'ouverture, une série de fines lamelles métalliques verticales, de couleur gris clair, alignées horizontalement. Elles correspondent aux huit contacts du connecteur.
> - **Numérotation** : sous le connecteur, une bande noire comporte des cases rectangulaires noires, alignées horizontalement. Des repères numériques sont imprimés en blanc ou en gris clair. Le numéro « 1 » apparaît à droite, et le chiffre de gauche semble indiquer « 8 » ou « 12 ». Des points de suite (« . . . . . . ») relient les deux extrémités. Cette légende est peu lisible à cette résolution.
> 
> **Couleurs significatives :** le vert et le jaune des voyants sont les seules couleurs vives. Ils indiquent généralement l'état de la liaison (vert : liaison active ou débit élevé ; jaune : activité ou débit moindre, selon le matériel).
> 
> **Informations contextuelles :** aucune légende, aucun titre ni axe. La figure sert à identifier visuellement les voyants et la numérotation des broches d'un port RJ45, utile pour le câblage ou le dépannage réseau.


1. Green LED: Ethernet traffic
2. Amber LED: Ethernet connection

The related pinout for the Ethernet connector is listed in Table 15.

Table 15. Ethernet connector (CN11) pinout

|  Connector | Pin number | Description | MCU pin | Pin number | Description | MCU pin  |
| --- | --- | --- | --- | --- | --- | --- |
|  CN11 | 1 | TX+ | - | 7 | NC | -  |
|   |  2 | TX- | - | 8 | NC | -  |
|   |  3 | RX+ | - | 9 | Yellow LED cathode | -  |
|   |  4 | NC | - | 10 | Yellow LED anode | -  |
|   |  5 | NC | - | 11 | Green LED cathode | -  |
|   |  6 | RX- | - | 12 | Green LED anode | -  |

UM3417 - Rev 4

page 29/46

---

ST

UM3417

Board connectors

# 8.5

# ARDUINO® Uno V3 V3 connectors (CN4, CN5, CN13, CN14)

The ARDUINO® Uno V3 connectors (CN4, CN5, CN13, and CN14) are female connectors supporting the ARDUINO® Uno V3 standard.

Figure 16. ARDUINO® Uno V3 connectors


> **[Figure : img-17.jpeg]**
> **Type de figure :** Photographie en vue de dessus d'une carte de développement électronique, avec annotations ajoutées sous forme d'étiquettes.
> 
> **Carte :** Il s'agit d'une carte de type Nucleo (format allongé, environ deux fois plus longue que large), à circuit imprimé blanc et bleu clair. Le logo ST (STMicroelectronics) est visible sur le circuit intégré principal, au centre. Sur le bord supérieur gauche, une inscription partielle « MB1940C » figure sur la carte.
> 
> **Composants principaux :**
> - **Microcontrôleur central :** un grand boîtier carré noir, au centre de la carte, portant le logo ST.
> - **Connecteurs en haut :** un connecteur USB (en haut à droite), plusieurs en-têtes de broches et des composants plus petits.
> - **Connecteurs en bas :** un connecteur Ethernet RJ45 métallique (beige/doré), un port USB (type C, en bas au centre-droit) et une nappe plate de type FFC étiquetée « Camera » (bas gauche).
> - **Boutons :** un bouton-poussoir bleu en bas à gauche et un bouton noir/rouge de réinitialisation (Reset) en bas à droite.
> - **Bordures :** de longues rangées de broches noires (en-têtes femelles) sur les côtés gauche et droit, et des rangées de plots dorés circulaires sur les bords inférieurs (connecteurs Morpho).
> 
> **Annotations (étiquettes noires avec lignes roses/magenta pointant vers les broches) :**
> - **« ARDUINO® Power (CN5) »** : pointe vers le groupe de broches d'alimentation sur le côté gauche, en haut.
> - **« ARDUINO® Analog (CN4) »** : pointe vers les broches analogiques sur le côté gauche, plus bas.
> - **« ARDUINO® Digital 15-8 (CN14) »** : pointe vers les broches numériques 8 à 15, sur le côté droit, en haut.
> - **« ARDUINO® Digital 7-0 (CN13) »** : pointe vers les broches numériques 0 à 7, sur le côté droit, plus bas.
> 
> **Couleurs significatives :** fond de la carte blanc et bleu clair, composants noirs, connecteurs métalliques dorés et beiges, annotations en noir avec traits magenta. L'ensemble indique la compatibilité du connecteur avec le format d


DT59593V1

UM3417 - Rev 4

page 30/46

---

ST

UM3417

Board connectors

Note:

The analog level limit is 1.8 V while the digital I/O level is up to 3.3 V in the pins of the MCU. To avoid any risk of damaging the pins of the MCU, an amplifier is used to down the voltage level for each analog pin and implement two functions (both analog and digital) in the ARDUINO® pins (A0–A5), connecting two pins (one analog and one digital I/O) to each ARDUINO® pin (A0–A5). The basic logic is as the picture below shows.

Figure 17. ADC/ARDUINO® input voltage adaptation


> **[Figure : img-18.jpeg]**
> Il s'agit d'un schéma de bloc (diagramme fonctionnel) simple, de type électronique ou système embarqué, dessiné sur fond blanc avec des traits noirs fins et un style typographique italique pour les noms de blocs.
> 
> Contenu et organisation, de gauche à droite :
> 
> 1. À gauche, une flèche d'entrée pointant vers la droite, étiquetée « 3V3 ADC from ARDUINO® ». Elle indique un signal analogique de 3,3 V provenant d'un convertisseur analogique-numérique (ADC) d'une carte Arduino®.
> 
> 2. Au centre, un petit rectangle blanc à bordure noire contenant le texte en italique « Amplifier » (amplificateur). Il reçoit le signal d'entrée.
> 
> 3. Entre l'amplificateur et le bloc de droite, une flèche sortante annotée « 1V8 ADC », indiquant que le signal est atténué ou adapté à 1,8 V pour l'entrée ADC de la cible.
> 
> 4. À droite, un grand rectangle gris clair à bordure noire, occupant environ la moitié droite de l'image. Il contient à gauche le libellé « ADC » avec une petite flèche d'entrée, et au centre le texte en italique « STM32N657X0H3Q MCU », sur deux lignes. Ce bloc représente le microcontrôleur STMicroelectronics STM32N657, dont l'entrée ADC reçoit le signal à 1,8 V.
> 
> Informations clés : la chaîne transforme un signal 3,3 V en un signal 1,8 V compatible avec le niveau logique et la plage d'entrée du microcontrôleur. Aucune valeur de gain, aucun graphe, aucune légende d'axes ni couleur significative n'est présente ; seul le noir, le blanc et le gris clair sont utilisés.


DT59594V1

The related pinout for the ARDUINO® Uno V3 connectors is listed in tables 16, 17, 18, and 19.

Table 16. ARDUINO® Uno V3 power connector (CN5) pinout

|  Pin number | Pin name | MCU pin | Function  |
| --- | --- | --- | --- |
|  1 | - | - | 5V_IN test  |
|  2 | IOREF | - | 3V3 ref  |
|  3 | RESET | NRST | Reset  |
|  4 | +3V3 | - | 3.3 V output  |
|  5 | +5V | - | 5 V output  |
|  6 | GND | - | Ground  |
|  7 | GND | - | Ground  |
|  8 | VIN | - | Power input  |

Table 17. ARDUINO® Uno V3 analog connector (CN4) pinout

|  Pin number | Pin name | MCU pin | Function  |
| --- | --- | --- | --- |
|  1 | A0 | PF5 or PA8^{(1)} | ADC12_INP5 (PA8)  |
|  2 | A1 | PC10 or PA9^{(1)} | ADC12_INP10 (PA9)  |
|  3 | A2 | PF6 or PA10^{(1)} | ADC12_INP11 (PA10)  |
|  4 | A3 | PA2 or PA12^{(1)} | ADC12_INP13 (PA12)  |
|  5 | A4 | PC12/PF3^{(1)} or PC1^{(2)} | ADC1_INP16 (PF3) or I2C1_SDA (PC1)  |
|  6 | A5 | PH2/PG15^{(1)} or PH9^{(2)} | ADC12_INP7 (PG15) or I2C1_SCL (PH9)  |

1. Since for ADC, the level of MCU pins is 1.8 V, while for digital I/Os the level of MCU pins is 3.3 V.

2. By default, the I2C1 function is disabled with the configuration: SB2 and SB4 OFF, SB3 and SB5 ON. To get the I2C1 function, the configuration must be: SB2 and SB4 ON, SB3 and SB5 OFF.

UM3417 - Rev 4

page 31/46

---

[LOGO]

UM3417

Board connectors

Table 18. ARDUINO® Uno V3 digital [15-8] connector (CN14) pinout

|  Pin number | Pin name | MCU pin | Function  |
| --- | --- | --- | --- |
|  10 | D15 | PH9 | I2/3C1_SCL  |
|  9 | D14 | PC1 | I2/3C1_SDA  |
|  8 | AREF | - | AVDD  |
|  7 | GND | - | Ground  |
|  6 | D13 | PE15 | SPI5_SCK  |
|  5 | D12 | PG1 | SPI5_MISO  |
|  4 | D11 | PG2 | TIM14_CH1 or SPI5_MOSI  |
|  3 | D10 | PA3 | TIM16_CH1 or SPI5_CS  |
|  2 | D9 | PD7 | TIM1_CH2  |
|  1 | D8 | PD12 | -  |

Table 19. ARDUINO® Uno V3 digital [7-0] connector (CN13) pinout

|  Pin number | Pin name | MCU pin | Function  |
| --- | --- | --- | --- |
|  8 | D7 | PE11 | -  |
|  7 | D6 | PD5 | TIM1_CH4N  |
|  6 | D5 | PE10 | TIM1_CH2N  |
|  5 | D4 | PE0 | -  |
|  4 | D3 | PE9 | TIM1_CH1  |
|  3 | D2 | PD0 | -  |
|  2 | D1 | PD8 | USART3_TX  |
|  1 | D0 | PD9 | USART3_RX  |

UM3417 - Rev 4

page 32/46

---

ST

UM3417

Board connectors

### 8.6 ST morpho connectors (CN2, CN3, CN15, CN16)

The ST morpho consists of CN2, CN3, CN15, and CN16 male pin header footprints (CN2 and CN16 are not soldered by default). They can be used to connect the STM32 Nucleo-144 board to an extension board or a prototype/wrapping board placed on top of it. Most of the signals and power pins of the STM32 are available on the ST morpho connector. An oscilloscope, a logic analyzer, or a voltmeter can also probe this connector.

Figure 18. ST morpho connector


> **[Figure : img-19.jpeg]**
> **Type de figure :** Photographie en vue de dessus d'une carte électronique de développement, sur fond blanc uniforme. La carte est disposée verticalement. Elle est essentiellement blanche avec des pistes et composants bleu clair et noir.
> 
> **Éléments principaux :**
> - **Haut de la carte :** un connecteur USB de type C au centre, des petits connecteurs et boutons, ainsi que deux LED ou boutons ronds en haut à droite.
> - **Gauche :** un long connecteur femelle noir, légendé « ST morpho pin header (CN3) », relié par une ligne rose à son étiquette placée à gauche de l'image. Le texte imprimé sur la carte indique « MB1940C ».
> - **Droite :** un second long connecteur femelle noir, légendé « ST morpho pin header (CN15) », relié par une ligne rose à son étiquette placée à droite de l'image.
> - **Bords inférieurs gauche et droit :** deux rangées de plots dorés ronds, qui correspondent aux broches des en-têtes morpho.
> - **Centre :** un grand microcontrôleur carré noir avec le logo ST (ST Microelectronics) sur le coin supérieur droit, entouré de nombreux petits composants (condensateurs, résistances, circuits intégrés).
> - **Partie inférieure :**
>   - un connecteur Ethernet RJ45 argenté avec des LED, à droite ;
>   - un connecteur USB de type C au centre-gauche ;
>   - un bouton bleu rond en bas à gauche ;
>   - un bouton noir rond en bas à droite ;
>   - un connecteur plat (FFC) gris, étiqueté « Camera », sur le côté gauche médian.
> - **Marquages :** de nombreux numéros et labels de référence (CN, U, SB, LD, etc.) en sérigraphie blanche et bleue. Un logo bleu apparaît à droite du microcontrôleur.
> - **Coin inférieur droit de l'image :** un texte vertical de référence de document (type « DT5…V1 »), typique des documents techniques ST.
> 
> **Couleurs significatives :** blanc (PCB), bleu (sérigraphie et boutons), noir (connecteurs, microcontrôleur


UM3417 - Rev 4

page 33/46

---

ST

UM3417

Board connectors

Table 20 and Table 21 show the pin assignments for the STM32 on the ST morpho connector.

Table 20. ST morpho connector (CN3, CN15) pin assignment

|  CN3 odd pins |   | CN3 even pins |   | CN15 odd pins |   | CN15 even pins  |   |
| --- | --- | --- | --- | --- | --- | --- | --- |
|  Pin number | Pin name | Pin number | Pin name | Pin number | Pin name | Pin number | Pin name  |
|  1 | NC | 2 | OTG1_HSDM_CON | 1 | PE12 | 2 | PE6  |
|  3 | PC2 | 4 | OTG1_HSDP_CON | 3 | PH9 | 4 | PE5  |
|  5 | VDDIO | 6 | 5V | 5 | PC1 | 6 | PD6  |
|  7 | BOOT0 | 8 | GND | 7 | VREFP | 8 | 5V_STLK^{(2)}  |
|  9 | PH0 | 10 | VDDIO4 | 9 | GND | 10 | PB2  |
|  11 | PH1 | 12 | IOREF | 11 | PE15 | 12 | NC/PB3^{(1)}  |
|  13 | PC4 | 14 | NRST | 13 | PG1 | 14 | PB8  |
|  15 | PC5 | 16 | 3V3 | 15 | PG2 | 16 | PB9  |
|  17 | PC0 | 18 | 5V | 17 | PA3 | 18 | PB14  |
|  19 | GND | 20 | GND | 19 | PD7 | 20 | GND  |
|  21 | PE4 | 22 | GND | 21 | PD12 | 22 | PE7  |
|  23 | PC13 | 24 | VIN | 23 | PE11 | 24 | PE1  |
|  25 | PC3 | 26 | PH4 | 25 | PD5 | 26 | PE14  |
|  27 | PC15 | 28 | PF5 | 27 | PE10 | 28 | PE13  |
|  29 | PC14 | 30 | PC10 | 29 | PE0 | 30 | PE2  |
|  31 | VDDIO5 | 32 | PF6 | 31 | PE9 | 32 | AGND  |
|  33 | VBAT | 34 | PA2 | 33 | PD0 | 34 | PD10  |
|  35 | BOOT1 | 36 | PC12 | 35 | PD8 | 36 | PD11  |
|  37 | PC8 | 38 | PH2 | 37 | PD9 | 38 | PA1  |

Table 21. ST morpho connector (CN2, CN16) pin assignment

|  CN2 odd pins |   | CN2 even pins |   | CN16 odd pins |   | CN16 even pins  |   |
| --- | --- | --- | --- | --- | --- | --- | --- |
|  Pin number | Pin name | Pin number | Pin name | Pin number | Pin name | Pin number | Pin name  |
|  1 | PF8 | 2 | NC/PB1^{(1)} | 1 | GND | 2 | PP1  |
|  3 | PG7 | 4 | PF2 | 3 | PP0 | 4 | PP2  |
|  5 | NC | 6 | PF1 | 5 | PO0 | 6 | PP3  |
|  7 | NC | 8 | PF0 | 7 | PO1 | 8 | PP4  |
|  9 | NC | 10 | PF9 | 9 | PO2 | 10 | PP5  |
|  11 | GND | 12 | PH5 | 11 | PO3 | 12 | PP6  |
|  13 | PG5 | 14 | NC | 13 | PO4 | 14 | PP7  |
|  15 | NC | 16 | NC/PB13^{(1)} | 15 | PE8 | 16 | GND  |
|  17 | PG14 | 18 | PG4 | 17 | NC | 18 | PP8  |
|  19 | NC | 20 | PG6 | 19 | PD13 | 20 | PP9  |
|  21 | NC/PG12^{(1)} | 22 | GND | 21 | PA4 | 22 | PP10  |

UM3417 - Rev 4

page 34/46

---

ST

UM3417

Board connectors

|  CN2 odd pins |   | CN2 even pins |   | CN16 odd pins |   | CN16 even pins  |   |
| --- | --- | --- | --- | --- | --- | --- | --- |
|  Pin number | Pin name | Pin number | Pin name | Pin number | Pin name | Pin number | Pin name  |
|  23 | PG3 | 24 | NC/PG9^{(1)} | 23 | PD15 | 24 | PP11  |
|  25 | PC9 | 26 | PB15 | 25 | GND | 26 | PP12  |
|  27 | PC11 | 28 | PC6 | 27 | PD3 | 28 | PP13  |
|  29 | PH8 | 30 | PH7 | 29 | PG13 | 30 | PP14  |
|  31 | NC | 32 | PH3 | 31 | PN12 | 32 | PP15  |

1. PG12, PB1, PB13, PG9, PB3 are disconnected by default.

2. ST_STLK is 5V power, coming from the STLINK-V3EC USB connector. It rises before the 5V signal of the board.

### 8.7 Solder bridge configuration for connectors

Table 22 details the solder bridges of the STM32N6 Nucleo-144 board for the expansion connector.

Table 22. Solder bridge configuration

|  Definition | Solder bridge | Setting^{(1)} | Comment  |
| --- | --- | --- | --- |
|  ST morpho (CN2 pin 21) | SB29 | ON | PG12 is connected to ST morpho CN2 pin 21  |
|   |   |  **OFF** | **PG12 is connected to CN6 camera module board IMU_INT1**  |
|  ST morpho (CN2 pin 2) | SB27 | ON | PB1 is connected to ST morpho CN2 pin 2  |
|   |   |  **OFF** | **PB1 is connected to CN6 camera module board IMU_INT2**  |
|  ST morpho (CN2 pin 16) | SB28 | ON | PB13 is connected to ST morpho CN2 pin 16  |
|   |   |  **OFF** | **PB13 is connected to CN6 camera module board TOF_INT**  |
|  ST morpho (CN2 pin 24) | SB30 | ON | PG9 is connected to ST morpho CN2 pin 24  |
|   |   |  **OFF** | **PG9 is connected to CN6 camera module board TOF_LPn**  |
|  OSC32_IN PC14 | R36 | ON | PC14 is connected to ST morpho CN3 pin 29  |
|   |   |  **OFF** | **PC14 is disconnected to ST morpho CN3 pin 29**  |
|  OSC32_OUT PC15 | R39 | ON | PC15 is connected to ST morpho CN3 pin 27  |
|   |   |  **OFF** | **PC15 is disconnected to ST morpho CN3 pin 27**  |
|  OSC_IN PH0 | R83 | ON | PH0 is connected to ST morpho CN3 pin9  |
|   |   |  **OFF** | **PH0 is disconnected to ST morpho CN3 pin9**  |
|  OSC_OUT PH1 | R62 | ON | PH1 is connected to ST morpho CN3 pin 11  |
|   |   |  **OFF** | **PH1 is disconnected to ST morpho CN3 pin 11**  |
|  TRACE_CLK PB3 | SB26 | ON | PH0 is connected to ST morpho CN15 pin 12  |
|   |   |  **OFF** | **PB3 is not connected to ST morpho CN15 pin 12**  |
|   |  SB36 | **ON** | **PB3 is connected to MIPI20 connector CN1 pin 12**  |
|   |   |  OFF | PB3 is not connected to MIPI20 connector CN1 pin 12  |

1. The default configuration is in bold.

UM3417 - Rev 4

page 35/46

---

UM3417

NUCLEO-N657X0-Q product information

# 9 NUCLEO-N657X0-Q product information

# 9.1 Product marking

The product and each board composing the product are identified with one or several stickers. The stickers, located on the top or bottom side of each PCB, provide product information:

- Main board featuring the target device: product order code, product identification, serial number, and board reference with revision.

Single-sticker example:


> **[Figure : img-20.jpeg]**
> **Type de figure :** Photo ou capture d'une étiquette produit, de petite taille et de faible résolution. Ce n'est ni un graphe ni un schéma scientifique.
> 
> **Mise en page :** Fond blanc. À gauche, quatre lignes de texte noir ou gris foncé, alignées à gauche, de taille décroissante vers le bas :
> 
> 1. « Product order code » (intitulé du champ)
> 2. « Product identification » (intitulé du champ)
> 3. « syywwxxxxx » (valeur à remplir ou à lire, format de type année/semaine suivi de chiffres)
> 4. « MBxxxx-Variant-yzz » (référence produit avec préfixe « MB », suivi d'un suffixe « Variant » et d'un code alphanumérique)
> 
> Les « x », « y », « z » et « ww » sont des espaces réservés, qui indiquent un format et non des valeurs réelles.
> 
> **Élément graphique à droite :** Un bloc carré ou rectangulaire bleu foncé, à bordure bleue, contenant un motif noir et blanc en damier serré. Il s'agit probablement d'un code 2D (de type Data Matrix ou QR), destiné à être lu par scanner. Il est visible mais trop petit pour être décodé.
> 
> **Couleurs significatives :** Bleu (code 2D et son cadre), noir ou gris foncé (texte), blanc (fond).
> 
> **Informations contextuelles :** Il s'agit vraisemblablement d'une étiquette d'identification de produit ou de commande, probablement d'un fabricant de dispositifs ou de composants techniques. La référence « MB » et la mention « Variant » suggèrent une désignation de modèle avec déclinaisons.


Dual-sticker example:


> **[Figure : img-21.jpeg]**
> Il s'agit d'une figure schématique de petite taille, de type **exemple d'étiquette ou de marquage produit**, présentée horizontalement sur fond blanc.
> 
> **Structure générale :** trois éléments alignés de gauche à droite, séparés par le mot « and ».
> 
> **1. Encadré de gauche :** un rectangle blanc à bordure noire fine contenant deux lignes de texte noir en police sans-serif :
> - « Product order code »
> - « Product identification »
> 
> **2. Mot central :** « and », en texte noir, placé entre les deux encadrés, indiquant une combinaison des deux informations.
> 
> **3. Encadré de droite :** un rectangle blanc à bordure noire, plus large que le premier, contenant :
> - À gauche, deux lignes de texte :
>   - « MBxxxx-Variant-yzz » (ligne du haut, les « x » et « yzz » sont des espaces réservés à remplacer par des valeurs réelles)
>   - « syywwxxxxx » (ligne du bas, avec « yy », « ww » et « xxxxx » comme marqueurs de format, probablement une date de fabrication sous forme année/semaine et un numéro de série)
> - À droite, un **code QR** noir et blanc, de forme carrée, occupant la hauteur de l'encadré.
> 
> **Couleurs :** uniquement noir, blanc et gris clair ; aucune couleur vive ou significative.
> 
> **Interprétation :** la figure illustre le format d'une étiquette produit, où un code de commande produit et une identification produit sont associés à un code de type « MBxxxx-Variant-yzz » et à un numéro de série de format « syywwxxxxx », complété par un QR code. Il n'y a ni axes, ni graphique, ni légende autre que les textes décrits.


- Other boards if any: board reference with revision and serial number.

Examples:


> **[Figure : img-22.jpeg]**
> **Type de figure :** schéma d'étiquettes ou d'exemples de codes d'identification, composé de quatre motifs séparés par le mot « or » (« ou »). L'image est horizontale, en noir et blanc, sur fond blanc, avec des contours gris-bleu.
> 
> **Contenu, de gauche à droite :**
> 
> 1. **Premier encadré** (rectangle à bordure fine) : à gauche, deux lignes de texte, « syywwxxxxx » en haut et « MBxxxx-Variant-yzz » en dessous. À droite, un code QR carré, dans un cadre distinct.
> 2. **Le mot « or »** (ou) en texte noir.
> 3. **Deuxième encadré** : à gauche, les mêmes informations dans l'ordre inverse, « MBxxxx-Variant-yzz » en haut puis « syywwxxxxx » en dessous. À droite, un code QR carré dans un cadre.
> 4. **Le mot « or »** à nouveau.
> 5. **Un code QR isolé**, dans un petit cadre carré.
> 6. **Le mot « or »** une dernière fois.
> 7. **Un code QR isolé**, sans cadre apparent, à droite de l'image.
> 
> **Informations représentées :** l'image montre des formats alternatifs d'un même identifiant. Il s'agit d'une chaîne de type « syywwxxxxx » (suite de chiffres et de lettres minuscules) et d'une chaîne de type « MBxxxx-Variant-yzz » (préfixe « MB », nombre, mot « Variant » et suffixe « yzz »). Les « x », « y », « z » et « w » sont des substituts génériques de caractères. Les codes QR encodent probablement ces mêmes identifiants.
> 
> **Couleurs :** palette principalement noir, blanc et gris-bleu pour les bordures et le texte. Aucune couleur vive ni signification chromatique particulière.
> 
> **Contexte :** l'image illustre sans doute une documentation technique ou un guide d'étiquetage, montrant que l'identifiant peut apparaître sous forme de texte, de code QR, ou des deux à la fois, dans un ordre variable.


On the main board sticker, the first line provides the product order code, and the second line the product identification.

On all board stickers, the line formatted as "MBxxxx-Variant-yzz" shows the board reference "MBxxxx", the mounting variant "Variant" when several exist (optional), the PCB revision "y", and the assembly revision "zz", for example B01. The other line shows the board serial number used for traceability.

Products and parts labeled as "ES" or "E" are not yet qualified or feature devices that are not yet qualified. STMicroelectronics disclaims any responsibility for consequences arising from their use. Under no circumstances will STMicroelectronics be liable for the customer's use of these engineering samples. Before deciding to use these engineering samples for qualification activities, contact STMicroelectronics' quality department.

"ES" or "E" marking examples of location:

- On the targeted STM32 that is soldered on the board (for an illustration of STM32 marking, refer to the STM32 datasheet Package information paragraph at the www.st.com website).
Next to the ordering part number of the evaluation tool that is stuck, or silk-screen printed on the board.

Some boards feature a specific STM32 device version, which allows the operation of any bundled commercial stack/library available. This STM32 device shows a "U" marking option at the end of the standard part number and is not available for sales.

To use the same commercial stack in their applications, the developers might need to purchase a part number specific to this stack/library. The price of those part numbers includes the stack/library royalties.

UM3417 - Rev 4

page 36/46

---

UM3417

NUCLEO-N657X0-Q product information

## 9.2 NUCLEO-N657X0-Q product history

Table 23. Product history

|  Order code | Product identification | Product details | Product change description | Product limitations  |
| --- | --- | --- | --- | --- |
|  NUCLEO-N657X0-Q | NUN657X0Q$CR1 | MCU: • STM32N657X0 silicon revision "B" | Initial revision | No limitation  |
|   |   |  MCU errata sheet: • STM32N6xxx device errata (ES0620)  |   |   |
|   |   |  Board: • MB1940-N657X0Q-C02 (main board)  |   |   |

## 9.3 Board revision history

Table 24. Board revision history

|  Board reference | Board variant and revision | Board change description | Board limitations  |
| --- | --- | --- | --- |
|  MB1940 (main board) | N657X0Q-C02 | Initial revision | No limitation  |

UM3417 - Rev 4

page 37/46

---

UM3417

Compliance statements and conformity declarations

# 10 Compliance statements and conformity declarations

## 10.1 Federal Communications Commission (FCC) compliance statement

Part 15.19

This device complies with part 15 of the FCC rules. Operation is subject to the following two conditions: (1) this device may not cause harmful interference, and (2) this device must accept any interference received, including interference that may cause undesired operation.

Part 15.21

Any changes or modifications to this equipment not expressly approved by STMicroelectronics may cause harmful interference and void the user's authority to operate this equipment.

Part 15.105

This equipment has been tested and found to comply with the limits for a Class A digital device, pursuant to part 15 of the FCC Rules. These limits are designed to provide reasonable protection against harmful interference when the equipment is operated in a commercial environment. This equipment generates, uses, and can radiate radio frequency energy and, if not installed and used in accordance with the instruction manual, may cause harmful interference to radio communications. Operation of this equipment in a residential area is likely to cause harmful interference in which case the user will be required to correct the interference at their own expense.

Note: Use only shielded cables.

Responsible Party - U.S. Contact Information:

Francesco Doddo

STMicroelectronics, Inc.

200 Summit Drive | Suite 405 | Burlington, MA 01803

USA

Telephone: +1 781-472-9634

## 10.2 Innovation, Science and Economic Development Canada (ISED) compliance statement

This product complies with the ICES-003 standard class A of the ISED regulation.

ISED Canada ICES-003 Compliance Label: CAN ICES (A)/NMB (A).

Note: Use only shielded cables.

Ce produit est conforme à la norme NMB-003 classe A de la ISDE.

Étiquette de conformité à la NMB-003 d'ISDE Canada : CAN ICES (A) / NMB (A).

Note: Utiliser uniquement des câbles blindés.

## 10.3 UKCA conformity

Simplified UK declaration of conformity

Hereby, the manufacturer STMicroelectronics, declares that the equipment type NUCLEO-N657X0-Q is in compliance with the UK Electromagnetic Compatibility Regulations 2016 (UK SI 2016 No. 1091) and with the Restriction of the Use of Certain Hazardous Substances in Electrical and Electronic Equipment Regulations 2012 (UK SI 2012 No. 3032).

Note: Use only shielded cables.

UM3417 - Rev 4

page 38/46

---

UM3417

Compliance statements and conformity declarations

## 10.4 CE conformity

### 10.4.1 Simplified EU declaration of conformity

Hereby, STMicroelectronics declares that the equipment type NUCLEO-N657X0-Q is in compliance with directives 2011/53/EU and 2015/863/EU (RoHS), and 2014/30/EU (EMC).

Note:
- RoHS: Restriction of hazardous substances
- EMC: Electromagnetic compatibility

#### Warning

This device is compliant with Class A of EN55032/CISPR32. In a residential environment, this equipment may cause radio interference.

Note: Use only shielded cables.

### 10.4.2 Déclaration de conformité UE simplifiée

STMicroelectronics déclare que l'équipement électrique du type NUCLEO-N657X0-Q est conforme aux directives 2011/53/UE et 2015/863/UE (LdSD), et à la directive 2014/30/UE (CEM).

Note:
- LdSD : directive sur la limitation de l'utilisation des substances dangereuses
- CEM : compatibilité électromagnétique

#### Avertissement

Cet équipement est conforme à la Classe A de la EN55032 / CISPR 32. Dans un environnement résidentiel, cet équipement peut créer des interférences radio.

Note: Utiliser uniquement des câbles blindés.

UM3417 - Rev 4

page 39/46

---

UM3417

Product disposal

## 11 Product disposal

Disposal of this product: WEEE (Waste Electrical and Electronic Equipment)

(Applicable in Europe)


> **[Figure : img-23.jpeg]**
> Il s'agit d'un pictogramme (symbole d'information) représentant une poubelle à roues, de couleur noire sur fond blanc. La figure est en noir et blanc, sans couleurs significatives.
> 
> Le symbole montre un conteneur mobile rectangulaire à couvercle basculant, posé sur deux petites roues visibles à la base. Le bac présente des lignes verticales qui évoquent une structure en plastique ou en métal, et un couvercle incliné sur le dessus.
> 
> Une grande croix noire, formée de deux traits diagonaux qui traversent entièrement le conteneur, est superposée au symbole. Elle barre la poubelle de part en part, du coin supérieur gauche au coin inférieur droit et inversement.
> 
> Ce pictogramme signifie que le produit sur lequel il figure ne doit pas être jeté avec les déchets ménagers non triés. Il indique qu'il faut le rapporter à un point de collecte spécifique ou à un système de recyclage approprié, conformément à la directive européenne DEEE (déchets d'équipements électriques et électroniques). Il est généralement apposé sur les appareils électriques, les piles et les batteries.


This symbol on the product, accessories, or accompanying documents indicates that the product and its electronic accessories must not be disposed of with household waste at the end of their working life.

To prevent possible harm to the environment and human health from uncontrolled waste disposal, separate these items from other types of waste and recycle them responsibly at a designated collection point to promote the sustainable reuse of material resources.

Household users:

Contact the retailer that you purchased the product from or your local authority for details of your nearest designated collection point.

Business users:

Contact your dealer or supplier for further information.

UM3417 - Rev 4

page 40/46

---

UM3417

## Revision history

**Table 25. Document revision history**

|  Date | Revision | Changes  |
| --- | --- | --- |
|  03-Jan-2025 | 1 | Initial release.  |
|  14-Apr-2025 | 2 | Updated Figure 3. Default board configuration.  |
|  29-Aug-2025 | 3 | Updated: • Section 3.1: System requirements • Section 7.4.4: Consumption measurement • Section 11: Product disposal  |
|  09-Sep-2026 | 4 | Updated: • Section 1: Features • Section 5: Safety recommendations • Section 7: Hardware layout and configuration • Table 7. Solder bridge configuration for SMPS power supply • Section 8: Board connectors • Section 8.5: ARDUINO® Uno V3 V3 connectors (CN4, CN5, CN13, CN14) • Section 10: Compliance statements and conformity declarations  |

UM3417 - Rev 4

page 41/46

---

UM3417
Contents

# Contents

|  **1** | **Features** | **2**  |
| --- | --- | --- |
|  **2** | **Ordering information** | **3**  |
|  2.1 | Codification | 3  |
|  **3** | **Development environment** | **4**  |
|  3.1 | System requirements | 4  |
|  3.2 | Development toolchains | 4  |
|  3.3 | Demonstration software | 4  |
|  3.4 | EDA resources | 4  |
|  **4** | **Conventions** | **5**  |
|  **5** | **Safety recommendations** | **6**  |
|  5.1 | Targeted audience | 6  |
|  5.2 | Handling the board | 6  |
|  5.3 | Delivery recommendations | 6  |
|  5.4 | Power supply | 6  |
|  **6** | **Quick start** | **7**  |
|  6.1 | Getting started | 7  |
|  6.2 | Default board configuration | 7  |
|  **7** | **Hardware layout and configuration** | **9**  |
|  7.1 | Hardware board diagram and layout | 9  |
|  7.2 | Mechanical drawing | 12  |
|  7.3 | Embedded STLINK-V3EC | 13  |
|  7.3.1 | Drivers | 13  |
|  7.3.2 | Firmware upgrade | 13  |
|  7.3.3 | Using an external debug tool to program and debug the on-board STM32 | 14  |
|  7.4 | Power supply | 15  |
|  7.4.1 | External power supply input | 16  |
|  7.4.2 | Programming/debugging when the power supply is not from STLINK-V3EC (5V_STLK) | 20  |
|  7.4.3 | MCU power supply: internal or external SMPS | 20  |
|  7.4.4 | Consumption measurement | 21  |
|  7.5 | Clock sources | 21  |
|  7.5.1 | LSE clock supply | 21  |
|  7.5.2 | HSE clock supply | 22  |
|  7.6 | Boot modes | 22  |
|  7.7 | Reset sources | 23  |

UM3417 - Rev 4

page 42/46

---

[LOGO]

UM3417

Contents

7.8 LEDs...23
7.9 Push-buttons...24
7.10 USB Type-C® (HS, DRP)...24
7.11 Ethernet...25
7.12 Octo-SPI flash memory...25
7.13 Virtual COM port (VCP)...25

### 8 Board connectors...26

8.1 STLINK-V3EC USB Type-C® connector (CN10)...26
8.2 User USB Type-C® connector (CN8)...27
8.3 Camera module connector (CN6)...28
8.4 Ethernet RJ45 connector (CN11)...29
8.5 ARDUINO® Uno V3 V3 connectors (CN4, CN5, CN13, CN14)...30
8.6 ST morpho connectors (CN2, CN3, CN15, CN16)...33
8.7 Solder bridge configuration for connectors...35

### 9 NUCLEO-N657X0-Q product information...36

9.1 Product marking...36
9.2 NUCLEO-N657X0-Q product history...37
9.3 Board revision history...37

### 10 Compliance statements and conformity declarations...38

10.1 Federal Communications Commission (FCC) compliance statement...38
10.2 Innovation, Science and Economic Development Canada (ISED) compliance statement..38
10.3 UKCA conformity...38
10.4 CE conformity...39

10.4.1 Simplified EU declaration of conformity...39
10.4.2 Déclaration de conformité UE simplifiée...39

### 11 Product disposal...40

### Revision history...41

### List of tables...44

### List of figures...45

UM3417 - Rev 4

page 43/46

---

ST

UM3417

List of tables

# List of tables

Table 1. List of available products...3
Table 2. Codification explanation ... 3
Table 3. ON/OFF convention ... 5
Table 4. Default jumper configuration ... 8
Table 5. MIPI20 debug connector (CN1) pinout ... 14
Table 6. Power source capability ... 16
Table 7. Solder bridge configuration for SMPS power supply ... 20
Table 8. CN12 pin pairs and serial shunt values ... 21
Table 9. Boot modes...22
Table 10. USB pinout ... 24
Table 11. Ethernet pinout ... 25
Table 12. STLINK-V3EC USB Type-C \( ^{®} \) connector (CN10) pinout...26
Table 13. User USB Type-C \( ^{®} \) connector (CN8) pinout...27
Table 14. Camera module connector (CN6) pinout...28
Table 15. Ethernet connector (CN11) pinout ... 29
Table 16. ARDUINO® Uno V3 power connector (CN5) pinout ... 31
Table 17. ARDUINO® Uno V3 analog connector (CN4) pinout ... 31
Table 18. ARDUINO® Uno V3 digital [15-8] connector (CN14) pinout ... 32
Table 19. ARDUINO® Uno V3 digital [7-0] connector (CN13) pinout ... 32
Table 20. ST morpho connector (CN3, CN15) pin assignment ... 34
Table 21. ST morpho connector (CN2, CN16) pin assignment ... 34
Table 22. Solder bridge configuration ... 35
Table 23. Product history ... 37
Table 24. Board revision history... 37
Table 25. Document revision history...41

UM3417 - Rev 4

page 44/46

---

[LOGO]

UM3417

List of figures

## List of figures

Figure 1. NUCLEO-N657X0-Q top view. ... 1
Figure 2. NUCLEO-N657X0-Q bottom view ... 1
Figure 3. Default board configuration ... 8
Figure 4. Hardware block diagram ... 9
Figure 5. NUCLEO-N657X0-Q board top layout ... 10
Figure 6. NUCLEO-N657X0-Q board bottom layout ... 11
Figure 7. Board mechanical drawing (in millimeters) ... 12
Figure 8. USB Composite Device ... 13
Figure 9. Power supply architecture ... 15
Figure 10. CN9 [1-2]: 5V_STLK power source ... 17
Figure 11. CN9 [5-6]: 5V_VIN power source ... 18
Figure 12. CN9 [3-4]: 5V_USB_SNK power source ... 19
Figure 13. USB Type-C® connector (CN10) front view ... 26
Figure 14. USB Type-C® connector (CN8) front view ... 27
Figure 15. Ethernet RJ45 connector (CN11) front view ... 29
Figure 16. ARDUINO® Uno V3 connectors ... 30
Figure 17. ADC/ARDUINO® input voltage adaptation ... 31
Figure 18. ST morpho connector ... 33

UM3417 - Rev 4

page 45/46

---

[LOGO]

UM3417

# IMPORTANT NOTICE – READ CAREFULLY

STMicroelectronics NV and its subsidiaries (“ST”) reserve the right to make changes, corrections, enhancements, modifications, and improvements to ST products and/or to this document at any time without notice.

In the event of any conflict between the provisions of this document and the provisions of any contractual arrangement in force between the purchasers and ST, the provisions of such contractual arrangement shall prevail.

The purchasers should obtain the latest relevant information on ST products before placing orders. ST products are sold pursuant to ST’s terms and conditions of sale in place at the time of order acknowledgment.

The purchasers are solely responsible for the choice, selection, and use of ST products and ST assumes no liability for application assistance or the design of the purchasers’ products.

No license, express or implied, to any intellectual property right is granted by ST herein.

Resale of ST products with provisions different from the information set forth herein shall void any warranty granted by ST for such product.

If the purchasers identify an ST product that meets their functional and performance requirements but that is not designated for the purchasers’ market segment, the purchasers shall contact ST for more information.

ST and the ST logo are trademarks of ST. For additional information about ST trademarks, refer to www.st.com/trademarks. All other product or service names are the property of their respective owners.

Information in this document supersedes and replaces information previously supplied in any prior versions of this document.

© 2026 STMicroelectronics – All rights reserved

UM3417 - Rev 4

page 46/46