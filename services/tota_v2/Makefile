cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifneq ($(AUDIO_DEBUG_VIA_TOTA), 1)
obj_cpp := $(filter-out app_tota_audio_dump.cpp, $(obj_cpp))
endif

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

TOTA_LIB_NAME := libtota

ifeq ($(USE_TRACE_ID), 1)
TOTA_LIB_NAME := $(TOTA_LIB_NAME)_log_compressed
endif
ifeq ($(APP_DEBUG_TOOL), TOTA)
CFLAGS_app_tota_general.o += -DAPP_DEBUG_TOOL_TOTA
endif

#$(TOTA_LIB_NAME)-y := $(src_obj)

#obj-y += $(TOTA_LIB_NAME).a

obj-y += $(src_obj)

ifeq ($(TOTA_EQ_TUNING), 1)
CFLAGS_app_tota_audio_EQ.o += -DTOTA_EQ_TUNING
endif

CFLAGS_app_tota_general.o += $(LDS_SECTION_FLAGS)

CFLAGS_app_tota.o += -DBESLIB_INFO=$(BESLIB_INFO)

subdir-ccflags-y += -Iplatform/drivers/ana \
					-Iplatform/hal \
					-Iservices/bluedroid/adapter/src \
					-Iapps/btapp/app_rssi/ \
					-Iapps/key \
					-Iservices/audio_bt \
					-Iservices/audio_eq \
					-Iservices/fs/fat \
					-Iservices/fs/sd \
					-Iservices/fs/fat/ChaN \
					$(BLUETOOTH_ADAPTER_INCLUDES) \
					-Iservices/overlay \
					-Iservices/resources \
					-Iservices/bt_app/a2dp_codecs/include \
					-Iplatform/drivers/uarthci \
					-Iplatform/drivers/ana \
					-Iplatform/drivers/bt \
					-Iutils/ \
					-Iutils/cqueue \
					-Iutils/heap \
					-Iutils/retention_ram \
					-Iservices/audioflinger \
					-Iutils/lockcqueue \
                    -Iutils/boot_struct \
					-Iutils/encrypt \
					-Iutils/sha256 \
					-Iutils/kfifo \
					-Iapps/main \
					-Iapps/common \
					-Iapps/audioplayers \
					-Iservices/app_ai/inc \
					-Iapps/factory \
					-Iservices/bridge/ \
					-Iservices/bt_app \
					-Iservices/anc_spp_tool \
                    -Iservices/tws/inc \
					-Iutils/crc \
					-Ithirdparty/userapi \
					-Iapps/battery \
					-Iservices/nv_section/factory_section \
					-Iservices/ \
					-Iapps/earbuds/conn \
					-Iservices/ota/bes_ota/inc/ \
					-Iservices/ota/ \
					-Iservices/audio_manager/inc \
					-Iservices/audio_processs \
					-Iservices/norflash_api \
                    $(AUDIO_ALGORITHMS_INCLUDES) \
                    -Iservices/nv_section/aud_section \
                    -Iservices/nv_section/include

ifneq ($(filter 1,$(CFG_APP_OTAC) $(USB_HID_DIRECT_HEADSET_OTA_ENABLE)),)
subdir-ccflags-y += -Iapps/ota_app -Itests/anc_usb
endif

ifeq ($(USB_OTA_ENABLE),1)
subdir-ccflags-y += \
    -Iplatform/drivers/usb/usb_dev/inc
endif

ifeq ($(APP_UART_BRIDGE_MODULE),1)
ccflags-y += -Iapps/common/uart_bridge
endif
