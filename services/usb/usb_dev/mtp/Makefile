cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_cpp:.cpp=.o)

MTP_LIB_NAME := libmtp

$(MTP_LIB_NAME)-y := $(src_obj)

obj-y :=  $(MTP_LIB_NAME).a

ifeq ($(MTP_SPEED_TEST),1)
KBUILD_CPPFLAGS += -DMTP_SPEED_TEST
endif

ccflags-y += \
        -Iutils/list \
        -Iplatform/drivers/usb/usb_dev/inc \
        -Iplatform/drivers/usb/usb_dev/cfg/os_port\
        -Iservices/fs
