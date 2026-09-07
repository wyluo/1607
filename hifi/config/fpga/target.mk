CHIP		?= best1501simu

DEBUG		?= 1

FPGA		?= 1

DEBUG_PORT	?= 1

FLASH_CHIP	?= ALL

NOAPP		?= 1

WATCHER_DOG ?= 1

export NO_CMU_INIT ?= 1

export TRACE_GLOBAL_TAG ?= 1

export DUMP_LOG_ENABLE ?= 1

export NOAPP

export XTENSA_CORE := hifi4_bes_asic

ifneq ($(NOSTD),1)

RTOS		?= 0

endif # NOSTD != 1

ifeq ($(MBED)-$(RTOS),1-1)
init-y		:=
core-y		:= platform/
else
init-y		:=
core-y		:= platform/main/ platform/cmsis/ platform/hal/ services/
core-y		+= bsp/ porting/ test/
endif

KBUILD_CPPFLAGS += -Iplatform/cmsis/inc -Iplatform/hal

#lsp config file
export LSP_TARGET += $(KBUILD_SRC)/scripts/lsp/hifi4_bes_fpga

KBUILD_CPPFLAGS +=

KBUILD_CFLAGS +=

# CORE_DUMP ?= 1

