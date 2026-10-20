cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ifeq ($(SDIO_DOWNLOAD_FW),1)
obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj-y += $(obj_s:.S=.o)
endif

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc
ccflags-y += -Inet/wifi -Inet/utils -I-Inet/wifi/$(CHIP)
