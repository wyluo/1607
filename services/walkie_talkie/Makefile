cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(CHIP),best1600)
WT_DEV_MAX = -DWALKIE_DEVICE_MAX=10
else
WT_DEV_MAX = -DWALKIE_DEVICE_MAX=6
endif
KBUILD_CPPFLAGS += $(WT_DEV_MAX)

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_s:.s=.o) $(obj_c:.c=.o) $(obj_cpp:.cpp=.o)

WALKIE_TALKIE_LIB_NAME := libwalkie_talkie

ifeq ($(WT_MOCK_AUDIO),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_mock_audio
endif

ifeq ($(WT_AUTO_BUILD_NET),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_build_net
endif

ifeq ($(WT_ROUTE_ENABLE),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_route
endif

ifeq ($(WT_AUDIO_PLC_ENABLE),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_plc
endif

ifeq ($(CODEC_PHY_EN),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_phy_en
endif

ifeq ($(WT_AUDIO_MIXED),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_mix
endif

ifeq ($(WT_SUB_NETWORK_ENABLE),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_sub
endif

ifeq ($(WT_CODEC_CP),1)
WALKIE_TALKIE_LIB_NAME := $(WALKIE_TALKIE_LIB_NAME)_codec_cp
endif

$(WALKIE_TALKIE_LIB_NAME)-y := $(src_obj)

obj-y :=  $(WALKIE_TALKIE_LIB_NAME).a

obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)wt_test/*.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)wt_audio/*.cpp))

obj-y +=$(obj_cpp:.cpp=.o)

CFLAGS_walkie_talkie.o += -DBESLIB_INFO=$(BESLIB_INFO)

ifeq ($(WT_AUDIO_PLC_ENABLE),1)
     KBUILD_CPPFLAGS += -DWT_AUDIO_PLC_ENABLE
endif

ifeq ($(CODEC_PHY_EN),1)
CFLAGS_walkie_talkie_ble_gap.o += -D__CODEC_PHY_EN__
endif

ifeq ($(WT_AUDIO_MIXED),1)
     KBUILD_CPPFLAGS += -DWT_AUDIO_MIXED
endif

ifeq ($(SW_VAD_ENABLED), 1)
subdir-ccflags-y += \
    $(AUDIO_ALGORITHMS_INCLUDES)
subdir-ccflags-y += -DSW_VAD_ENABLED
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BT_IF_INCLUDES) \
    $(BT_PROFILES_INCLUDES) \
    $(BLE_APP_INCLUDES) \
    $(BT_STACK_INCLUDES) \
    -Iservices/resources \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/cp_accel \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iutils/list \
    -Iservices/audioflinger \
    -Iutils/lockcqueue \
    -Iapps \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/anc/inc \
    -Iapps/audioplayers \
    -Iapps/bt_sync \
    -Iservices/norflash_api \
    -Iservices/nv_section/factory_section \
    -Iservices/nv_section/log_section \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iservices/voicepath \
    -Iservices/audio_bt \
    -Iservices/overlay \
    -Iservices/audio_dump/include \
    -Iservices/audio_manager/inc \
    -Iservices/walkie_talkie/wt_test \
    -Iservices/walkie_talkie/wt_audio \
    -Iservices/audio_manager \
    -Iutils/hwtimer_list/ \

