cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(IBRT_UI),1)
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)conn/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)conn/*c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)conn/*.cpp))
endif

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ibrt/src/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ibrt/src/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ibrt/src/*.cpp))
obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/osif \
    -Iservices/nv_section/factory_section \
    -Iservices/app_ai/inc \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/sensor_hub \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iservices/audioflinger \
    -Iutils/lockcqueue \
    -Iutils/list \
    -Iapps \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/audioplayers \
    -Iapps/earbuds/app_ibrt/inc \
    -Iapps/audioplayers/a2dp_decoder \
    -Iapps/factory \
    -Iapps/fs \
    -Iservices/nv_section/log_section \
    -Iservices/audio_bt/ \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/voicepath \
    -Iservices/ai_voice/protocol/gma/gma_manager \
    -Iservices/ai_voice/protocol/gma/gma_crypto \
    -Iservices/ai_voice/protocol/dual_mic_recording/voice_manager \
    -Iservices/ai_voice/protocol/bixbyvoice \
    -Iservices/ai_voice/protocol/bixbyvoice/bixbyvoice_manager \
    -Iservices/ai_voice/protocol/dual_mic_recording/voice_manager \
    -Iservices/ai_voice/codec/compression \
    -Iservices/ai_voice/codec/opus121/include \
    -Iservices/norflash_api \
    -Iservices/bt_app \
    -Iservices/audio_manager/inc \
    -Iservices/audio_manager/test \
    -Iservices/audio_process \
    -Iservices/bt_sync \
    -Iutils/hsm \
    -Iapps/earbuds/conn

ifeq ($(BLE_AUDIO_ENABLED),1)
subdir-ccflags-y += \
    -Iservices/log_manager
endif

ifeq ($(BES_OTA),1)
subdir-ccflags-y += \
    -Iservices/ota/bes_ota/inc
endif

ifeq ($(A2DP_AUDIO_STEREO_MIX_CTRL),1)
CFLAGS_app_ibrt_customif_ui.o += -DA2DP_AUDIO_STEREO_MIX_CTRL
endif

ifeq ($(SPA_AUDIO_ENABLE),1)
subdir-ccflags-y += -Ithirdparty/userapi/spa_dummy_app/inc
endif

ifeq ($(GFPS_ENABLE),1)
subdir-ccflags-y += \
    -Iservices/gfps/inc
endif

ifeq ($(AI_VOICE),1)
subdir-ccflags-y += \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/transport
ifeq ($(BISTO_ENABLE),1)
subdir-ccflags-y += \
    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only
endif
endif

GPIO_WAKEUP_ENABLE ?= 0
ifeq ($(GPIO_WAKEUP_ENABLE),1)
subdir-ccflags-y += -DGPIO_WAKEUP_ENABLE
endif

ifeq ($(FINDMY_ENABLE),1)
subdir-ccflags-y += \
    -Ithirdparty/ios-find-my/inc \
    -Iutils/kfifo
endif
