cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifneq ($(APP_SOUND_THREAD_SIZE),)
KBUILD_CPPFLAGS += -DAPP_SOUND_THREAD_SIZE=$(APP_SOUND_THREAD_SIZE)
endif

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iplatform/drivers/bt \
    -Iservices/nv_sectionervices/nv_section \
    -Iservices/nv_section/factory_section \
    -Iservices/multimedia/audio/process/filters/include \
    -Imultimedia/inc/audio/process/filters/include \
    $(CODEC_DSP_INCLUDES) \
    $(SMF_DEFINES) \
    -Iservices/audio_bt \
    -Iservices/audio_process \
    -I$(LEA_PLAYER_PATH)/inc \
    -Iservices/module/lea/api \
    -Iservices/audio_manager/inc \
    -Ibthost/host/src/service/ble_app/inc \
    -Ibthost/host/src/service/ble_app_new/inc \
    -Ibthost/host/src/service/ble_audio/aob_app/inc \
    -Iapps/app_test/ble_audio_test \
    -Iapps/key \
    -Iapps/audioplayers/a2dp_decoder \
    -Itests/besair_platform/bsp_tester/dac_eq_interface \
    -Itests/anc_usb \
    -Iutils/cqueue \
    -Iutils/hsm \
    -Iutils/cppobject \
    -Iutils/list \
    -Iservices/audio_manager/inc
