cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#——————————————————————————————————————————————
# BIS SOURCE CONFIG
#——————————————————————————————————————————————
export BT_SVC_LEA_BC_SRC_INPUT_BT ?= 1
ifeq ($(BT_SVC_LEA_BC_SRC_INPUT_BT),1)
KBUILD_CPPFLAGS += -DBT_SVC_LEA_BC_SRC_INPUT_BT
endif

export BT_SVC_LEA_BC_SRC_INPUT_LINEIN ?= 1
ifeq ($(BT_SVC_LEA_BC_SRC_INPUT_LINEIN),1)
KBUILD_CPPFLAGS += -DBT_SVC_LEA_BC_SRC_INPUT_LINEIN
endif

export BT_SVC_LEA_BC_SRC_INPUT_SMF ?= 0
ifeq ($(BT_SVC_LEA_BC_SRC_INPUT_SMF),1)
KBUILD_CPPFLAGS += -DBT_SVC_LEA_BC_SRC_INPUT_SMF
endif

export BT_SVC_LEA_BC_SRC_INPUT_WIFI ?= 1
ifeq ($(BT_SVC_LEA_BC_SRC_INPUT_WIFI),1)
KBUILD_CPPFLAGS += -DBT_SVC_LEA_BC_SRC_INPUT_WIFI
endif

export BT_SVC_LEA_BC_SRC_INPUT_USB ?= 0
ifeq ($(BT_SVC_LEA_BC_SRC_INPUT_USB),1)
KBUILD_CPPFLAGS += -DBT_SVC_LEA_BC_SRC_INPUT_USB
endif

export BT_SVC_LEA_BC_SRC_PROMPT ?= 0
ifeq ($(BT_SVC_LEA_BC_SRC_PROMPT),1)
KBUILD_CPPFLAGS += -DBT_SVC_LEA_BC_SRC_PROMPT
endif

#——————————————————————————————————————————————
# *** CONFIG
#——————————————————————————————————————————————


#——————————————————————————————————————————————
# build source code
#——————————————————————————————————————————————
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_server/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_server/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_server/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_client/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_client/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_client/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_sink/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_sink/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_sink/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_source/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_source/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_source/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_assistant/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_assistant/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_assistant/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_delegator/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_delegator/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/broadcast_delegator/*.cpp))

export BLE_AUDIO_CENTRAL_APP_ENABLED ?= 0
ifeq ($(BLE_AUDIO_CENTRAL_APP_ENABLED),1)
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_client/ble_audio_central_app/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_client/ble_audio_central_app/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/unicast_client/ble_audio_central_app/*.cpp))
endif

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

#——————————————————————————————————————————————
# include header file patch
#——————————————————————————————————————————————
subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(SMF_DEFINES) \
    $(CODEC_DSP_INCLUDES) \
    -I./platform/drivers/bt \
    -I./services/nv_sectionervices/nv_section \
    -I./services/nv_section/factory_section \
    -I./services/multimedia/audio/process/filters/include \
    -I./services/audio_bt \
    -I./services/audio_process \
    -I./$(LEA_PLAYER_PATH)/inc \
    -I./services/gaf_cc_stream/inc \
    -I./services/audio_manager/inc \
    -I./services/audio_dump/include \
    -I./services/norflash_api \
    -I./multimedia/inc \
    -I./multimedia/inc/audio/process/filters/include \
    -I./bthost/host/src/service/ble_app/inc \
    -I./bthost/host/src/service/ble_app_new/inc \
    -I./bthost/host/src/service/ble_audio/aob_app/inc \
    -I./apps/app_test/ble_audio_test \
    -I./apps/audioplayers \
    -I./apps/key \
    -I./apps/bt_sync \
    -I./tests/besair_platform/bsp_tester/dac_eq_interface \
    -I./tests/anc_usb \
    -I./utils/cqueue \
    -I./utils/cfifo \
    -I./utils/hsm \
    -I./utils/list \
    -I./services/audio_manager/audio_policy/local_audio \
    -I./services/bt_sync \
    -I./utils/hwtimer_list \
    -I./platform/drivers/cp_accel \
    -I./services/audio_manager/audio_policy/local_audio \
    -I./multimedia/algorithm/inc/audio/process/filters/include

