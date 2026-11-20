obj-y :=

obj-y += src/
obj-y += audio_policy/local_audio/

ifeq ($(AUDIO_MANAGER_TEST_ENABLE), 1)
obj-y += test/
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    $(SMF_DEFINES) \
    -Iservices/audio_manager/inc \
    -Iservices/bt_app \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/fs/fat \
    -Iservices/fs/sd \
    -Iservices/fs/fat/ChaN \
    -Iservices/overlay \
    -Iservices/resources \
    -Iservices/nv_section/factory_section \
    -Iservices/nv_section/fpga_section \
    -Iservices/nv_section/log_section \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iutils/lockcqueue \
    -Iutils/hwtimer_list \
    -Iutils/crc \
    -Iutils/rom_utils \
    -Iutils/list \
    -Iservices/audioflinger \
    -Iservices/audio_dump/include \
    -Iservices/audio_bt/ \
    -Iservices/interconnection/green \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/protocol/gva/gsound_target \
    -Iservices/app_ai/inc \
    -Iservices/ota \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/audioplayers \
    -Iapps/audioplayers/a2dp_decoder \
    -Iapps/anc/inc \
    -Iapps/factory \
    -Iapps/battery \
    -Iapps/audio_manager \
    -Ithirdparty/audio_codec_lib/liblhdc-dec/inc \
    -Imultimedia/inc

ifeq ($(BT_USB_AUDIO_DUAL_MODE),1)
ccflags-y += \
    -Iapps/btusbaudio
endif

ifeq ($(AI_VOICE),1)
ccflags-y += \
    -Iservices/ai_voice/audio
endif
