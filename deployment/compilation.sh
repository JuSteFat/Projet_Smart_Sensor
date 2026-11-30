#!/bin/bash
set -e  # Arrête immédiatement le script si une commande échoue

# --------------------------------------------------
# Configuration
# --------------------------------------------------
NOM_DU_MODELE="$NOM_DU_MODELE"
PROJECT_DIR="NUCLEO-N657X0-Q"

# Chemin vers arm-none-eabi-objcopy sous Linux
# Si l'outil est déjà dans ton PATH, laisse simplement "arm-none-eabi-objcopy".
# Sinon, indique le chemin complet (ex: /opt/st/stm32cubeide_1.19.0/plugins/.../bin/arm-none-eabi-objcopy)
OBJCOPY="arm-none-eabi-objcopy"


# --------------------------------------------------
# 1. Generate STM32N6 AI code from the INT8 ONNX model
# --------------------------------------------------

stedgeai generate \
  --model "$NOM_DU_MODELE$_int8.onnx" \
  --target stm32n6 \
  --st-neural-art default@user_neuralart_NUCLEO-N657X0-Q.json \
  --input-data-type uint8


# --------------------------------------------------
# 2. Copy generated AI source files into the Nucleo project
# --------------------------------------------------

cp -f st_ai_output/network.c "$PROJECT_DIR/"
cp -f st_ai_output/network_ecblobs.h "$PROJECT_DIR/"
cp -f st_ai_output/stai_network.c "$PROJECT_DIR/"
cp -f st_ai_output/stai_network.h "$PROJECT_DIR/"


# --------------------------------------------------
# 3. Copy the generated network binary data
# --------------------------------------------------

cp -f st_ai_output/network_atonbuf.xSPI2.raw "$PROJECT_DIR/network_data.xSPI2.bin"


# --------------------------------------------------
# 4. Convert the binary network data to Intel HEX format
# --------------------------------------------------

"$OBJCOPY" \
  -I binary \
  "$PROJECT_DIR/network_data.xSPI2.bin" \
  --change-addresses 0x70380000 \
  -O ihex \
  "$PROJECT_DIR/network_data.hex"

echo "Compilation and file generation completed successfully."