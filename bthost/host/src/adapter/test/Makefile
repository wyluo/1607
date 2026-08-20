cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))


ifeq ($(UTILS_ESHELL_EN),1)
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bt_eshell_test.cpp))

ifeq ($(BLE_HOST_SUPPORT),1)
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ble_eshell_test.cpp))
endif

else
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_bt_cmd.cpp))

ifeq ($(BLE_HOST_SUPPORT),1)
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ble_test.cpp))
ifeq ($(BLE_ISO_ENABLED),1)
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_cis_iso_test.cpp))
endif
endif
endif

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

ccflags-y += -DBLUETOOTH_BLE_IMPL
subdir-ccflags-y += -UMODULE -DMODULE=TEST

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -I$(LEA_PLAYER_PATH)/inc \
    -Iservices/bt_app \
    -Iservices/fs/fat \
    -Iservices/fs/sd \
    -Iservices/fs/fat/ChaN \
    -Iservices/overlay \
    -Iservices/resources \
    -Iservices/bt_watch_service/inc \
    -Imultimedia/inc/audio/process/resample/include \
    -Iservices/nv_section/factory_section \
    -Iservices/nv_section/fpga_section \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iservices/app_custom \
    -Iservices/app_custom/ble_custom \
    -Iutils/heap \
    -Iservices/audioflinger \
    -Iservices/audio_dump/include \
    -Iutils/lockcqueue \
    -Iutils/cfifo \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/audioplayers \
    -Iapps/audioplayers/a2dp_decoder \
    -Iapps/anc/inc \
    -Iapps/factory \
    -Iservices/interconnection/green \
    -Iutils/hwtimer_list \
    -Ithirdparty/audio_codec_lib/liblhdc-dec/inc \
    -Iservices/nv_section/log_section \
    -Iservices/ai_voice/manager \
    -Iservices/app_ai/inc \
    -Iapps/battery/ \
    -Iutils/crc \
    -Iutils/rom_utils \
    -Iutils/eshell/include \
    $(SMF_DEFINES) \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/voicepath/gsound/gsound_target \
    -Iservices/ai_voice/protocol/gva/gsound_target \
    -Iservices/audio_manager/inc \
    -Iservices/audio_manager/audio_policy/local_audio \
    -Iservices/ota \
    -Iutils/list \
    -Iservices/aob_app/gaf_audio \
    -Iservices/aob_app/gaf_codec_off_bth \
    -Iservices/audio_bt \
    -Ibthost/host/src/pts \
    -Ibthost/host/src/stack/common \
    -Iapps/earbuds/conn

ifeq ($(BLE_CS_ENABLED),1)
ccflags-y += -DBLE_CS_ENABLED
endif

ifeq ($(BLE_RAP_CLIENT_ENABLED),1)
ccflags-y += -DBLE_RAP_CLIENT_ENABLED
endif

ifeq ($(BLE_RAP_SERVER_ENABLED),1)
ccflags-y += -DBLE_RAP_SERVER_ENABLED
endif

ifeq ($(CS_HEAP_DEBUG),1)
ccflags-y += -DCS_HEAP_DEBUG
endif
