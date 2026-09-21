obj-y :=

obj-y += ota_ble_adapter.o

ifeq ($(AI_OTA),1)
obj-y += ai_ota/
endif

ifeq ($(BES_OTA),1)
obj-y += bes_ota/
endif

ifeq ($(OTA_ENABLE),1)
obj-y += ota_basic.o
obj-y += bes_ota_api.o
obj-y += ota_config.o
endif

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iplatform/drivers/bt \
    -Iservices/ota/bes_ota/inc \
    -Iapps/key \
    -Iutils/cqueue \
    -Iservices/audio_manager/inc \
    -Iservices/bt_app \
    -Iapps/key \
    -Iservices/norflash_api \
    -Iservices/bt_app/a2dp_codecs/include

ifeq ($(CFG_APP_OTAC),1)
ccflags-y += -Iapps/ota_app \
    -Ibthost/apps/bta_apps/config/le
endif
