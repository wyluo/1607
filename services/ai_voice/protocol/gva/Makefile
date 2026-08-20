cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(CHIP_CORE_IS_MAIN),1)
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)protobuf/*.c))

all_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*.cpp))
ifeq ($(GSOUND_HOTWORD_EXTERNAL), 1)
ifeq ($(GSOUND_HOTWORD_ON_CORE), MAIN)
all_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/gsound_hotword/gsound_hotwod_main.cpp))
else ifeq ($(GSOUND_HOTWORD_ON_CORE), CP)
all_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/gsound_hotword/gsound_hotwod_cp.cpp))
else
all_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/gsound_hotword/gsound_hotwod_dsp_main.cpp))
endif
endif

all_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*.cpp))
all_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)protobuf/*.cpp))

filtout_cpp :=
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*_test.cpp))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*_test.cpp))
ifneq ($(BT_SVC_MODULE_TWS_ENABLED), 1)
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*_tws.cpp))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*_tws.cpp))
endif

ifneq ($(GSOUND_HOTWORD_ENABLE), 1)
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*hotword*.cpp))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*hotword*.cpp))
else
ifeq ($(GSOUND_HOTWORD_EXTERNAL), 1)
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*hotword_internal.cpp))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*hotword_internal.cpp))
else
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_target/*hotword_external.cpp))
filtout_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)gsound_custom/src/*hotword_external.cpp))
endif
endif

obj_cpp := $(filter-out $(filtout_cpp),$(all_cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

GVA_LIB_NAME := libgva

$(GVA_LIB_NAME)-y := $(src_obj)

obj-y :=
obj-y += $(GVA_LIB_NAME).a

LIB_BIN_DIR := thirdparty/lib/gsound
obj-y += libgsound.a

# include the dsp library if hotword enabled
ifeq ($(GSOUND_HOTWORD_ENABLE)-$(GSOUND_HOTWORD_ON_CORE), 1-MAIN)
ifeq ($(CHIP_CORE_RUN_HOTWORD_IS_M55), 1)
KBUILD_CPPFLAGS += -DCHIP_CORE_RUN_HOTWORD_IS_M55
obj-y += y_model/libtensorflow-speech-micro-cm55.a
obj-y += y_model/libtensorflow-microlite-cm55.a
else
obj-y += y_model/libtensorflow-speech-micro-cm4.a
obj-y += y_model/libtensorflow-microlite-cm4.a
obj-y += y_model/model_config_wideband-cm4.a
endif
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iapps/audioplayers/ \
    -Iapps/common/ \
    -Iapps/battery/ \
    -Iapps/key/ \
    -Iapps/main/ \
    -Iapps/factory \
    -Iapps/voice_detector \
    -Iapps/ota \
    -Iapps/earbuds/conn \
    -Iplatform/hal \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/norflash \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/cp_accel \
    -Iservices/ai_voice/manager/inc \
    -Iservices/ibrt_middleware/inc \
    -Iservices/app_ai/inc \
    -Iservices/audio_bt \
    -Iservices/audio_dump/include \
    -Iservices/nv_section/customparam_section/ \
    -Iservices/nv_section/log_section/ \
    -Iservices/ai_voice/protocol/gva \
    -Iservices/ai_voice/protocol/gva/gsound_target/ \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only/ \
    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
    -Iservices/ai_voice/protocol/gva/gsound_hotword \
    -Iservices/ai_voice/protocol/gva/protobuf \
    -Iservices/cp_accel \
    -Iservices/resources \
    -Iservices/bluedroid/adapter/src \
    -Iservices/audio_process \
    -Iservices/overlay \
    -Iservices/audioflinger \
    -Iservices/bridge/ \
    -Iservices/norflash_api \
    -Iservices/ota/ai_ota \
    -Ithirdparty/userapi \
    -Iutils/cqueue \
    -Iutils/retention_ram \
    -Iutils/crc \
    -Iutils/lockcqueue \
    -Iutils/heap \
    -Iservices/audio_manager/inc \
    -Iapps/anc/inc \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/src \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iutils/list \
    -Imultimedia/smf/inc/3th

ifeq ($(FLASH_SUSPEND),1)
CFLAGS_gsound_custom_ota.o += -DFLASH_SUSPEND
endif

ifeq ($(OTA_ENABLE),1)
ccflags-y += -Iservices/ota
endif

ifeq ($(VOICE_DETECTOR_SENS_EN),1)
ccflags-y +=     -Itests/sensor_hub/inc \
                 -Iapps/sensorhub
endif

ifeq ($(GSOUND_HOTWORD_ON_CORE),DSP)
ccflags-y += -Iapps/dsp_m55 \
             -Iapps/cross_core_common \
             -Iservices/ai_voice/dsp/inc
endif

else
ifeq ($(GSOUND_HOTWORD_ON_CORE)-$(CHIP_CORE_RUN_HOTWORD),DSP-1)
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/gsound_hotword/gsound_hotword_dsp.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

GVA_LIB_NAME := libgva_dsp

$(GVA_LIB_NAME)-y := $(src_obj)

obj-y :=
obj-y += $(GVA_LIB_NAME).a

LIB_BIN_DIR := thirdparty/lib/gsound

# include the dsp library if hotword enabled
KBUILD_CPPFLAGS += -DCHIP_CORE_RUN_HOTWORD_IS_M55
obj-y += y_model/libtensorflow-speech-micro-cm55.a
obj-y += y_model/libtensorflow-microlite-cm55.a

subdir-ccflags-y += \
    -Iservices/ai_voice/dsp/inc \
    -Iservices/ai_voice/protocol/gva \
    -Iservices/ai_voice/protocol/gva/gsound_target/ \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only/ \
    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
    -Iservices/ai_voice/protocol/gva/protobuf \
    -Iservices/bridge/ \
    -Iservices/ota/ai_ota \
    -Ithirdparty/userapi \
    -Iutils/cqueue \
    -Iutils/retention_ram \
    -Iutils/crc \
    -Iutils/lockcqueue \
    -Iutils/heap \
    -Iapps/anc/inc \
    -Iapps/anc/src \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/src \
    -Iapps/dsp_m55 \
    -Iapps/cross_core_common \
    -Iapps/audioplayers \
    -Iapps/common \
    -Iservices/bt_app \
    -Iservices/audio_manager
endif

endif
