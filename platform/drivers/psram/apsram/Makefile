cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj-y := $(obj-y:.c=.o)

CFLAGS_APSRAM :=

ifneq ($(filter 1 2,$(CHIP_APSRAM_CTRL_VER)),)
APSRAM_CLASSIFY ?= SCAN
else
APSRAM_CLASSIFY ?= DDRV
endif

CFLAGS_APSRAM += -DAPSRAM_CLASSIFY_$(APSRAM_CLASSIFY)

CFLAGS_APSRAM += -DCHIP_APSRAM_CTRL_VER=$(CHIP_APSRAM_CTRL_VER)

ifneq ($(APSRAM_SPEED),)
CFLAGS_APSRAM += -DAPSRAM_SPEED=$(APSRAM_SPEED)
endif

ifeq ($(FPGA),1)
CFLAGS_APSRAM += -DFPGA
endif

ifeq ($(SIMU),1)
CFLAGS_APSRAM += -DSIMU
endif

ifeq ($(APSRAM_DEBUG),1)
CFLAGS_APSRAM += -DAPSRAM_DEBUG
endif

ifeq ($(APSRAM_X128_MODE),1)
CFLAGS_APSRAM += -DAPSRAM_X128_MODE
endif

ifeq ($(APSRAM0_CTRL_ONLY),1)
CFLAGS_APSRAM += -DAPSRAM0_CTRL_ONLY
endif

ifeq ($(APSRAM_32M_MODE),1)
CFLAGS_APSRAM += -DAPSRAM_32M_MODE
else ifeq ($(APSRAM_64M_MODE),1)
CFLAGS_APSRAM += -DAPSRAM_64M_MODE
else ifeq ($(APSRAM_128M_MODE),1)
CFLAGS_APSRAM += -DAPSRAM_128M_MODE
else ifeq ($(APSRAM_256M_MODE),1)
CFLAGS_APSRAM += -DAPSRAM_256M_MODE
endif

ifneq ($(CFLAGS_APSRAM),)
ccflags-y += $(CFLAGS_APSRAM)
endif

ccflags-y += \
	-Iplatform/drivers/psram/apsram/inc \
	-Iplatform/drivers/psram \
	-Iplatform/drivers/ana

