#lhdc_obj := src/


ifneq (,$(findstring dsp_, $(T)))
PLATFORM_NAME := m55
else
PLATFORM_NAME := m33
endif

ifneq (,$(findstring 1700, $(CHIP)))
ifneq (,$(findstring cp_subsys, $(T)))
PLATFORM_NAME := m55
endif
endif

ifneq (,$(findstring 1702, $(CHIP)))
ifneq (,$(findstring cp_subsys, $(T)))
PLATFORM_NAME := m55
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


