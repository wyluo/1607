cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

export CHIP_CORE_IS_MAIN := 0
export CHIP_CORE_RUN_HOTWORD := 0

ifeq ($(filter $(CHIP),best1700 best1605),$(CHIP))
ifeq ($(CHIP_SUBSYS),bth)
CHIP_CORE_IS_MAIN := 1
else
ifeq ($(GSOUND_HOTWORD_ON_CORE),DSP)
export CHIP_CORE_RUN_HOTWORD := 1
endif
export CHIP_CORE_RUN_HOTWORD_IS_M55 := 1
endif

else ifneq ($(filter best1702 best1607,$(CHIP)),)
export CHIP_CORE_RUN_HOTWORD_IS_M55 := 1
M55C1_AS_MAIN_MCU ?= 0
CHIP_SUBSYS_M55C0 ?= 0
ifeq ($(filter 1,$(CHIP_SUBSYS_M55C1) $(CHIP_SUBSYS_M55C2) $(CHIP_SUBSYS_M55C3)),)
CHIP_SUBSYS_M55C0 := 1
endif
ifeq ($(CHIP_SUBSYS_M55C0)-$(M55C1_AS_MAIN_MCU),1-0)
CHIP_CORE_IS_MAIN := 1
else ifeq ($(CHIP_SUBSYS_M55C0)-$(M55C1_AS_MAIN_MCU)-$(GSOUND_HOTWORD_ON_CORE),1-1-DSP)
export CHIP_CORE_RUN_HOTWORD := 1
else ifeq ($(CHIP_SUBSYS_M55C1)-$(M55C1_AS_MAIN_MCU),1-1)
CHIP_CORE_IS_MAIN := 1
else ifeq ($(CHIP_SUBSYS_M55C1)-$(M55C1_AS_MAIN_MCU)-$(GSOUND_HOTWORD_ON_CORE),1-0-DSP)
export CHIP_CORE_RUN_HOTWORD := 1
else
endif

else
CHIP_CORE_IS_MAIN := 1
export CHIP_CORE_RUN_HOTWORD := 1
export CHIP_CORE_RUN_HOTWORD_IS_M55 := 0
endif

ifeq ($(CHIP_CORE_IS_MAIN),1)
KBUILD_CPPFLAGS += -DCHIP_CORE_IS_MAIN

ifeq ($(VOC_ENHANCEMENT),1)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)algorithm/src/*.c))
endif
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)audio/src/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)audio/src/*.cpp))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)manager/src/*.cpp))

exclude_transport_c :=
exclude_transport_cpp :=
transport_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)transport/src/*.c))
transport_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)transport/src/*.cpp))

ifneq ($(BLE),1)
exclude_transport_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)transport/src/*ble.c))
exclude_transport_cpp +=  $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)transport/src/*ble.cpp))
endif

obj_c += $(filter-out $(exclude_transport_c), $(transport_c))
obj_cpp += $(filter-out $(exclude_transport_cpp), $(transport_cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

obj-y += codec/

ifeq ($(BISTO_ENABLE),1)
obj-y += protocol/gva/
ifeq ($(GSOUND_HOTWORD_ON_CORE),DSP)
obj-y += dsp/
endif
endif

ifeq ($(AMA_VOICE),1)
obj-y += protocol/ama/
endif

ifeq ($(DMA_VOICE),1)
obj-y += protocol/dma/
endif

ifeq ($(SMART_VOICE),1)
obj-y += protocol/smartvoice/
endif

ifeq ($(TENCENT_VOICE),1)
obj-y += protocol/tencent/
endif

ifeq ($(GMA_VOICE),1)
obj-y += protocol/gma/
endif

ifeq ($(BIXBY_VOICE),1)
obj-y += protocol/bixbyvoice/
endif

ifeq ($(CUSTOMIZE_VOICE),1)
obj-y += protocol/common_api/
endif

ifeq ($(DUAL_MIC_RECORDING),1)
obj-y += protocol/dual_mic_recording/
endif

ifeq ($(MMA_VOICE),1)
obj-y += protocol/mma/
endif

subdir-ccflags-y += \
    -Iapps/common \
    -Iapps/key \
    -Iapps/main \
    -Iapps/voice_assist/inc \
    -Iapps/audioplayers \
    -Iapps/factory \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iplatform/hal \
    -Irtos/rtx/TARGET_CORTEX_M \
    -Iapps/earbuds/app_ibrt/inc \
    -Iservices/ai_voice/algorithm \
    -Iservices/ai_voice/codec/sbc \
    -Iservices/ai_voice/codec/compression \
    -Iservices/ai_voice/codec/opus121/include \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/protocol/dual_mic_recording/voice_manager \
    -Iservices/ai_voice/protocol/bixbyvoice/ \
    -Iservices/ai_voice/protocol/bixbyvoice/bixbyvoice_manager \
    -Iservices/ai_voice/transport \
    -Iservices/ai_voice/audio \
    -Iservices/ai_voice/iAP2 \
    -Iservices/app_ai/inc \
    -Iservices/audio_bt \
    -Iservices/audio_eq \
    -Iservices/audio_dump/include \
    -Iservices/audioflinger \
    -Iservices/bt_app \
    -Iservices/bt_app/a2dp_codecs/include \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/communication \
    -Iservices/communication/comminication_knowles \
    -Iservices/interconnection/umm_malloc \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    $(CMSIS_DSP_INCLUDE) \
    -Iservices/overlay \
    -Iservices/resources \
    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
    -Iservices/ai_voice/protocol/gva \
    -Iservices/ai_voice/protocol/gva/gsound_target/ \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only/ \
    -Iservices/ai_voice/protocol/ama/ama_stream \
    -Ithirdparty/userapi \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iutils/kfifo \
    -Iutils/lockcqueue \
    -Iutils/retention_ram \
    -Iservices/audio_manager/inc \
    -Imultimedia/inc

ifeq ($(AUDIO_RESAMPLE),1)
ANC_USB_CFG_FLAGS += -D__AUDIO_RESAMPLE__
endif
ifeq ($(SW_CAPTURE_RESAMPLE),1)
ANC_USB_CFG_FLAGS += -DSW_CAPTURE_RESAMPLE
endif

ifeq ($(VOICE_DETECTOR_SENS_EN),1)
ccflags-y +=    -Itests/sensor_hub/inc \
                -Itests/sensor_hub/sensor_hub_ai \
                -Iapps/sensorhub
endif

ifeq ($(STEREO_RECORD_PROCESS),1)
CFLAGS_app_ai_voice.o += -DSTEREO_RECORD_PROCESS
endif

endif

ifeq ($(GSOUND_HOTWORD_ON_CORE)-$(CHIP_CORE_RUN_HOTWORD),DSP-1)
framework_obj := dsp/
framework_obj += protocol/gva/

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
obj-y += $(framework_obj)
endif
