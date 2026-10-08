#lhdc_obj := src/


ifneq (,$(findstring dsp_, $(T)))
PLATFORM_NAME := m55
else
PLATFORM_NAME := m33
endif

SUPPORTED_CHIPS := 1700 1702 1607
MATCH_CHIP := $(strip $(foreach chip,$(SUPPORTED_CHIPS),$(findstring $(chip),$(CHIP))))

ifneq (,$(findstring cp_subsys, $(T)))
  ifneq (,$(MATCH_CHIP))
    PLATFORM_NAME := m55
	APP_LHDC_LIB_NAME := DSP_M55_libLHDC_V2_V3_V4_4_0_10_3_EDIFIER_KEYPRO_UUID
  endif
endif


APP_LHDC_LIB_NAME := liblhdc-dec_$(PLATFORM_NAME)
$(APP_LHDC_LIB_NAME)-y := $(lhdc_obj)
LIB_BIN_DIR := thirdparty/lib/audio_codec/liblhdc-dec
obj-y += $(APP_LHDC_LIB_NAME).a
subdir-ccflags-y += \
		-Ithirdparty/audio_codec_lib/liblhdc-dec/inc  \
		-Iservices/multimedia/speech/process/common/include \
		-Iservices/bt_app

subdir-ccflags-y += -Wall -Wno-long-long


