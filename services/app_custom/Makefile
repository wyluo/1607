cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ble_custom/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ble_custom/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ble_custom/*.cpp))

ifeq ($(VOICE_OVER_BLE),1)
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)voice_over_ble/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)voice_over_ble/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)voice_over_ble*.cpp))
endif

obj-y := $(obj_c:.c=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BLE_APP_INCLUDES) \
    $(BT_STACK_INCLUDES) \
    -Iservices/app_custom \
    -Iservices/app_custom/ble_custom \
    -Iapps/main \
    -Iplatform/hal \
    -Iutils/retention_ram

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -D__AUDIO_RESAMPLE__
endif
ifeq ($(SW_PLAYBACK_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -DSW_PLAYBACK_RESAMPLE
endif
ifeq ($(SW_CAPTURE_RESAMPLE),1)
CFLAGS_voice_over_ble.o += -DSW_CAPTURE_RESAMPLE
endif
