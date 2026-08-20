cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/ai_voice/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/ai_voice/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/ai_voice/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/common/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/common/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/common/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

ifneq ($(PREVIEW_LERA),1)
ifeq ($(BLE_CS_ENABLED),1)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/lera/ble_ranging_log.c))
ifeq ($(BLE_RAP_CLIENT_ENABLED),1)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/lera/channel_sounding.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/lera/ble_ra_cal.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/lera/ble_ranging.c))
else ifeq ($(BLE_RAP_SERVER_ENABLED),1)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/lera/ble_ranging.c))
endif
endif
endif

obj-y := $(obj_c:.c=.o) $(obj_cpp:.cpp=.o)

ccflags-y += -DBLUETOOTH_BLE_IMPL

ifeq ($(IS_BLE_AUDIO_DEBUG_INFO_COLLECTOR_ENABLED),1)
obj-y += ../../../../../services/app_debug_info_system/
endif

obj-y += ../../../../../utils/retention_ram/

subdir-ccflags-y += -DMODULE=APP_BLE

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/voicepath/$(VOICE_DATAPATH_TYPE) \
    -Iservices/audio_process \
    -Iapps/audioplayers/a2dp_decoder \
    -I$(LEA_PLAYER_PATH)/inc \
    -Iservices/fs/fat \
    -Iservices/fs/sd \
    -Iservices/fs/fat/ChaN \
    -Iservices/overlay \
    -Iservices/nvrecord \
    -Iservices/resources \
    -Iservices/voicepath/ \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/retention_ram \
    -Iservices/audioflinger \
    -Iutils/lockcqueue \
    -Iutils/heap \
    -Iutils/hsm \
    -Iutils/crc \
    -Iutils/hwtimer_list \
    -Iutils/aes_cmac \
    -Iutils/ \
    -Iapps/battery \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/bt_sync \
    -Iapps/audioplayers \
    -Iapps/earbuds/conn \
    -Iapps/factory \
    -Iservices/audio_dump/include \
    -Iservices/bridge/ \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Imultimedia/inc/speech/inc \
    -Iservices/audio_bt \
    -Iservices/bt_sync \
    -Iservices/voicepath/gsound/gsound_custom/inc \
    -Iservices/voicepath/gsound/gsound_custom/src \
    -Iservices/voicepath/gsound/gsound_target_api_read_only \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/transport \
    -Iservices/app_ai/inc \
    -Iservices/app_custom \
    -Iservices/app_custom/ble_custom \
    $(SMF_DEFINES) \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/voicepath/gsound/gsound_target \
    -Ithirdparty/tile \
    -Ithirdparty/tile/tile_target \
    -Ithirdparty/tile/tile_common/tile_assert \
    -Ithirdparty/tile/tile_common/tile_features \
    -Ithirdparty/tile/tile_common/tile_gatt_db \
    -Ithirdparty/tile/tile_common/tile_player \
    -Ithirdparty/tile/tile_common/tile_service \
    -Ithirdparty/tile/tile_common/tile_storage \
    -Iservices/ota\
    -Iservices/audio_manager/inc \
    -Iutils/list \
    -Iservices/app_debug_info_system/inc \
    -Iutils/encrypt \
    -Iapps/anc/inc \
    -Iservices/gfps/inc \
    -Imesh/adapter \
    -Imesh/system \
    -Imesh/stack \
    -Iplatform/drivers/ana/$(CHIP) \
    $(CMSIS_DSP_INCLUDE) \
    -Iinclude/cmsis_dsp \
    -Iservices/nv_section/factory_section \
    -Iservices/chsd

ifeq ($(CONFIG_BT_MESH_USES_EXTERNAL_PSA),1)
ccflags-y += -Iutils/mbedtls/include \
    -Iutils/mbedtls/include/mbedtls \
    -Iutils/mbedtls/include/psa \
    -Iutils/mbedtls/library
else
ccflags-y += -Imesh/system/mbedtls/include \
    -Imesh/system/mbedtls/include/mbedtls \
    -Imesh/system/mbedtls/include/psa \
    -Imesh/system/mbedtls/library
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -D__AUDIO_RESAMPLE__
endif
ifeq ($(SW_PLAYBACK_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -DSW_PLAYBACK_RESAMPLE
endif
ifeq ($(SW_CAPTURE_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -DSW_CAPTURE_RESAMPLE
endif
ifeq ($(BES_OTA_BASIC),1)
ifeq ($(IBRT_OTA),1)
ccflags-y += -Iservices/ibrt_ota/inc
else
ccflags-y += -Iservices/ota
endif
endif

ifeq ($(BES_OTA),1)
ccflags-y += -Iservices/ota/bes_ota/inc
endif

ifeq ($(BISTO_ENABLE),1)
ccflags-y += \
    -I$(BLE_APP_DIR_PATH)/app_gfps
endif

ifeq ($(BLE_AUDIO_ENABLED),1)
ccflags-y += \
    -Iservices/audio_manager
endif

ifeq ($(BLE_RAP_CLIENT_ENABLED),1)
ccflags-y += -I$(BT_VND_DIR_PATH)/inc
ccflags-y += -DBLE_RAP_CLIENT_ENABLED
endif

ifeq ($(BLE_RAP_SERVER_ENABLED),1)
ccflags-y += -DBLE_RAP_SERVER_ENABLED
endif

