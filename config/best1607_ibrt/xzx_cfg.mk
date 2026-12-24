# XZX project config (non-BES modifications).
# Included at the top of config/common.mk when the build command passes
# XZX_CFG=config/best1607_ibrt/xzx_cfg.mk (see tools/cust/build_1607_cmd_16.sh, all build stages).
# Read after config/<T>/target.mk and before the rest of config/common.mk.

# Switch for all non-BES modifications (make: ifeq ($(XZX_CODE),1), C: #ifdef XZX_CODE).
# Build with XZX_CODE=0 to get the original BES behavior.
export XZX_CODE ?= 1

ifeq ($(XZX_CODE),1)
KBUILD_CPPFLAGS += -DXZX_CODE

# Limit the app image to [OTA_CODE_OFFSET, NEW_IMAGE_FLASH_OFFSET), so an oversized image fails at
# link time ("flash code size too large") instead of overlapping the OTA download area.
# Only for OTA builds without FLASH_REMAP / USE_MULTI_FLASH: BES has its own checks for remap, and
# multi-flash stores the new image in another flash.
# Keep these deferred (= / ?=, never :=): NEW_IMAGE_FLASH_OFFSET is only computed later, in the OTA
# block of config/common.mk, and common.mk expands FLASH_IMAGE_SIZE after that block.
XZX_FLASH_IMAGE_SIZE = $(if $(filter 1,$(OTA_ENABLE)),$(if $(filter 1,$(FLASH_REMAP) $(USE_MULTI_FLASH)),,$(if $(NEW_IMAGE_FLASH_OFFSET),$(NEW_IMAGE_FLASH_OFFSET)-$(OTA_CODE_OFFSET))))
FLASH_IMAGE_SIZE ?= $(XZX_FLASH_IMAGE_SIZE)

# A2DP audio process chain (services/audio_process/audio_process.c). It runs only in the main
# image (M55 core 0, bt_a2dp_player_more_data -> audio_process_run), so cp_subsys stages are
# left alone. Chain, after the decoder on M55 core 1:
#   SW gain (volume, AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC) -> bass enhancer -> stereo-to-mono fold
#   -> dynamic boost -> dynamic EQ -> SW IIR EQ -> DRC -> limiter -> mono-to-stereo
#   -> DAC: HW DAC IIR EQ (+ dynamic boost EQ) -> SPK
# Set with := (target.mk already has ?= 0); a command-line value still wins.
ifeq ($(T),best1607_ibrt)
HW_DAC_IIR_EQ_PROCESS := 1
SW_IIR_EQ_PROCESS := 1
AUDIO_DRC := 1
AUDIO_DYNAMIC_BOOST := 1
AUDIO_BASS_ENHANCER := 1
AUDIO_DYNAMIC_EQ := 1
# Limiter on: last SW stage, catches peaks after the bass enhancer / boosts / DRC.
# common.mk also forces it with AUDIO_BASS_ENHANCER; set here so it stays on without it.
AUDIO_LIMITER := 1

# Default A2DP volume: max (level 16 = 0 dB in codec_dac_vol[], applied by the SW gain).
# target.mk already asks for 16 but does not export it, so platform/hal/Makefile (sub-make) fell
# back to its own default of 10 (-18 dB). Used for newly paired phones only: a paired phone keeps
# the volume in its NV record, and the phone can still change it with AVRCP absolute volume.
export AUDIO_OUTPUT_VOLUME_DEFAULT := 16
# HFP shares that default in BES code. Keep calls at the level used so far.
KBUILD_CPPFLAGS += -DXZX_HFP_VOLUME_DEFAULT=10

# UART EQ tuning (platform/hal/hal_cmd.c, apps/cmd/app_cmd.cpp). The two variables count
# differently: DEBUG_PORT 1 = UART0, 2 = UART1; PC_CMD_UART_ID 0 = UART0, 1 = UART1.
# They must not select the same UART.
#   log:    UART1, RX P1_6 / TX P1_7
#   tuning: UART0, RX P2_2 / TX P2_3, 115200 8N1
# For mass production build with XZX_EQ_TUNING=0: log goes back to UART0, tuning is not built in.
XZX_EQ_TUNING ?= 1
ifeq ($(XZX_EQ_TUNING),1)
DEBUG_PORT := 2
export PC_CMD_UART_ID := 0
endif
endif
endif
