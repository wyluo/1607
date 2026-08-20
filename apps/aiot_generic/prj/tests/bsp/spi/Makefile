cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)


ifeq ($(W25Q_HW), 1)
obj-y += w25q/
endif

ccflags-y += -Iapps/aiot_generic/prj/tests/bsp/ \
             -Iplatform/hal/$(CHIP)/