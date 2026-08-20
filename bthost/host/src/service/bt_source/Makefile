
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/a2dp_encoder_cp/*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(A2DP_ENCODER_CROSS_CORE),1)
subdir-ccflags-y += -Iapps/audioplayers/a2dp_encoder_cc
subdir-ccflags-y += -Iapps/audioplayers/a2dp_encoder_off_bth
endif

ccflags-y += -DBLUETOOTH_BT_IMPL
subdir-ccflags-y += -DMODULE=SERVICE

subdir-ccflags-y += \
	-Imultimedia/inc \
	-Iservices/overlay \
	-Iservices/resources \
	-Iservices/audio_bt \
	-Iservices/audioflinger \
	-Iservices/audio_process \
	-Iservices/audio_manager/inc \
	-Iapps/audioplayers \
	-Iapps/audioplayers/a2dp_decoder \
	$(CODEC_DSP_INCLUDES) \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Imultimedia/inc/audio/process/resample/include \
	-Imultimedia/inc/audio/process/filters/include \
	-Imultimedia/algorithm/inc/audio/process/resample/include \
	-Imultimedia/algorithm/inc/audio/process/filters/include \
	-Iservices/multimedia/audio/process/filters/include \
	$(SMF_DEFINES) \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/drivers/bt \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iutils/list \
	-Iutils/lockcqueue \
	-Iapps/main \
	-Iapps/key \
	-Iapps/common \
	-Iapps/battery \
	-Iservices/bes_bth/bt/app_bt_source/inc \
	-Iservices/bes_bth/bt/app_bt_source/src/a2dp_encoder_cp \
	-Iservices/app_bt_source/inc \
	-Iservices/app_bt_source/src/a2dp_encoder_cp \
	-Iservices/tota/ \
	-Ithirdparty/audio_codec_lib/liblhdc-enc/inc \
	-Ithirdparty/audio_codec_lib/liblhdcv5-enc/inc \
	-Ithirdparty/audio_codec_lib/ldac/inc \
	-Ithirdparty/audio_codec_lib/libmihc-enc/inc \
	$(SMF_DEFINES) \
	-Iplatform/drivers/cp_accel \
	-Iservices/norflash_api \
	-Itests/anc_usb \
	-Iapps/dsp_m55 \
	-Ibthost/host/src/stack/common \
	-Ibthost/host/src/service/module/base/inc

ifeq ($(BT_FA_ECC),1)
subdir-ccflags-y += -D__FASTACK_ECC_ENABLE__
endif

ifeq ($(A2DP_SOURCE_TEST),1)
subdir-ccflags-y += -DA2DP_SOURCE_TEST
subdir-ccflags-y += \
	$(ESHELL_INCLUDES)
endif
