cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

export CODEC_DEVICE ?= 1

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
	-I$(HOST_TOPDIR)/device/codec3003/lib \
	-I$(HOST_TOPDIR)/term \
	-I$(HOST_TOPDIR)/test \
	-I$(HOST_TOPDIR)/transport \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/codec \
	-Iservices/audioflinger \

DEVICE_LIB_DIR :=$(HOST_TOPDIR)/device/$(DEVICE_NAME_STR)/lib

ifeq ($(CODEC_DEVICE),1)
mod-bin :=CRC_codec_3008_24p5m.bin
else ifeq ($(CODEC_DEVICE),2)
mod-bin :=CRC_codec_device.bin
endif
mod-dir :=$(DEVICE_LIB_DIR)/

lib-bin := $(mod-dir)$(mod-bin)

ifeq ($(lib-bin),)
$(warning *** Not find device firmware $(mod-bin) in $(DEVICE_LIB_DIR))
$(error To specify device firmware diretory by export DEVICE_LIB_DIR ?)
else
$(info Find device firmware $(mod-bin) in $(DEVICE_LIB_DIR))
endif

ifeq ($(CODEC_DEVICE),1)
obj-y += submod.o
$(obj)/submod.o : $(mod-dir)$(mod-bin)
AFLAGS_submod.o += -Wa,-I$(mod-dir)
else ifeq ($(CODEC_DEVICE),2)
obj-y += submod2.o
$(obj)/submod2.o : $(mod-dir)$(mod-bin)
AFLAGS_submod2.o += -Wa,-I$(mod-dir)
endif
