cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-I$(BLE_AUDIO_PLAYER_PATH)/inc \
	-Iapps/btapp/bis_selfscan \
	-Iservices/audio_bt/ \
	-Iservices/audio_manager/inc \
	-Iapps/bt_sync \
	-Iapps/key \
	-Iutils/cqueue \
	-Iplatform/drivers/bt

