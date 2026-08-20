VERSION_PREFIX := "BES-LHDC-ENC"
VERSION_NUM	   := "5.1.0"
auth_type	   :=


ifneq ($(GEN_LIB), 1)
auth_type += -DHAVE_TEST_KEY
endif

auth_type += -DLICE_KEY_TYPE_KEYPRO -DLHDC_VERIFY_UUID -DVERSION=\"$(VERSION_PREFIX)$(VERSION_NUM)\"


cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

ifneq (,$(findstring dsp_, $(T)))
PLATFORM_NAME := m55
else ifneq (,$(findstring best1600_, $(T)))
PLATFORM_NAME := m33
endif

Lhdcv5en := liblhdcv5-enc

$(Lhdcv5en)-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
LIB_BIN_DIR := thirdparty/lib/audio_codec/liblhdcv5-enc

obj-y += $(Lhdcv5en).a

subdir-ccflags-y += -Iplatform/hal \
					-Iconfig \
					-Iapps/audioplayers \
					-Imbed/api \
					-Iplatform/cmsis/inc \
					-Iapps/audioplayers \
					-Iutils/heap \
					-Iservices/bt_app \
					-Iservices/lhdcencode/inc \
					-Iservices/bt_if/inc \
					-Iservices/bt_if_enhanced/inc \
					-Iservices/nv_section/factory_section \
					-Ithirdparty/audio_codec_lib/liblhdcv5-enc/inc \
					$(CMSIS_DSP_INCLUDE) \
					-Iinclude/cmsis_dsp
