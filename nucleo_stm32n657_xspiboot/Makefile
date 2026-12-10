##############################################################################
# Smart sensor application - STM32N657 / NUCLEO-STM32N657X0-Q
#
# Simplified version of the STEdgeAI 4.0 NPU_Validation armgcc Makefile:
#   - no NPU / ATON / validation / USB sources or libraries
#   - no board BSP (N6-DK / N6-Nucleo)
#   - toolchain: arm-none-eabi-gcc 14.3 bundled with CubeIDE
#
# Usage:
#   make            # app (build/Project.elf + .hex + .bin) + FSBL + NOR images
#   make release    # same without debug info (-g0)
#   make clean      # remove the build directory
#
# NOR layout (see tools/mk_nor_image.py and README.md):
#   0x000000     FSBL image      -> build/fsbl_nor.bin
#   0x00100000   app section     -> [u32 LE size][Project.bin] (assembled in nor_image.bin)
#   0x00380000   NPU weights     -> programmed separately, never part of a target
#
# Override the toolchain location if needed:
#   make GCC_PATH=/path/to/arm-none-eabi/bin
##############################################################################

ifeq ($(OS),Windows_NT)
GCC_PATH ?= C:/ST/STM32CubeIDE_2.1.1/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740/tools/bin
PYTHON ?= python
else
# Linux : toolchain de STM32CubeIDE (/opt/st/stm32cubeide_*), sinon celle du PATH
GCC_PATH ?= $(patsubst %/arm-none-eabi-gcc,%,$(firstword $(wildcard /opt/st/stm32cubeide_*/plugins/*gnu-tools-for-stm32*/tools/bin/arm-none-eabi-gcc)))
PYTHON ?= python3
endif

######################################
# target
######################################
TARGET = Project
BUILD_DIR = build

######################################
# optimization
######################################
OPT = -Os
ifeq ($(BUILD_TYPE),release)
OPT += -g0
else
OPT += -g3
endif

######################################
# paths
######################################
CMSIS_PATH = Drivers/CMSIS
N6_DRIVER_PATH = Drivers/STM32N6xx_HAL_Driver

######################################
# sources
######################################
# App sources (C)
APP_SOURCES += Core/Src/main.c
APP_SOURCES += Core/Src/board.c
APP_SOURCES += Core/Src/fxls8974.c
APP_SOURCES += Core/Src/wiring_probe.c
APP_SOURCES += Core/Src/sensor_app.c
APP_SOURCES += Core/Src/preprocess.c
APP_SOURCES += Core/Src/timer.c
APP_SOURCES += Core/Src/retarget.c
APP_SOURCES += Core/Src/stm32n6xx_it.c
APP_SOURCES += Core/Src/system_clock_config.c
APP_SOURCES += Core/Src/system_stm32n6xx_fsbl.c
APP_SOURCES += Core/Src/model/stai_model.c

# Réseau généré par STEdgeAI (copié par deployment/compilation.sh)
APP_SOURCES += Core/Src/network.c
APP_SOURCES += Core/Src/stai_network.c

# Runtime NPU Neural-ART (copié depuis STEdgeAI 3.0 Middlewares/ST/AI)
AI_PATH = Middlewares/ST/AI
ATON_RT_PATH = $(AI_PATH)/Npu/ll_aton
APP_SOURCES += $(ATON_RT_PATH)/ll_aton.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_cipher.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_dbgtrc.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_debug.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_lib.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_lib_sw_operators.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_rt_main.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_runtime.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_stai_internal.c
APP_SOURCES += $(ATON_RT_PATH)/ll_aton_util.c
APP_SOURCES += $(ATON_RT_PATH)/ll_sw_float.c
APP_SOURCES += $(ATON_RT_PATH)/ll_sw_integer.c
APP_SOURCES += $(ATON_RT_PATH)/ecloader.c
APP_SOURCES += Core/Src/model/npu_cache_hal.c   # enrobe npu_cache.c (ordre des includes HAL)
APP_SOURCES += $(AI_PATH)/Npu/Devices/STM32N6xx/mcu_cache.c

# Init matérielle pour le NPU : NOR XSPI2 memory-mapped, horloge NPU, droits RIF
APP_SOURCES += Core/Src/hw_init.c
BSP_PATH = Drivers/BSP
APP_SOURCES += $(BSP_PATH)/STM32N6xx_Nucleo/stm32n6xx_nucleo_xspi.c
APP_SOURCES += $(BSP_PATH)/Components/mx25um51245g/mx25um51245g.c

# Driver sources (C) - HAL modules enabled in Core/Inc/stm32n6xx_hal_conf.h
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_cortex.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_gpio.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_rcc.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_rcc_ex.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_dma.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_spi.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_uart.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_cacheaxi.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_pwr.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_pwr_ex.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_rif.c
DRIVER_SOURCES += $(N6_DRIVER_PATH)/Src/stm32n6xx_hal_xspi.c

# ASM sources
ASM_SOURCES += ./startup_stm32n657xx.s

######################################
# binaries
######################################
PREFIX = arm-none-eabi-
ifdef GCC_PATH
CC = $(GCC_PATH)/$(PREFIX)gcc
AS = $(GCC_PATH)/$(PREFIX)gcc -x assembler-with-cpp
CP = $(GCC_PATH)/$(PREFIX)objcopy
SZ = $(GCC_PATH)/$(PREFIX)size
else
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
endif
HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S

######################################
# CFLAGS
######################################
CPU = -mcpu=cortex-m55 -mcmse -mthumb
FPU = -mfpu=auto -mfloat-abi=hard

# mcu
MCU = $(CPU) $(FPU)

# others
CFLAGS_OTHERS = -std=c11

# C defines
C_DEFS += -DSTM32N657xx
C_DEFS += -DUSE_HAL_DRIVER
C_DEFS += -DUSER_VECT_TAB_ADDRESS
C_DEFS += -DVECT_TAB_SRAM
# Board HSE crystal = 24 MHz (ST board database for NUCLEO-N657X0-Q)
C_DEFS += -DHSE_VALUE=24000000UL

# C includes
C_INCLUDES += -I$(CMSIS_PATH)/Core/Include
C_INCLUDES += -I$(CMSIS_PATH)/Device/ST/STM32N6xx/Include
C_INCLUDES += -I$(N6_DRIVER_PATH)/Inc
C_INCLUDES += -ICore/Inc

# Runtime NPU Neural-ART (mêmes options que l'exemple ST NPU_Validation)
C_DEFS += -DLL_ATON_PLATFORM=LL_ATON_PLAT_STM32N6
C_DEFS += -DLL_ATON_OSAL=LL_ATON_OSAL_BARE_METAL
C_DEFS += -DLL_ATON_RT_MODE=LL_ATON_RT_ASYNC
C_DEFS += -DLL_ATON_SW_FALLBACK
C_DEFS += -DLL_ATON_DBG_BUFFER_INFO_EXCLUDED=1
C_INCLUDES += -I$(AI_PATH)/Inc
C_INCLUDES += -I$(ATON_RT_PATH)
C_INCLUDES += -I$(AI_PATH)/Npu/Devices/STM32N6xx
C_INCLUDES += -I$(BSP_PATH)/STM32N6xx_Nucleo
C_INCLUDES += -I$(BSP_PATH)/Components/mx25um51245g

ASFLAGS = $(MCU) $(OPT) -Wall -fdata-sections -ffunction-sections
CFLAGS = $(CFLAGS_OTHERS) $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections
# Generate dependency information.
# NOTE: -MF"$(@:%.o=%.d)" must NOT be used here: CFLAGS is expanded at eval
# time (parse) inside the $(define)/$(eval) rules, where $@ is empty, so the
# -MF argument collapses to nothing and ends up consuming the next word
# (the source file) on the real command line. -MMD alone writes the .d file
# next to the .o target, which is what the -include glob expects.
CFLAGS += -MMD -MP

######################################
# link
######################################
LDSCRIPT = ./STM32N657xx.ld

# -lm : exp() in the model post-processing
# -lnosys : default syscall stubs (retarget.c provides _write for printf)
# NetworkRuntime : noyaux logiciels ST (couches exécutées sur le CPU, ex. Softmax)
LIBS = -lc -lm -lnosys -l:NetworkRuntime1100_CM55_GCC.a
LIBDIR = $(AI_PATH)/Lib/GCC/ARMCortexM55
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) -L$(LIBDIR) $(LIBS)
LDFLAGS += -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections
LDFLAGS += -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments

######################################
# FSBL (XSPI boot loader, bare-metal: no HAL, no newlib runtime)
######################################
# Le FSBL est lié et s'exécute en AXI SRAM2 à 0x34180400 (comme les FSBL
# d'exemple de ST). Son en-tête de boot (0x400 octets, checksum compris) est
# généré par l'outil officiel STM32_SigningTool_CLI (-hv 2.3 -align) ; la
# BootROM le copie à 0x34180000 et saute au Reset_Handler du FSBL.
ifeq ($(OS),Windows_NT)
SIGNING_TOOL ?= C:/Program Files/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_SigningTool_CLI.exe
else
SIGNING_TOOL ?= $(firstword $(wildcard /tools/ST/STM32CubeProgrammer/bin/STM32_SigningTool_CLI $(HOME)/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_SigningTool_CLI /opt/st/stm32cubeide_*/plugins/*cubeprogrammer*/tools/bin/STM32_SigningTool_CLI) STM32_SigningTool_CLI)
endif
FSBL_LDSCRIPT = ./FSBL/fsbl.ld
FSBL_CFLAGS = $(CFLAGS_OTHERS) $(MCU) -DSTM32N657xx -I$(CMSIS_PATH)/Core/Include -I$(CMSIS_PATH)/Device/ST/STM32N6xx/Include $(OPT) -Wall -fdata-sections -ffunction-sections
FSBL_LDFLAGS = $(MCU) -specs=nano.specs -T$(FSBL_LDSCRIPT) -lc -lm -lnosys
FSBL_LDFLAGS += -Wl,-Map=$(BUILD_DIR)/fsbl/$(TARGET)_fsbl.map,--cref -Wl,--gc-sections
FSBL_LDFLAGS += -Wl,--print-memory-usage -Wl,--no-warn-rwx-segments
FSBL_OBJ = $(BUILD_DIR)/fsbl/fsbl.o
FSBL_ASM_OBJ = $(BUILD_DIR)/fsbl/fsbl_startup.o
FSBL_BLOB_OBJ = $(BUILD_DIR)/fsbl/app_blob.o
FSBL_ELF = $(BUILD_DIR)/fsbl/$(TARGET)_fsbl.elf
FSBL_BIN = $(BUILD_DIR)/fsbl/$(TARGET)_fsbl.bin
NOR_IMAGE = $(BUILD_DIR)/nor_image.bin

######################################
# objects
######################################
APP_OBJ = $(addprefix $(BUILD_DIR)/app/,$(addsuffix .o,$(basename $(notdir $(APP_SOURCES)))))
DRIVER_OBJ = $(addprefix $(BUILD_DIR)/drivers/,$(addsuffix .o,$(basename $(notdir $(DRIVER_SOURCES)))))
ASM_OBJ = $(addprefix $(BUILD_DIR)/asm/,$(addsuffix .o,$(basename $(notdir $(ASM_SOURCES)))))
OBJECTS = $(APP_OBJ) $(DRIVER_OBJ) $(ASM_OBJ)

# NOTE (Windows) - WORKAROUND for the ST make 4.x batch-file writer bug:
# the temp .bat make writes for a recipe silently drops recipe lines
# (only the first line, or none at all, depending on the rule form).
# Verified working pattern (tests tmp_mini/MakefileT1..T8):
#   - rules generated with $(eval $(call ...)) : plain explicit rules
#     WITH prerequisites get their recipe dropped entirely
#   - exactly ONE recipe line, no leading '@', no cmd metacharacters
#     ('&' '|' '<' '>' or quotes)
#   - the .o subdirectory is created by a dedicated order-only target;
#     cmd's MKDIR creates intermediate dirs, no flags, backslashes only
define make_obj_c_rule
$1: $2 Makefile | $3
	$(CC) -c $(CFLAGS) $$< -o $$@
endef

define make_obj_asm_rule
$1: $2 Makefile | $3
	$(AS) -c $(ASFLAGS) $$< -o $$@
endef

define link_rule
$1: $2 Makefile | $3
	$(CC) $2 $(LDFLAGS) -o $1
endef

define cp_rule
$1: $2
	$(HEX) $2 $1
endef

define bin_rule
$1: $2
	$(BIN) $2 $1
endef

############################ Targets ##########################
.PHONY: clean release
# default action: build all
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin $(NOR_IMAGE)

release:
	$(MAKE) BUILD_TYPE=release all

# Numbers to be used as list indices below (up to 200 files per category)
NUMBERS := 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31 32 33 34 35 36 37 38 39 40 41 42 43 44 45 46 47 48 49 50 \
   51 52 53 54 55 56 57 58 59 60 61 62 63 64 65 66 67 68 69 70 71 72 73 74 75 76 77 78 79 80 81 82 83 84 85 86 87 88 89 90 91 92 93 94 95 96 97 98 99 100 \
   101 102 103 104 105 106 107 108 109 110 111 112 113 114 115 116 117 118 119 120 121 122 123 124 125 126 127 128 129 130 131 132 133 134 135 136 137 138 139 140 141 142 143 144 145 146 147 148 149 150 \
   151 152 153 154 155 156 157 158 159 160 161 162 163 164 165 166 167 168 169 170 171 172 173 174 175 176 177 178 179 180 181 182 183 184 185 186 187 188 189 190 191 192 193 194 195 196 197 198 199 200

# Generate index sequences for each source list
APP_IDX    := $(wordlist 1,$(words $(APP_SOURCES)),$(NUMBERS))
DRIVER_IDX := $(wordlist 1,$(words $(DRIVER_SOURCES)),$(NUMBERS))
ASM_IDX    := $(wordlist 1,$(words $(ASM_SOURCES)),$(NUMBERS))

# For each element of the list [1...length(sources)], create a rule
$(foreach i,$(APP_IDX),$(eval $(call make_obj_c_rule,$(word $(i),$(APP_OBJ)),$(word $(i),$(APP_SOURCES)),$(BUILD_DIR)/app)))
$(foreach i,$(DRIVER_IDX),$(eval $(call make_obj_c_rule,$(word $(i),$(DRIVER_OBJ)),$(word $(i),$(DRIVER_SOURCES)),$(BUILD_DIR)/drivers)))
$(foreach i,$(ASM_IDX),$(eval $(call make_obj_asm_rule,$(word $(i),$(ASM_OBJ)),$(word $(i),$(ASM_SOURCES)),$(BUILD_DIR)/asm)))

$(eval $(call link_rule,$(BUILD_DIR)/$(TARGET).elf,$(OBJECTS),$(BUILD_DIR)))
$(eval $(call cp_rule,$(BUILD_DIR)/$(TARGET).hex,$(BUILD_DIR)/$(TARGET).elf))
$(eval $(call bin_rule,$(BUILD_DIR)/$(TARGET).bin,$(BUILD_DIR)/$(TARGET).elf))

# FSBL build chain. Plain rules respecting the ST make 4.x batch-writer
# constraints: exactly ONE recipe line, no leading '@', no cmd metacharacters
# (same note as the $(eval) rules above), subdir via order-only target.
$(FSBL_OBJ): FSBL/fsbl.c FSBL/fsbl.ld | $(BUILD_DIR)/fsbl
	$(CC) -c $(FSBL_CFLAGS) $< -o $@
$(FSBL_ASM_OBJ): FSBL/fsbl_startup.s FSBL/fsbl.ld | $(BUILD_DIR)/fsbl
	$(AS) -c $(ASFLAGS) $< -o $@
$(FSBL_BLOB_OBJ): FSBL/app_blob.s $(BUILD_DIR)/$(TARGET).bin | $(BUILD_DIR)/fsbl
	$(AS) -c $(ASFLAGS) -I$(BUILD_DIR) $< -o $@
$(FSBL_ELF): $(FSBL_OBJ) $(FSBL_ASM_OBJ) $(FSBL_BLOB_OBJ) Makefile | $(BUILD_DIR)/fsbl
	$(CC) $(FSBL_OBJ) $(FSBL_ASM_OBJ) $(FSBL_BLOB_OBJ) $(FSBL_LDFLAGS) -o $@
$(FSBL_BIN): $(FSBL_ELF)
	$(BIN) $< $@
# nor_image.bin = en-tête ST + FSBL + app incluse, à flasher à 0x70000000.
$(NOR_IMAGE): $(FSBL_BIN)
	"$(SIGNING_TOOL)" -bin $< -nk -of 0x80000000 -t fsbl -hv 2.3 -align -s -o $@

ifeq ($(OS),Windows_NT)
MKDIR_SUB = mkdir $(subst /,\,$1)
RM_BUILD = rmdir /s /q $(BUILD_DIR)
else
MKDIR_SUB = mkdir -p $1
RM_BUILD = rm -rf $(BUILD_DIR)
endif

$(BUILD_DIR):
	mkdir $@

$(BUILD_DIR)/app:
	$(call MKDIR_SUB,$@)

$(BUILD_DIR)/drivers:
	$(call MKDIR_SUB,$@)

$(BUILD_DIR)/asm:
	$(call MKDIR_SUB,$@)

$(BUILD_DIR)/fsbl:
	$(call MKDIR_SUB,$@)

######################################
# clean up
######################################
clean:
	-$(RM_BUILD)

######################################
# dependencies
######################################
# Recursive wildcard (ST helper): returns all files matching a pattern
rwildcard=$(foreach d,$(wildcard $(1:=/*)),$(call rwildcard,$d,$2) $(filter $(subst *,%,$2),$d))
-include $(call rwildcard,$(BUILD_DIR),*.d)
