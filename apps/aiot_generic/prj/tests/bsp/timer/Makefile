cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj_c:.c=.o)

ccflags-y += -Iutils/hwtimer_list
ccflags-y += -Iapps/aiot_generic/prj/tests/bsp \
             -Iapps/aiot_generic/ \
             -Iplatform/drivers/ \
             -Iplatform/hal/ \
             -Iplatform/hal/$(CHIP)/