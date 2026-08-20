cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c $(cur_dir)src/*.S))
src_obj := $(src_obj:.c=.o)
src_obj := $(src_obj:.S=.o)

ccflags-y += -Iplatform/drivers/usb3/ -Iplatform/drivers/usb3/usb3_dev/inc

USB_DEV_LIB_NAME := libusb3dev
$(USB_DEV_LIB_NAME)-y := $(src_obj)
obj-y := $(USB_DEV_LIB_NAME).a
