cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=

obj-y += user_otp_app.c

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iplatform/hal/ -Iservices/norflash_api
