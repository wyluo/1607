cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj_c:.c=.o)

obj-y += gpio_out/
obj-y += gpio_irq_key/

ccflags-y += -Iapps/aiot_generic/prj/tests/bsp
ccflags-y += -Iplatform/drivers/ -Iplatform/hal/ -Iplatform/hal/$(CHIP)/