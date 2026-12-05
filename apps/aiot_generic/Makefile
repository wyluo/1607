cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(MODULE_KERNEL_STUB),1)
ccflags-y += -DMODULE_KERNEL_STUB
endif
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
ifeq ($(BT_RPC_EN),1)
ccflags-y += -DBT_RPC_EN
endif

CFLAGS_aiot_generic.o += $(LDS_SECTION_FLAGS)

ifeq ($(BTHOST_CONFIG),1)
CFLAGS_aiot_generic.o += -D__BTHOST_CONFIG__
endif

ifeq ($(OTA_ENABLE),1)
ccflags-y += -Iservices/ota
endif

ifeq ($(BES_OTA),1)
ccflags-y += -Iservices/ota/bes_ota/inc
endif

ifeq ($(BLE_WIFI),1)
ccflags-y += -Iservices/ble_wifi
endif

ccflags-y +=  \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(CODEC_DSP_INCLUDES) \
    -Iservices/norflash_api \
    -Iservices/aiot/bt_rpc \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/sensor_hub \
    -Iplatform/drivers/bt_host \
    -Iplatform/drivers/random \
    -Iplatform/drivers/bt \
    -Iapps/common \
    -Iapps/cross_core_common \
    -Iapps/main \
    -Iapps/battery/ \
    -Iapps/key/ \
    -Iapps/audioplayers/ \
    -Iapps/earbuds/conn/ \
    -Iapps/factory/ \
    -Iservices/nv_section/factory_section \
    -Iservices/audio_bt \
    -Iutils/hwtimer_list \
    -Iutils/heap/ \
    -Iutils/list/ \
    -Iservices/audio_manager \
    -Iservices/i2s_playback \
    -Iapps/dsp_m55 \
    -Iapps/voice_assist/inc \
    -Iapps/anc_assist/inc \
    -Iutils/simo_fifo \
    -Imultimedia/inc/speech/inc \
    -Imultimedia/algorithms/inc/speech/inc \
    -Iservices/mcx \
    -Iservices/mcpp \
    -Iapps/anc/inc \
    -Iplatform/drivers/dsp_m55c1 \
    -Itests/anc_usb \
    -Iservices/audio_manager/inc \
    -Iapps/usbaudio/bt_usb_audio



ifeq ($(DSP_ENABLE), 1)
ccflags-y += \
    -Iplatform/drivers/hifi4 \
    -Iapps/dsp_hifi4
endif

ifeq ($(CP1_AS_SUBSYS), 1)
ccflags-y += -DCP1_AS_SUBSYS
endif

ifeq ($(UTILS_ESHELL_EN),1)
ccflags-y += \
    -Iapps/app_eshell
endif

ifeq ($(ALSA_EN), 1)
ccflags-y += -Iservices/aiot/alsa_adapter
endif
ifeq ($(BT_HOST),1)
CFLAGS_aiot_generic.o += -DBT_HOST
endif

ifeq ($(BTH_IF_COMM_RPC_EN), 1)
ccflags-y += -Iapps/bth_if
ccflags-y += -Iapps/bth_if/bt_if_client
endif
ifeq ($(APP_RPC_BTH_DSP_EN), 1)
ccflags-y += -Iapps/app_rpc
ccflags-y += -Iapps/app_rpc/rpc_bth_dsp
endif
ifeq ($(APP_RPC_MCU_SENSOR_EN),1)
ccflags-y += -Iapps/sensorhub
ccflags-y += -Iapps/app_rpc
ccflags-y += -DSENSOR_HUB
endif
ifeq ($(CP_SUBSYS_TEST),1)
ccflags-y += -Iplatform/drivers/cp_subsys
ccflags-y += -DCP_SUBSYS_TEST
endif
ifeq ($(WIFI_TEST),1)
ccflags-y += -Itests/wifi
ccflags-y += -DWIFI_TEST
endif

ifeq ($(NET_MBEDTLS_SUPPORT),1)
ccflags-y += -Inet/mbedtls/include
endif

ifeq ($(SHANHAI_MBEDTLS_SUPPORT),1)
ccflags-y += -Ithirdparty/shanhai/tee/spe/mbedtls/include
ccflags-y += -Ithirdparty/shanhai/tee/spe/mbedtls/configs
CFLAGS_aiot_generic.o += -DMBEDTLS_INIT_SUPPORT
endif

ifeq ($(MBEDTLS_SUPPORT),1)
ifeq ($(MBEDTLS_PORTS),1)
CFLAGS_aiot_generic.o += -DMBEDTLS_INIT_SUPPORT
ccflags-y += -Iutils/mbedtls/ports/include
ccflags-y += -Iutils/mbedtls/include
endif
endif

ifeq ($(NET),1)
ccflags-y += -Inet
endif

ifeq ($(VOWLAN_SUPPORT),1)
ccflags-y += -Iapps/vowlan
endif

ifeq ($(PSRAM_INIT_CHECK),1)
ccflags-y += -DPSRAM_INIT_CHECK
endif

ifeq ($(USB_DISK_TEST),1)
ccflags-y += -DUSB_DISK_TEST
ccflags-y +=  -Iservices/fs/mbed/fat/ \
              -Iservices/fs/mbed/fat/ChaN/ \
              -Iapps/usbhost/
endif

ifeq ($(NET_MUSIC_APP_SUPPORT), 1)
ccflags-y += -DNET_MUSIC_APP_SUPPORT
ccflags-y += -Iapps/net_music
endif

ifeq ($(XPLAY_SUPPORT),1)
ccflags-y += -DXPLAY_SUPPORT
ccflags-y += -Inet/net_music/xplay/v1/platform
endif

ifeq ($(BT_NATIVE_SUPPORT),1)
ccflags-y += $(BLUETOOTH_ADAPTER_INCLUDES)
endif

ifeq ($(ANC_APP),1)
ccflags-y += -Iapps/anc/inc/
endif

ifneq ($(filter 1,$(AUDIO_ADC_DC_AUTO_CALIB) $(AUDIO_OUTPUT_DC_AUTO_CALIB)),)
ifneq ($(BT_NATIVE_SUPPORT),1)
obj-y += ../../utils/codec_calib/
endif
ccflags-y += -Iutils/codec_calib
endif

ifneq ($(PC_CMD_UART_ID),)
ccflags-y += -Iapps/cmd
endif

ccflags-y += -Iservices/audio_process \
            $(CODEC_DSP_INCLUDES)

ifeq ($(BT_HOST),1)
CFLAGS_aiot_generic.o += -DBT_HOST
ccflags-y += \
    -Iplatform/drivers/bt_host
endif

ifeq ($(AUDIO_PROCESS_ENABLE),1)
ccflags-y += -DAUDIO_PROCESS_ENABLE
endif

# For cp_subsys m55c1
ifeq ($(APP_DSP_M55),1)
ccflags-y += -DDSP_M55
endif

ifeq ($(SINGLE_WIRE_UART_TEST),1)
ccflags-y += -Iservices/communication
ccflags-y += -DSINGLE_WIRE_UART_TEST
endif


ifeq ($(DSP_HIFI4),1)
ccflags-y += -Iapps/dsp_hifi4/
endif

ifeq ($(AUDIO_DEBUG_CMD),1)
CFLAGS_aiot_generic.o += -DAUDIO_DEBUG_CMD
ccflags-y += -Iapps/app_test/audio_test
endif

ifeq ($(AUDIO_DEBUG),1)
ccflags-y += -Iapps/audioplayers
endif

ifeq ($(SPEECH_TUNING),1)
CFLAGS_aiot_generic.o += -DSPEECH_TUNING
endif

ifeq ($(LOCAL_AUDIO_EARBUDS_SUPPORT),1)
ccflags-y += -Iapps/local_music
endif
