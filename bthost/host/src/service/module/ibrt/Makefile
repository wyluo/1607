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
	-Iapps/common \
	-Iapps/audioplayers \
	-Iservices/audioflinger \
	-Iapps/audioplayers/audio_trigger/version1 \
	-Iapps/audioplayers/a2dp_decoder \
	-Iapps/bt_sync \
	-Iservices/bt_sync \
	-Iplatform/drivers/bt \
	-Iutils/hsm \
	-Iutils/list \
	-Iutils/cqueue \
	-Iutils/heap/ \
	-Iservices/app_ai/inc \
	-Iservices/audio_manager/inc \
	-Iservices/audio_bt \
	-Iservices/gfps/inc
