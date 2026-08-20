
include config/programmer/target.mk

ifneq ($(filter best1600 best1603,$(CHIP)),)
KBUILD_CPPFLAGS += -D__SYS_AS_MAIN__
endif

KBUILD_CPPFLAGS += -DNO_TRUSTZONE

export POWER_MODE   ?= DIG_DCDC

export PMU_FULL_INIT ?= 1

core-y += tests/programmer_ext/bt_calib/ utils/cqueue/ platform/drivers/bt/

#KBUILD_CPPFLAGS += -DBT_CALIB

MAX_TOOL_MSG_DATA_LEN ?= 255
ifneq ($(MAX_TOOL_MSG_DATA_LEN),)
KBUILD_CPPFLAGS += -DMAX_TOOL_MSG_DATA_LEN=$(MAX_TOOL_MSG_DATA_LEN)
endif

KBUILD_CPPFLAGS += -Iplatform/drivers/bt -Iutils/cqueue -Iplatform/drivers/ana

