cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

CFLAGS_app_aiot_bt.o += $(LDS_SECTION_FLAGS)

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BLE_APP_INCLUDES) \
    $(BT_SERVICE_UX_INCLUDES) \
    -Iapps/audioplayers/ \
    -Iapps/common/ \
    -Iapps/main/ \
    -Iapps/pwl/ \
    -Iapps/battery/ \
    -Iapps/key/ \
    -Iapps/earbuds/conn/ \
    -Iutils/heap/ \
    -Iutils/list/ \
    -Iutils/cqueue/ \
    -Iplatform/drivers/bt \
    -Iservices/audio_manager/inc \
    -Iservices/audio_process \
    -Iservices/audio_bt \
    -Iservices/overlay \
    -Iservices/bes_bth/bt/bt_app \
    -Iservices/bes_bth/bt/bt_if/inc \
    -Iservices/bes_bth/bt/bt_profiles/inc \
    -Imultimedia/inc/audio/codec/sbc/inc \
    -Imultimedia/inc/audio/process/filters/include \
    $(CODEC_DSP_INCLUDES) \
    $(BT_BLE_AUDIO_POLICY_INCLUDES) \
    -Iservices/bes_bth/ble/ble_stack/modules/common/api \
    -Iservices/aiot/coex \
    -Iapps/btapp \
    -Iapps/dsp_hifi4 \
    -Iapps/cross_core_common

ifeq ($(BES_OTA), 1)
ccflags-y += \
    -Iservices/ota/bes_ota/inc
endif

ifeq ($(CAPSENSOR_ENABLE), 1)
ccflags-y += \
    -Iapps/capsensor/

ifeq ($(CAPSENSOR_SPP_SERVER), 1)
ccflags-y += \
    -Iservices/capsensor/ \
    -Iplatform/drivers/capsensor/
endif

ifeq ($(PRESSURE_ENABLE), 1)
CFLAGS_app_aiot_bt.o += -DPRESSURE_ENABLE

ccflags-y += \
    -Iapps/pressure/
endif

endif

ifneq ($(filter $(BT_COEX_SUPPORT),1 2 3 4 5),)
subdir-ccflags-y += -Iservices/bt_coex_manager
endif
