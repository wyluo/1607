#Force Make BLE=1 if BLE_AUDIO_ENABLED=1
export BLE                                           := 1
#BLE Connection max in some static vector to store link info
export BLE_CONNECTION_MAX                            ?= 2
#CTKD function, with BLE ctkd enabled
export CTKD_ENABLE                                   ?= 1
#BREDR CTKD function, under CTKD_ENABLE
export IS_CTKD_OVER_BR_EDR_ENABLED                   ?= 1
#Force make MITM bit disabled, with no mitm protection, no pincode
export IO_CAPABILITY_NO_INPUT_NO_OUTPUT_MITM_FALSE   ?= 1
#BLE Privacy with RPA addr generate function apply when addr type is RPA
export BLE_ADV_RPA_ENABLED                           ?= 1
#BLE Adv data with ad flag configured by app layer (OLD STACK)
export IS_BLE_FLAGS_ADV_DATA_CONFIGURED_BY_APP_LAYER ?= 1
#Low latency mode in private dongle or somthing
export AOB_LOW_LATENCY_MODE                          ?= 0
#Central role need this macro to act Dongle
export AOB_MOBILE_ENABLED                            ?= 0
#AOB sync vol changed both tws earbuds by set sync time
export BLE_AOB_VOLUME_SYNC_ENABLED                   ?= 0
# temp mecro for csip
export BLE_AUDIO_CSIP_SUPPORT                        ?= 1
ifeq ($(BLE_AUDIO_CSIP_SUPPORT),1)
KBUILD_CPPFLAGS += -DBLE_AUDIO_CSIP_SUPPORT
endif
#GAF cross core function control
export GAF_CODEC_CROSS_CORE                          ?= 0
ifeq ($(GAF_CODEC_CROSS_CORE),1)
KBUILD_CPPFLAGS += -DGAF_CODEC_CROSS_CORE
#GAF cross core encode via M55
export GAF_ENCODER_CROSS_CORE_USE_M55                ?= 0
ifeq ($(GAF_ENCODER_CROSS_CORE_USE_M55),1)
KBUILD_CPPFLAGS += -DGAF_ENCODER_CROSS_CORE_USE_M55
endif
#GAF cross core decode via M55
export GAF_DECODER_CROSS_CORE_USE_M55                ?= 0
ifeq ($(GAF_DECODER_CROSS_CORE_USE_M55),1)
KBUILD_CPPFLAGS += -DGAF_DECODER_CROSS_CORE_USE_M55
endif
endif