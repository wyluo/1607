cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj_c:.c=.o)


ifeq ($(PWM_BEEP_HW), 1)
obj-y += passive_beep/
endif

ccflags-y += -Iapps/aiot_generic/prj/tests/bsp/ \
             -Iplatform/hal/$(CHIP)/