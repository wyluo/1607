cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))

obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
    -Iapps/common \
    -Iutils/heap \
    -Iutils/signal_generator \
    -Iplatform/drivers/ana \
    -Iservices/audioflinger \
    -Iservices/audio_dump/include \
    -Iservices/tdm_relay/inc \
    -Iservices/bt_app \
    -Iservices/bt_if_enhanced/inc/  \
    -Iapps/audioplayers \
    -Iapps/battery

export TDM_RELAY_FLAGS :=

ifeq ($(AUDIO_RESAMPLE),1)
TDM_RELAY_FLAGS += -D__AUDIO_RESAMPLE__
endif

ifeq ($(TDM_RELAY_TEST_1K_TONE),1)
TDM_RELAY_FLAGS +=-DTDM_SEND_TEST_1K_TONE
endif

TDM_RELAY_SYNC_DBG ?= 0
ifneq ($(TDM_RELAY_SYNC_DBG),)
TDM_RELAY_FLAGS +=-DTDM_RELAY_SYNC_DBG=$(TDM_RELAY_SYNC_DBG)
endif

ifneq ($(TDM_RELAY_DBG_VERBOSE),)
TDM_RELAY_FLAGS +=-DTDM_RELAY_DBG_VERBOSE=$(TDM_RELAY_DBG_VERBOSE)
endif

ifeq ($(TDM_RELAY_SYNC_BYPASS_TUNING),1)
TDM_RELAY_FLAGS +=-DAUDIO_SYNC_BYPASS_TUNING
endif

ifeq ($(TDM_RELAY_SYNC_TUNING_ALGO),1)
TDM_RELAY_FLAGS +=-DAUDIO_SYNC_TUNING_ALGO
endif

CFLAGS_audio_sync.o += $(TDM_RELAY_FLAGS)
CFLAGS_audio_relay.o += $(TDM_RELAY_FLAGS)
