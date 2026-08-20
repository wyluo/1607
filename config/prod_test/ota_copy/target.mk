export SINGLE_WIRE_DOWNLOAD ?= 1
export UNCONDITIONAL_ENTER_SINGLE_WIRE_DOWNLOAD ?= 0

include config/programmer_inflash/target.mk

ifeq ($(USE_MEM_CFG),1)
include $(srctree)/config/$(CHIP)/mem_cfg.mk
endif

core-y += tests/programmer_ext/ota_copy/

ifeq ($(MTEST_BUILTIN),1)
core-y += apps/mem_scan/
export MTEST_BUILTIN_OTA := 1
endif
