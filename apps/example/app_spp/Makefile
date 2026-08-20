cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/audio_bt \
    -Iapps/audioplayers \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iapps/main \
    -Iapps/key \
    -Iapps/common \
    -Iservices/bt_app/ \
    -Iservices/osif/ \
    -Iutils/list \
    -Iservices/audio_manager
