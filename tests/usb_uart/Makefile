cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += ../../platform/main/startup_main.S
obj-y += ../../tests/anc_usb/safe_queue.c

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
    -Iplatform/drivers/usb/usb_dev/inc \
    -Itests/rom -Iutils/hwtimer_list \
    -Iplatform/drivers/ana \
    -Itests/anc_usb

ifneq ($(PERIPH_PLL_FREQ),)
ccflags-y += -DPERIPH_PLL_FREQ=$(PERIPH_PLL_FREQ)
endif

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif
