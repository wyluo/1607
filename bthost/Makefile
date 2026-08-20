cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

export BTHOST_CONFIG_PRIVATE := 1
include $(cur_dir)/config.mk

ifeq ($(BUILD_BTH_ROM),1)
obj-y += host/src/stack/
else
obj-y := host/

ifeq ($(BTHOST_MIDDLEWARE),)
obj-y += apps/
else
ifneq ($(BT_FRAMEWORK),)
obj-y += apps/
endif
endif
endif
