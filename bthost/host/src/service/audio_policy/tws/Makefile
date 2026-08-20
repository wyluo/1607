cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(BT_SOURCE),1)
SOURCE_INCLUDES =  \
	-Iservices/app_bt_source/inc
else
SOURCE_INCLUDES =
endif

ccflags-y += -DBLUETOOTH_BT_IMPL

ccflags-y += \
	$(AAC_INCLUDES) \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	$(CMSIS_DSP_INCLUDE) \
	-Iinclude/cmsis_dsp \
	-Iservices/voice_dev \
	-Iservices/audio_bt \
	-Iservices/audio_dump/include \
	-Iservices/hw_dsp/inc \
	-Imultimedia/inc/speech/inc \
	-Iservices/bone_sensor \
	-Iservices/overlay \
	-Ithirdparty/tile/tile_common/tile_storage \
	-Iservices/resources \
	-Imultimedia/inc/rbcodec \
	-Imultimedia/inc/audio/process/resample/include \
	-Imultimedia/inc/audio/process/filters/include \
	-Imultimedia/inc/audio/process/drc/include \
	-Imultimedia/inc/audio/process/anc/include \
	-Imultimedia/inc/audio/process/sidetone/include\
	-Imultimedia/inc/audio/process/adj_mc/inc\
	-Iservices/nv_section/aud_section \
	-Iservices/nv_section/userdata_section \
	-Iservices/nv_section/factory_section \
	-Iservices/nv_section/include \
	-Iservices/ai_voice/protocol/gva/gsound_target \
	-Iservices/ai_voice/protocol/gva/gsound_custom/inc \
	-Iservices/ai_voice/protocol/gva/gsound_target_api_read_only \
	-Iplatform/drivers/uarthci \
	-Iplatform/drivers/ana \
	-Iplatform/cmsis \
	-Iplatform/drivers/bt \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iutils/crc \
	-Iutils/hsm \
	-Iservices/audioflinger \
	-Iutils/lockcqueue \
	-Iapps/bt_sync \
	-Iapps/anc/inc \
	-Iapps/key \
	-Iapps/main \
	-Iapps/common \
	-Iapps/battery \
	-Iapps/common \
	-Iapps/factory \
	-Iapps/earbuds/app_ibrt/inc \
	-Iutils/hwtimer_list \
	-Ithirdparty/userapi \
	-Ithirdparty/audio_codec_lib/liblhdc-dec/inc \
	-Iservices/ai_voice/manager \
	-Iservices/ai_voice/audio \
	-Iservices/ai_voice/transport \
	-Iservices/app_ai/inc \
	-Iservices/interconnection/red \
	-Iservices/interconnection/green \
	-Iservices/interconnection/umm_malloc \
	-Iservices/bt_app \
	-Iservices/bt_sync \
	-Iservices/bt_app/a2dp_codecs/include \
	-Ithirdparty/tile/tile_target \
	-Iutils/list \
	-Iservices/audio_manager/inc

ifeq ($(AUDIO_PROMPT_USE_DAC2_ENABLED),1)
CFLAGS_audio_policy.o += -DAUDIO_PROMPT_USE_DAC2_ENABLED
CFLAGS_audio_policy_red.o += -DAUDIO_PROMPT_USE_DAC2_ENABLED
endif

ifeq ($(BT_USB_AUDIO_DUAL_MODE),1)
# "btusb_audio.h" has different paths in different branches
ccflags-y += \
    -Iapps/usbaudio/bt_usb_audio \
	-Iapps/btusbaudio
endif

ifeq ($(GFPS_ENABLE),1)
subdir-ccflags-y += \
    -Iservices/gfps/inc
endif
