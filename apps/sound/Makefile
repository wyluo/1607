
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)custom_bt/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)custom_bt/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)custom_bt/*.cpp))

ifeq ($(APP_SPEAKER_UI_ENABLE),1)
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ui/key_evt_v1.0/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ui/key_evt_v1.0/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ui/key_evt_v1.0/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ui/src/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ui/src/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)app_ui/src/*.cpp))
endif

ifeq ($(WIFI_SPEAKER_UI_ENABLE),1)
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)custom_wifi/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)custom_wifi/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)custom_wifi/*.cpp))
endif

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/resources \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iutils/eshell \
    -Iservices/audioflinger \
    -Iutils/lockcqueue \
    -Iapps \
    -Iapps/key \
    -Iapps/main \
    -Iapps/battery \
    -Iapps/common \
    -Iapps/anc/inc	\
    -Iapps/audioplayers/a2dp_decoder \
    -Iapps/sound/app_ui/inc \
    -Iapps/sound/custom_bt \
    -Iapps/sound/custom_wifi \
    -Iapps/sound/app_ui/adv_handle \
    -Iapps/sound/app_ui/key_evt_v1.0 \
    -Iservices/ai_voice/manager \
    -Iservices/nv_section/factory_section \
    -Iservices/nv_section/log_section \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/voicepath	\
    -Iservices/audio_manager/inc \
    -Iservices/audio_bt \
    -Iservices/osif \
    -Iutils/cppobject


ifeq ($(WIFI_SPEAKER_UI_ENABLE),1)
ccflags-y += \
    -Inet/net_music/airplay/airplay \
    -Inet/net_music/airplay/sdk \
    -Inet/net_music/airplay/wac/Platform
endif

ifeq ($(MIOT_SERVER_ENABLED),1)
ccflags-y += -Ithirdparty/miot/inc
endif

GPIO_WAKEUP_ENABLE ?= 0
ifeq ($(GPIO_WAKEUP_ENABLE),1)
subdir-ccflags-y += -DGPIO_WAKEUP_ENABLE
endif

export APP_SOUND_DEBUG ?= 1
ifeq ($(APP_SOUND_DEBUG),1)
KBUILD_CPPFLAGS += -DAPP_SOUND_DEBUG
endif
