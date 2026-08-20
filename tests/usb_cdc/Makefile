cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o)
ccflags-y += -Iplatform/hal/ -Iplatform/drivers/ana -Iplatform/drivers/usb/usb_dev/inc -Iutils/hwtimer_list