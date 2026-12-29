# XZX project config (non-BES modifications).
# Included at the top of config/common.mk when the build command passes
# XZX_CFG=config/best1607_ibrt/xzx_cfg.mk (see tools/cust/build_1607_cmd_16.sh, all build stages).
# Read after config/<T>/target.mk and before the rest of config/common.mk.

# Switch for all non-BES modifications (make: ifeq ($(XZX_CODE),1), C: #ifdef XZX_CODE).
# Build with XZX_CODE=0 to get the original BES behavior.
export XZX_CODE ?= 1

ifeq ($(XZX_CODE),1)
KBUILD_CPPFLAGS += -DXZX_CODE

# Headers included by BES files: user_code/board/xzx_side.h, user_code/ble_adv/xzx_ble_adv.h,
# user_code/case_comm/xzx_case_comm.h, and user_code/spp_factory/xzx_hook.h
# (its hooks are empty unless XZX_SPP_FACTORY).
KBUILD_CPPFLAGS += -Iuser_code/board -Iuser_code/ble_adv -Iuser_code/case_comm -Iuser_code/spp_factory

# New flash sections at the front of the tail area, so every BES section keeps its address
# (scripts/link/tail_section.lds.S, passed by LDS_SECTION_FLAGS in config/common.mk):
#   0x7F7000 xzx_user_data     4K main + 4K backup (the size is one copy)
#   0x7F9000 xzx_factory_data  4K
# All build stages need the same values.
XZX_USER_DATA_SECTION_SIZE ?= 0x1000
XZX_FACTORY_DATA_SECTION_SIZE ?= 0x1000

# Limit the app image to [OTA_CODE_OFFSET, NEW_IMAGE_FLASH_OFFSET), so an oversized image fails at
# link time ("flash code size too large") instead of overlapping the OTA download area.
# Only for OTA builds without FLASH_REMAP / USE_MULTI_FLASH: BES has its own checks for remap, and
# multi-flash stores the new image in another flash.
# Keep these deferred (= / ?=, never :=): NEW_IMAGE_FLASH_OFFSET is only computed later, in the OTA
# block of config/common.mk, and common.mk expands FLASH_IMAGE_SIZE after that block.
XZX_FLASH_IMAGE_SIZE = $(if $(filter 1,$(OTA_ENABLE)),$(if $(filter 1,$(FLASH_REMAP) $(USE_MULTI_FLASH)),,$(if $(NEW_IMAGE_FLASH_OFFSET),$(NEW_IMAGE_FLASH_OFFSET)-$(OTA_CODE_OFFSET))))
FLASH_IMAGE_SIZE ?= $(XZX_FLASH_IMAGE_SIZE)

# ota_copy bootloader log: same baud rate as the main image (BES: 1152000). The single wire download
# UART has its own DOWNLOAD_UART_BAUD_RATE.
ifeq ($(T),prod_test/ota_copy)
export TRACE_BAUD_RATE := 3000000
endif

# A2DP audio process chain (services/audio_process/audio_process.c). It runs only in the main
# image (M55 core 0, bt_a2dp_player_more_data -> audio_process_run), so cp_subsys stages are
# left alone. Chain, after the decoder on M55 core 1:
#   SW gain (volume, AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC) -> bass enhancer -> stereo-to-mono fold
#   -> dynamic boost -> dynamic EQ -> SW IIR EQ -> DRC -> limiter -> mono-to-stereo
#   -> DAC: HW DAC IIR EQ (+ dynamic boost EQ) -> SPK
# Set with := (target.mk already has ?= 0); a command-line value still wins.
ifeq ($(T),best1607_ibrt)
# TW24 code. user_code/board (left / right by GPIO34) and user_code/ble_adv (BLE advertising for
# OTA over TOTA v2) are always built.
core-y += user_code/

# Debug only: force the side for a board without the GPIO34 strap. Empty = GPIO34 (mass production).
# XZX_FORCE_SIDE=left or right, one build per earbud. See user_code/board/xzx_side.c.
export XZX_FORCE_SIDE ?=
ifneq ($(filter-out left right,$(XZX_FORCE_SIDE)),)
$(error XZX_FORCE_SIDE must be left, right or empty, not "$(XZX_FORCE_SIDE)")
endif

# Factory test over SPP (docs/tw24/tw24_spp.md), XZX_SPP_FACTORY=0 leaves it out
export XZX_SPP_FACTORY ?= 1
ifeq ($(XZX_SPP_FACTORY),1)
KBUILD_CPPFLAGS += -DXZX_SPP_FACTORY
endif

# Charging case communication (user_code/case_comm), 115200 8N1.
# XZX_CASE_COMM=0 leaves it out. It uses the UART_COM pin (one wire, half duplex) of the PMU,
# connected inside the package to UART3 on P7_2 / P7_3 (2720Y / 2720HP, PMU best1813, as on TW24).
# A 2720W (PMU best1806p) needs UARTCOM_ITN_IOMUX_INDEX=50 and port 4 (UART4, P5_0 / P5_1) instead.
# single_wire_upgrade=1 of the build script sets SINGLE_WIRE_UART_PMU too, for ota_copy as well. Only
# then the bootloader can do a single line download (factory test 31), hence the separate macro.
ifeq ($(SINGLE_WIRE_UART_PMU),1)
KBUILD_CPPFLAGS += -DXZX_SINGLE_LINE_DLD
endif
export XZX_CASE_COMM ?= 1
ifeq ($(XZX_CASE_COMM),1)
KBUILD_CPPFLAGS += -DXZX_CASE_COMM
SINGLE_WIRE_UART_PMU := 1
export SINGLE_WIRE_UART_PORT := 3
endif

# Test switch: 1 = BLE advertising uses the public address (the BT address) instead of an RPA
export XZX_BLE_ADV_PUBLIC ?= 0

# Discoverable after power on, see app_ibrt_init() in apps/main/apps.cpp
export POWER_ON_ENTER_BOTH_SCAN_MODE := 1

# TW24 only wires HP_LP / HP_LN: calibrate the left DAC only
export AUDIO_OUTPUT_DC_CALIB_DUAL_CHAN := 0

HW_DAC_IIR_EQ_PROCESS := 1
SW_IIR_EQ_PROCESS := 1
AUDIO_DRC := 1
AUDIO_DYNAMIC_BOOST := 1
AUDIO_BASS_ENHANCER := 1
AUDIO_DYNAMIC_EQ := 1
# Limiter on: last SW stage, catches peaks after the bass enhancer / boosts / DRC.
# common.mk also forces it with AUDIO_BASS_ENHANCER; set here so it stays on without it.
AUDIO_LIMITER := 1

# A2DP channel: L+R mix while TWS is disconnected, the channel of the physical side (GPIO34) while it
# is connected. Switched during playback with a one frame fade (a2dp_audio_stereo_set_mix(), called
# from tws_link_state_changed_handler() in app_earbuds.cpp). The variable only reaches a2dp_decoder.o,
# so the macro is also defined here for app_earbuds.cpp.
export A2DP_AUDIO_STEREO_MIX_CTRL := 1
KBUILD_CPPFLAGS += -DA2DP_AUDIO_STEREO_MIX_CTRL

# Log UART (UART0, or UART1 with XZX_EQ_TUNING=1). BES: 32*1024 / 1152000.
# TRACE_BUF_SIZE must stay below 64K (uint16_t wptr / rptr in hal_trace.c). 3M is the highest rate
# with the default UART clock divider (24M crystal x 2 / 16).
export TRACE_BUF_SIZE := 50*1024
export TRACE_BAUD_RATE := 3000000

# UART EQ tuning (platform/hal/hal_cmd.c, apps/cmd/app_cmd.cpp). The two variables count
# differently: DEBUG_PORT 1 = UART0, 2 = UART1; PC_CMD_UART_ID 0 = UART0, 1 = UART1.
# They must not select the same UART.
#   log:    UART1, RX P1_6 / TX P1_7
#   tuning: UART0, RX P2_2 / TX P2_3, 115200 8N1
# For mass production build with XZX_EQ_TUNING=0: log goes back to UART0, tuning is not built in.
XZX_EQ_TUNING ?= 0
ifeq ($(XZX_EQ_TUNING),1)
DEBUG_PORT := 2
export PC_CMD_UART_ID := 0
endif
endif
endif
