cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

ifeq ($(WIFI_STACK_VER), 1)
exclude_file += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*_v2.c))
else
exclude_file += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*_v1.c))
endif

obj_c := $(filter-out $(exclude_file),$(obj_c))

obj-y := $(obj_c:.c=.o)

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc
ccflags-y += -Inet/wifi -Inet/utils -Inet/wifi/$(CHIP)

ifeq ($(SDIO_BRIDGE_ENABLED),1)
subdir-ccflags-y += -Iapps/sdio
endif

ifneq ($(LWIP_MEM_SIZE),)
ccflags-y += -DLWIP_MEM_SIZE=$(LWIP_MEM_SIZE)
endif
