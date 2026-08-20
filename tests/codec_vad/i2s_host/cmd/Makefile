cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ifneq ($(HOST_CFG_FLAGS),)
ccflags-y += $(HOST_CFG_FLAGS)
endif

ccflags-y += \
	-I$(HOST_TOPDIR)/inc \
	-I$(HOST_TOPDIR)/audio \
	-I$(HOST_TOPDIR)/cmd \
	-I$(HOST_TOPDIR)/host \
	-I$(HOST_TOPDIR)/device \
	-I$(HOST_TOPDIR)/device/inc \
	-I$(HOST_TOPDIR)/device/$(DEVICE_NAME_STR) \
	-I$(HOST_TOPDIR)/term \
	-I$(HOST_TOPDIR)/test \
	-I$(HOST_TOPDIR)/transport \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/codec \
	-Iservices/audioflinger \


