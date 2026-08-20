cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#——————————————————————————————————————————————
# CONFIG
#——————————————————————————————————————————————
export BT_SVC_THREAD_STACK_SIZE ?= 3*1024
KBUILD_CPPFLAGS += -DBT_SVC_THREAD_STACK_SIZE=$(BT_SVC_THREAD_STACK_SIZE)

export BT_SERVICE_HEAP_SIZE ?= 3*1024
KBUILD_CPPFLAGS += -DBT_SERVICE_HEAP_SIZE=$(BT_SERVICE_HEAP_SIZE)

BTS_VERSION := $(shell git -C $(cur_dir) rev-parse HEAD || echo "unknown")
KBUILD_CPPFLAGS += -DBTS_VERSION=\"$(BTS_VERSION)\"

ifeq ($(BT_SERVICE_TEST_ENABLE),1)
KBUILD_CPPFLAGS += -DBT_SERVICE_TEST_ENABLE
endif

subdir-ccflags-y += -DMODULE=SERVICE
#——————————————————————————————————————————————
# build subsource code
#——————————————————————————————————————————————
ifneq ($(wildcard $(cur_dir)/common/Makefile),)
obj-y += common/
endif

ifneq ($(wildcard $(cur_dir)/base/Makefile),)
obj-y += base/
endif

ifneq ($(wildcard $(cur_dir)/config/Makefile),)
obj-y += config/
endif

ifeq ($(BT_SVC_MODULE_BT_ENABLED),1)
obj-y += bt/
endif

ifeq ($(BT_SVC_MODULE_IBRT_ENABLED),1)
obj-y += ibrt/
endif

ifeq ($(BT_SVC_MODULE_TWS_ENABLED),1)
obj-y += tws/
endif

ifeq ($(BT_SVC_MODULE_LEA_ENABLED),1)
obj-y += lea/
endif

ifeq ($(BT_SVC_MODULE_WT_ENABLED),1)
obj-y += walkie_talkie/
endif

ifeq ($(APP_SOUND_ENABLE),1)
obj-y += sound/
endif

#——————————————————————————————————————————————
# include header file patch
#——————————————————————————————————————————————
subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -I./apps/common/ \
    -I./utils/cqueue \
    -I./utils/heap/ \
    -I./services/audio_manager/audio_policy/local_audio
