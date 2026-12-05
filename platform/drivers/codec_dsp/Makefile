cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(CHIP_SUBTYPE),best1402)
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S $(cur_dir)$(CHIP_SUBTYPE)/*.c $(cur_dir)$(CHIP_SUBTYPE)/*.cpp $(cur_dir)$(CHIP_SUBTYPE)/*.S))
else
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S $(cur_dir)$(CHIP)/*.c $(cur_dir)$(CHIP)/*.cpp $(cur_dir)$(CHIP)/*.S))
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y := \
    $(CODEC_DSP_INCLUDES) \
    $(NN_INCLUDES) \
    -I$(APPS_DIR)/common \
    -Iservices/nv_section/aud_section \
    -Iservices/nv_section/include \
    -Iplatform/hal/best1700 \
    -Iplatform/drivers/ana \
    -Imultimedia/algorithms/src/speech/src/process/common/inc \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iutils/heap \
    -Iutils/hwtimer_list \
    -Iutils/crc32

ifeq ($(USB_AUDIO_APP),1)
CFLAGS_fir_process_$(CHIP).o += -DFIR_USE_IRQ -DFIR_USE_PINGPONG
endif

ifeq ($(CHIP_SUBTYPE),best1402)
ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_anc_process_$(CHIP_SUBTYPE).o += -D__AUDIO_RESAMPLE__
CFLAGS_psap_process_$(CHIP_SUBTYPE).o += -D__AUDIO_RESAMPLE__
CFLAGS_sidetone_process_$(CHIP_SUBTYPE).o += -D__AUDIO_RESAMPLE__
endif
else
ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_anc_process_$(CHIP).o += -D__AUDIO_RESAMPLE__
CFLAGS_psap_process_$(CHIP).o += -D__AUDIO_RESAMPLE__
CFLAGS_sidetone_process_$(CHIP).o += -D__AUDIO_RESAMPLE__
endif
endif

ifeq ($(HW_DAC_IIR_EQ_PROCESS),1)
CFLAGS_anc_cfg.o += -D__HW_DAC_IIR_EQ_PROCESS__
endif
ifeq ($(HW_IIR_EQ_PROCESS),1)
CFLAGS_anc_cfg.o += -D__HW_IIR_EQ_PROCESS__
endif
ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_anc_cfg.o += -D__AUDIO_RESAMPLE__
endif
ifeq ($(PSAP_APP),1)
CFLAGS_anc_cfg.o += -DPSAP_APP
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_eq_cfg.o += -D__AUDIO_RESAMPLE__
endif

ANC_DRIVER_OLD ?= 1
ifneq ($(ANC_DRIVER_OLD),1)
# New ANC driver implementation add here.
DRIVER_SUPPORTED_CHIPS := best1702
ifneq ($(filter $(CHIP),$(DRIVER_SUPPORTED_CHIPS)),)
obj-y := $(filter-out $(CHIP)/anc_process_$(CHIP).o,$(obj-y))
obj-y += $(CHIP)/anc/
endif
endif

ANC_FIR_ZERO_CROSS ?= 1
ifeq ($(ANC_FIR_ZERO_CROSS),1)
CFLAGS_anc_process_best1605.o += -DANC_FIR_ZERO_CROSS
CFLAGS_anc_fir_coeff_config_best1605.o += -DANC_FIR_ZERO_CROSS
endif