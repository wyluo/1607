cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iutils/crc \
	-Iutils/hsm \
	-Iapps/key \
	-Iplatform/drivers/bt \
	-Iservices/audioflinger \
	-Iutils/lockcqueue \
	-Iservices/bt_app \
	-Iutils/list \
	-Iservices/audio_manager/inc \
	-Iservices/audio_bt \
	-Iapps/audioplayers/a2dp_decoder \
	-Iapps/earbuds/app_ibrt/inc \
	-Iapps/common
