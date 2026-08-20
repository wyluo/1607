cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)

ifneq ($(RPMSG_MBOX),)
ccflags-y += -DCHIP_HAS_RPMSG_MBOX -DNO_MBOX_FW -DCONFIG_$(subst best,BEST,$(CHIP))_RPMSG_MBOX  -Iplatform/cmsis/inc/
endif
