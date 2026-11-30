#!/bin/bash
# Compilation du modèle TFLite INT8 pour le STM32N6 (Neural-ART) avec STEdgeAI,
# copie des fichiers générés dans le firmware et conversion des poids en HEX.
#
# Usage : ./compilation.sh [chemin/vers/modele.tflite]
set -euo pipefail  # Arrête immédiatement le script si une commande échoue

# --------------------------------------------------
# Configuration
# --------------------------------------------------
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"

# Modèle retenu (ml/train_cnn1d.py) : déjà quantifié INT8 (entrée/sortie int8)
MODEL="${1:-$ROOT_DIR/models/best_cnn1d_manual_int8.tflite}"

FW_DIR="$ROOT_DIR/nucleo_stm32n657_xspiboot"
OUT_DIR="$SCRIPT_DIR/st_ai_output"
WS_DIR="$SCRIPT_DIR/st_ai_ws"

# Adresse des poids dans la NOR (doit correspondre à NETWORK_WEIGHTS_XSPI2_BASE_ADDR
# dans Core/Src/model/stai_model.c et à l'offset xSPI2 du .mpool)
WEIGHTS_ADDR=0x70380000

STEDGEAI="${STEDGEAI:-$(command -v stedgeai || echo /opt/ST/STEdgeAI/3.0/Utilities/linux/stedgeai)}"
OBJCOPY="${OBJCOPY:-$(command -v arm-none-eabi-objcopy || ls /opt/st/stm32cubeide_*/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-objcopy | head -n1)}"

[ -f "$MODEL" ] || { echo "Modèle introuvable : $MODEL (lancer ml/train_cnn1d.py)"; exit 1; }

# --------------------------------------------------
# 1. Génération du code IA STM32N6 à partir du modèle INT8
# --------------------------------------------------
cd "$SCRIPT_DIR"
"$STEDGEAI" generate \
  --model "$MODEL" \
  --target stm32n6 \
  --st-neural-art default@user_neuralart_NUCLEO-N657X0-Q.json \
  --input-data-type int8 \
  --output-data-type int8 \
  --output "$OUT_DIR" \
  --workspace "$WS_DIR"

# --------------------------------------------------
# 2. Copie des sources générées dans le firmware
#    (.c -> Core/Src, .h -> Core/Inc, cf. README §8)
# --------------------------------------------------
cp -f "$OUT_DIR/network.c"       "$FW_DIR/Core/Src/"
cp -f "$OUT_DIR/stai_network.c"  "$FW_DIR/Core/Src/"
cp -f "$OUT_DIR/stai_network.h"  "$FW_DIR/Core/Inc/"
# Selon la version de STEdgeAI / les options (epoch controller), l'en-tête
# généré est network.h ou network_ecblobs.h : on copie ceux qui existent.
for h in network.h network_ecblobs.h; do
  if [ -f "$OUT_DIR/$h" ]; then cp -f "$OUT_DIR/$h" "$FW_DIR/Core/Inc/"; fi
done

# --------------------------------------------------
# 3. Données binaires du réseau (poids) -> HEX à 0x70380000
# --------------------------------------------------
cp -f "$OUT_DIR/network_atonbuf.xSPI2.raw" "$SCRIPT_DIR/network_data.xSPI2.bin"

"$OBJCOPY" \
  -I binary \
  "$SCRIPT_DIR/network_data.xSPI2.bin" \
  --change-addresses "$WEIGHTS_ADDR" \
  -O ihex \
  "$SCRIPT_DIR/network_data.hex"

echo "Compilation terminée."
echo "  Sources copiées dans : $FW_DIR/Core/{Src,Inc}"
echo "  Poids à programmer   : $SCRIPT_DIR/network_data.hex (@ $WEIGHTS_ADDR)"
