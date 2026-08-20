cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

export CFLAGS_DDRC :=

ifeq ($(DDR_OFF_CHIP),1)
CFLAGS_DDRC += -DDDR_OFF_CHIP
else
CFLAGS_DDRC += -DDDR_ON_CHIP
endif

ifeq ($(DDR_DEBUG),1)
CFLAGS_DDRC += -DDDR_DEBUG
endif

ifneq ($(DDRPLL_MHZ),0)
CFLAGS_DDRC += -DDDRPLL_MHZ=$(DDRPLL_MHZ)
endif

ccflags-y += $(CFLAGS_DDRC)

subdir-ccflags-y += -I$(DDR_DIR_TOP)/inc \
					-Iplatform/drivers/ana
