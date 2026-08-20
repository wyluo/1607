
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

SPEAKER_ADV_LIB_NAME := libspeaker_adv_handle
$(SPEAKER_ADV_LIB_NAME)-y := $(src_obj)
obj-y :=  $(SPEAKER_ADV_LIB_NAME).a

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iapps/sound/app_ui/inc \
    -Iapps/sound/custom_bt \
    -Iapps/sound/custom_wifi \
    -Iapps/sound/app_ui/adv_handle \
    -Iapps/sound/app_ui/key_evt_v1.0 \
    -Iservices/nv_section/factory_section \
