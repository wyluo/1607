cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

include shared_apps/lea_player/custom_codec/config.mk

ifeq ($(LEA_CUSTOM_CODEC_ENABLE),1)
obj_cpp += custom_codec/app_dongle_custom_codec.cpp
endif

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/nv_section/factory_section \
    -Iapps/common \
    -Iplatform/drivers/bt/ \
    -Iapps/main
