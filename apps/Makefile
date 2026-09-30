obj-y := common/ main/ key/ battery/ pwl/ cmd/ btapp/

ifneq ($(BTH_SUBSYS_ONLY),1)
obj-y += \
    audioplayers/   \
    app_test/audio_test/
endif

ifeq ($(FACTORY_MODE),1)
obj-y += factory/
endif

ifeq ($(CAPSENSOR_SPP_SERVER),1)
obj-y += app_spp/
endif

ifeq ($(APP_TEST_AUDIO),1)
obj-y += app_test/apptester/
endif

ifneq ($(APP_MCPP_SRV),)
obj-y += mcpp_algo/
endif

ifneq ($(filter 1,$(BTUSB_AUDIO_MODE) $(BT_USB_AUDIO_DUAL_MODE) $(BLE_USB_AUDIO_SUPPORT)),)
obj-y += usbaudio/
endif

ifeq ($(USB_DISK_TEST),1)
obj-y += usbhost/
ccflags-y += -DUSB_DISK_TEST
endif

ifeq ($(APP_TEST_SDMMC),1)
obj-y += sdmmc/
endif

ifeq ($(MSD_MODE),1)
obj-y += sdmmc_msd/
endif

ifeq ($(PSAP_SW_APP),1)
obj-y += psap_sw/
endif

ifeq ($(DMA_POLLING),1)
obj-y += dma_polling_algo/
endif

ifeq ($(VOICE_ASSIST_LL),1)
obj-y += voice_assist_ll/
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL
endif

ifeq ($(ANC_APP),1)
obj-y += anc/
endif

ifeq ($(ANC_ASSIST_ENABLED),1)
obj-y += anc_assist/
obj-y += voice_assist/
endif

ifeq ($(VOICE_DETECTOR_EN),1)
obj-y += voice_detector/
endif

ifeq ($(SENSOR_HUB),1)
obj-y += sensorhub/
endif

ifeq ($(DSP_HIFI4),1)
obj-y += dsp_hifi4/
endif

ifeq ($(APP_DSP_M55),1)
DSP_M55 := 1
subdir-ccflags-y += -DDSP_M55
endif

ifneq ($(filter 1,$(DSP_M55) $(DSP_M55C1) $(CP_AS_SUBSYS) $(CP1_AS_SUBSYS) $(CP2_AS_SUBSYS)),)
obj-y += dsp_m55/
endif

ifeq ($(DMA_AUDIO_APP),1)
obj-y += ../services/dma_audio/
endif

ifeq ($(MTEST_BUILTIN),1)
obj-y += mem_scan/
endif

ifeq ($(AUDIO_HEARING_COMPSATN),1)
obj-y += hearing_detec/
endif

_APP_BT_WATCH ?= 0
ifeq ($(BT_WATCH_MASTER),1)
_APP_BT_WATCH := 1
endif
ifeq ($(BT_WATCH_SLAVE),1)
_APP_BT_WATCH := 1
endif
ifeq ($(_APP_BT_WATCH),1)
obj-y += btwatch/
endif

ifeq ($(APP_RPC_ENABLE),1)
obj-y += app_rpc/
endif

ifeq ($(APP_SOUND_ENABLE),1)
obj-y += sound/
endif

ifeq ($(APP_SPEAKER_UI_ENABLE),1)
obj-y += sound/app_ui/adv_handle/
endif

ifeq ($(BLE_WALKIE_TALKIE),1)
obj-y += ble_walkie_talkie/
endif

ifeq ($(BTH_IF_COMM_RPC_EN),1)
obj-y += bth_if/
endif

ifeq ($(A7_DSP_ENABLE),1)
obj-y += mic/
endif

ifeq ($(WIRELESS_MIC),1)
obj-y += wireless_mic/
endif

ifeq ($(BES_OTA),1)
obj-y += ota/
endif

ifeq ($(ANDROID_TEST),1)
obj-y += app_test/android_test/
endif

# include earbud in default

ifeq ($(BT_SVC_FW_PRODUCT),BT_SVC_FW_PRODUCT_EARBUDS)
obj-y += earbuds/
endif

export APP_SPP_DEMO ?= 0
ifeq ($(APP_SPP_DEMO),1)
obj-y += example/app_spp/
endif

export APP_UVC_DEMO ?= 0
ifeq ($(APP_UVC_DEMO),1)
obj-y += usbhost_uvc/
endif

ifeq ($(SPP_TRACE),1)
obj-y += spp_trace/
endif

subdir-ccflags-y += -Iapps/app_test/apptester \
					-Iapps/audioplayers \
					-Iapps/anc/inc \
					-Iapps/voice_assist/inc \
					-Iapps/common \
					-Iapps/sdmmc \
					-Iapps/sdmmc_msd \
					-Iapps/main \
					-Iapps/cmd \
					-Iapps/key \
					-Iapps/pwl \
					-Iapps/battery \
					-Iservices/voicepath \
					-Iservices/audio_dump/include \
					$(BLUETOOTH_ADAPTER_INCLUDES) \
					-Iutils/list \
					-Iutils/heap \
					-Iutils/hci_transport_if \
					-Iservices/audio_manager/inc \
					$(CODEC_DSP_INCLUDES) \
					$(SMF_DEFINES)

ifeq ($(BT_USB_AUDIO_DUAL_MODE),1)
subdir-ccflags-y += -Iapps/usbaudio/bt_usb_audio
endif

ifeq ($(A2DP_LDAC_ON),1)
subdir-ccflags-y += -Ithirdparty/audio_codec_lib/ldac/inc
endif

ifneq ($(HCI_BRIDGE_MODE),0)
subdir-ccflags-y += -Iapps/common/hci_bridge
endif

ifeq ($(APP_SAMPLES),1)
obj-y += samples/
subdir-ccflags-y += -Iapps/samples
endif

ifeq ($(APP_CUST_IPC),1)
obj-y += app_cust_ipc/
endif

ifeq ($(LOCAL_AUDIO_EARBUDS_SUPPORT),1)
obj-y += local_music/
endif

ifeq ($(APP_TINYRECORDER),1)
obj-y += tinyrecorder/
endif

ifneq ($(filter 1,$(ULL_TRANSPORT_HOST) $(ULL_TRANSPORT_DEVICE)),)
obj-y += ull_transport/
endif
