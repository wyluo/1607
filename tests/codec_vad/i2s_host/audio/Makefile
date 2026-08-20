cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ifeq ($(HOST_AUDIO_MST),0)
export ACT ?= SLAVE
else
export ACT ?= MASTER
endif
ccflags-y += -DI2S_AUDIO_ITF_$(I2S_AUDIO_ITF)_$(ACT)
ifneq ($(HOST_CFG_FLAGS),)
ccflags-y += $(HOST_CFG_FLAGS)
endif

ccflags-y += \
	-Iutils/crc \
	-I$(HOST_TOPDIR)/inc \
	-I$(HOST_TOPDIR)/audio \
	-I$(HOST_TOPDIR)/cmd \
	-I$(HOST_TOPDIR)/host \
	-I$(HOST_TOPDIR)/device \
	-I$(HOST_TOPDIR)/device/inc \
	-I$(HOST_TOPDIR)/device/codec3003 \
	-I$(HOST_TOPDIR)/term \
	-I$(HOST_TOPDIR)/test \
	-I$(HOST_TOPDIR)/transport \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/codec \
	-Iservices/audioflinger \


ifeq ($(HOST_AUDIO_SKIP_AF_OPEN),1)
ccflags-y += -DHOST_AUDIO_SKIP_AF_OPEN
endif
