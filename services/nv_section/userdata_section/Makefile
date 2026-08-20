
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

all_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
all_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
all_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))

filtout_c :=
filtout_cpp :=
filtout_s :=

ifeq ($(CHIP_ROLE_CP),1)
filtout_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*bixby_model_file.c))
endif

ifneq ($(BISTO_ENABLE),1)
filtout_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*gsound.c))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*gsound.cpp))
endif

ifneq ($(AI_OTA), 1)
filtout_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*ota.c))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*ota.cpp))
endif

ifneq ($(PROMPT_IN_FLASH),1)
filtout_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*prompt.c))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*prompt.cpp))
filtout_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*prompt.S))
else
ifneq ($(PROMPT_EMBEDED),1)
filtout_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*prompt.S))
endif
endif

ifneq ($(COMBO_CUSBIN_IN_FLASH),1)
filtout_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*combo.c))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*combo.cpp))
endif

obj_c := $(filter-out $(filtout_c),$(all_c))
obj_cpp := $(filter-out $(filtout_cpp),$(all_cpp))
obj_s := $(filter-out $(filtout_s),$(all_s))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
    -I$(obj)/../../nv_section/userdata_section \
    -I$(obj)/../../nv_section/include \
    -I$(obj)/../platform/cmsis/inc \
    -Iutils/crc \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iutils/hexdump \
    -Iapps/key \
    -Iservices/bt_app \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iservices/nv_section/customparam_section \
    -Iservices/nv_section/factory_section \
    -Iutils/heap \
    -Iservices/norflash_api \
    -Iservices/nv_setion/userdata_section \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only \
    -Iservices/ai_voice/protocol/gva/gsound_hotword \
    -Iplatform/drivers/norflash \
    -Iplatform/hal \
    -Iplatform/cmsis/inc \
    -Iservices/osif/ \
    -Iservices/ota/ai_ota \
    -Iutils/cqueue \
    -Iservices/nv_section \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iutils/aes_cmac \
    -Iservices/audio_manager/inc

ifeq ($(FLASH_SUSPEND),1)
ccflags-y += -DFLASH_SUSPEND
endif

export NV_RECORD_FLUSH_EXECUTION_INTERVAL_MS ?= 1200000
ccflags-y += -DNV_RECORD_FLUSH_EXECUTION_INTERVAL_MS=$(NV_RECORD_FLUSH_EXECUTION_INTERVAL_MS)

export NV_RECORD_ASYNC_FLUSH_CONFIRM_TIME_MS ?= 5000
ccflags-y += -DNV_RECORD_ASYNC_FLUSH_CONFIRM_TIME_MS=$(NV_RECORD_ASYNC_FLUSH_CONFIRM_TIME_MS)

# bit0-3:multipoint support; bit4-7:leaudio support

ifeq ($(BLE_AUDIO_ENABLED),1)
export NV_DEFAULT_EVN_LEA_ENABLED ?= 0x10
else
export NV_DEFAULT_EVN_LEA_ENABLED ?= 0
endif

ifeq ($(BT_DEVICE_NUM),3)
export NV_DEFAULT_EVN_MULTIPOINT_MODE := 2
else
export NV_DEFAULT_EVN_MULTIPOINT_MODE := BT_DEVICE_NUM
endif

KBUILD_CPPFLAGS += -DNV_DEFAULT_EVN_TWS_CONN_MODE=$(shell echo $$(($(NV_DEFAULT_EVN_MULTIPOINT_MODE) + $(NV_DEFAULT_EVN_LEA_ENABLED))))

NVREC_BTDEVICE_RESERVED_SIZE ?= 0
KBUILD_CPPFLAGS += -DNVREC_BTDEVICE_RESERVED_SIZE=$(NVREC_BTDEVICE_RESERVED_SIZE)

ifeq ($(NORFLASH_API_FLUSH_IN_SLEEP_HOOK),1)
ccflags-y += -DNORFLASH_API_FLUSH_IN_SLEEP_HOOK
endif

ifeq ($(TX_IQ_CAL),1)
subdir-ccflags-y += -DTX_IQ_CAL
endif

ifeq ($(BLE_AUDIO_ENABLED),1)
ccflags-y += \
    -Iservices/audio_manager
endif

ifeq ($(PROMPT_IN_FLASH),1)
AFLAGS_prompt.o += -Wa,-Iconfig/_default_cfg_src_/res/prompt_package
endif

ifeq ($(FINDMY_ENABLE),1)
ccflags-y += \
    -Ithirdparty/ios-find-my/inc \
    -Iutils/kfifo
endif

ifeq ($(BLE_RAP_SERVER_ENABLED),1)
CFLAGS_nvrecord_extension.o += -DBLE_RAP_SERVER_ENABLED
endif
