cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj_c:.c=.o)



KBUILD_CPPFLAGS += -DCONFIG_I2C_HW

ccflags-y += -Iapps/aiot_generic/prj/tests/bsp/ \
             -Iplatform/hal/$(CHIP)/