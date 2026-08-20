cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_cpp:.cpp=.o)

CFLAGS_app_audio_active_device_manager_ut.o += -DBESLIB_INFO=$(BESLIB_INFO)

ccflags-y += \
    -Iservices/audio_manager/inc

