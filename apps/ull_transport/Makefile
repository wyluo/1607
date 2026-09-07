cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

# Collect top-level source files
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

# ULL Transport Host source
ifeq ($(ULL_TRANSPORT_HOST),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ull_trans_host/*.c $(cur_dir)ull_trans_host/*.cpp $(cur_dir)ull_trans_host/*.S))
endif

# ULL Transport Device source
ifeq ($(ULL_TRANSPORT_DEVICE),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ull_trans_device/*.c $(cur_dir)ull_trans_device/*.cpp $(cur_dir)ull_trans_device/*.S))

# BIS source, controlled by ULL_BIS_SUPPORT
ifeq ($(ULL_BIS_SUPPORT),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ull_trans_device/ull_bis/*.c $(cur_dir)ull_trans_device/ull_bis/*.cpp $(cur_dir)ull_trans_device/ull_bis/*.S))
endif

# ACL source, controlled by ULL_ACL_SUPPORT
ifeq ($(ULL_ACL_SUPPORT),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ull_trans_device/ull_acl/*.c $(cur_dir)ull_trans_device/ull_acl/*.cpp $(cur_dir)ull_trans_device/ull_acl/*.S))
endif

# CIS source, controlled by ULL_CIS_SUPPORT
ifeq ($(ULL_CIS_SUPPORT),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ull_trans_device/ull_cis/*.c $(cur_dir)ull_trans_device/ull_cis/*.cpp $(cur_dir)ull_trans_device/ull_cis/*.S))
endif

# ULL codec source (LC3 encode/decode), controlled by ULL_CODEC_SUPPORT
ifeq ($(ULL_CODEC_SUPPORT),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ull_trans_device/ull_codec/*.c $(cur_dir)ull_trans_device/ull_codec/*.cpp $(cur_dir)ull_trans_device/ull_codec/*.S))
endif
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y +=  \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -I$(BLUETOOTH_STACK_DIR_PATH)/ble_stack_new/inc \
    -I$(LEA_PLAYER_PATH)/inc \
    -Iservices/audioflinger \
    -Iplatform/drivers/bt \
    -Iplatform/hal \
    -Iutils/cqueue \
    -Iutils/cfifo \
    -Iutils/heap \
    -Iutils/hwtimer_list \
    -Iutils/list \
    -Imultimedia/algorithms/inc/audio/process/resample/include

# Add uart_bridge includes only when the module is present
ifneq ($(APP_UART_BRIDGE_MODULE),)
ccflags-y += \
    -Iapps/common/uart_bridge \
    -Iapps/common/uart_dma
endif

ifeq ($(ULL_TRANSPORT_DEVICE),1)
ifeq ($(ULL_BIS_SUPPORT),1)
ccflags-y += \
    -Iapps/ull_transport/ull_trans_device/ull_bis
endif

ifeq ($(ULL_ACL_SUPPORT),1)
ccflags-y += \
    -Iapps/ull_transport/ull_trans_device/ull_acl
endif

ifeq ($(ULL_CIS_SUPPORT),1)
ccflags-y += \
    -Iapps/ull_transport/ull_trans_device/ull_cis
endif

ifeq ($(ULL_CODEC_SUPPORT),1)
ccflags-y += \
    -Iapps/ull_transport/ull_trans_device/ull_codec \
    -Imultimedia/smf/inc/3th
endif
endif
