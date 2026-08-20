cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)
ccflags-y += -Iutils/kfifo
ccflags-y += -Iapps/aiot_generic/prj/tests/bsp/ \
             -Iplatform/hal/$(CHIP)/