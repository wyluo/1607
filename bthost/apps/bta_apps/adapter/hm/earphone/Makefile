cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(CUSTOMER_ADAPTER_HM_SUPPORT),1)

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/service/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/service/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/service/*.cpp))

ifneq (,$(findstring EARBUDS,$(BT_SVC_FW_PRODUCT)))
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/earbuds/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/earbuds/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/earbuds/*.cpp))
endif

ifneq (,$(findstring HEADSET,$(BT_SVC_FW_PRODUCT)))
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/headset/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/headset/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/headset/*.cpp))
endif

export CUSTOMER_HM_ADAPTER_TEST ?= 1
ifeq ($(CUSTOMER_HM_ADAPTER_TEST),1)
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/tests/*.S))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/tests/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/tests/*.cpp))
ccflags-y += -DCUSTOMER_HM_ADAPTER_TEST=1
ccflags-y += -Iapps/common
endif

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(CUSTOMER_ADAPTER_HM_SUPPORT),1)
obj-y := $(src_obj)
endif

ifneq (,$(findstring EARBUDS,$(BT_SVC_FW_PRODUCT)))
ccflags-y += \
    -Ibthost/apps/bta_apps/earbuds/inc \
    -Ibthost/apps/bta_apps/config/tws_only
endif

ifneq (,$(findstring HEADSET,$(BT_SVC_FW_PRODUCT)))
ccflags-y += \
    -Ibthost/apps/bta_apps/headset/inc \
    -Ibthost/apps/bta_apps/config/non_tws
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Ibthost/apps/bta_apps/adapter/hm/earphone/inc \
    -Iservices/audio_manager/inc \
    -Iplatform/hal \
    -Iapps/usbaudio/bt_usb_audio \
    -Iservices/audio_manager/inc \
    -Iservices/audio_process \
    -Iapps/scomp_calibration \
    -Iapps/voice_assist/inc \
    -Iapps/anc/inc \
    -Ithirdparty/userapi/harman_dsp \
    -Iutils/heap \
    -Iapps/audioplayers/a2dp_decoder

export IS_HM_USING ?= 0
export HM_LIB_INC ?= -Icustomer/hm_adapt/inc

HEAP_DEBUG := 0
ifeq ($(HEAP_DEBUG),1)
CFLAGS_hm_heap_adapter.o += -DHM_ADAPT_HEAP_DEBUG
endif

ifeq ($(IS_HM_USING),1)
# replace it with the HM actual directory of lib header files
subdir-ccflags-y += $(HM_LIB_INC) \
                    -DIS_HM_USING
else
subdir-ccflags-y += -Ibthost/apps/bta_apps/adapter/hm/earphone/api
endif

endif # CUSTOMER_ADAPTER_HM_SUPPORT
