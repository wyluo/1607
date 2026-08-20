cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iapps/key \
    -Iapps/main \
    -Iapps/audioplayers/audio_trigger/version1 \
    -Iapps/audioplayers/a2dp_decoder \
    -Ibthost/host/src/service/ble_audio/aob_app/inc \
    -Iplatform/drivers/bt \
    -Iutils/hsm \
    -Iservices/nv_section/factory_section \
    -Iservices/audio_manager/inc \
    -Iservices/audio_bt



