cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

obj-y += dld/

ifeq ($(HOST_CMD),1)
ccflags-y += -DHOST_CMD
endif

ifeq ($(HOST_AUDIO),1)
ccflags-y += -DHOST_AUDIO
endif

ccflags-y += \
	-Iutils/crc \
	-Itests/mem_test \
	-Itests/mem_test/inc \
	-I$(HOST_TOPDIR)/inc \
	-I$(HOST_TOPDIR)/audio \
	-I$(HOST_TOPDIR)/cmd \
	-I$(HOST_TOPDIR)/host \
	-I$(HOST_TOPDIR)/device \
	-I$(HOST_TOPDIR)/device/inc \
	-I$(HOST_TOPDIR)/device/mdev \
	-I$(HOST_TOPDIR)/device/mdev/dld \
	-I$(HOST_TOPDIR)/device/mdev/lib \
	-I$(HOST_TOPDIR)/term \
	-I$(HOST_TOPDIR)/test \
	-I$(HOST_TOPDIR)/transport \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/codec \
	-Iservices/audioflinger \

ifneq ($(HOST_CFG_FLAGS),)
ccflags-y += $(HOST_CFG_FLAGS)
endif

DEVICE_LIB_DIR :=$(HOST_TOPDIR)/device/$(DEVICE_NAME_STR)/lib

mod-bin :=mem_test_boot.bin
mod-bin2 :=mem_test_app.bin
mod-dir :=$(DEVICE_LIB_DIR)/

lib-bin := $(mod-dir)$(mod-bin)

ifeq ($(lib-bin),)
$(warning *** Not find device firmware $(mod-bin) in $(DEVICE_LIB_DIR))
$(error To specify device firmware diretory by export DEVICE_LIB_DIR ?)
else
$(info Find device firmware $(mod-bin) in $(DEVICE_LIB_DIR))
endif

obj-y += submod3.o
$(obj)/submod3.o : $(mod-dir)$(mod-bin)
AFLAGS_submod3.o += -Wa,-I$(mod-dir)

obj-y += submod4.o
$(obj)/submod4.o : $(mod-dir)$(mod2-bin)
AFLAGS_submod4.o += -Wa,-I$(mod-dir)


