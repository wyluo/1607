cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(RPMSG_ROLE_MASTER),1)
obj-y += rpmsg-ping-bes.o
else
obj-y += rpmsg-echo-bes.o
endif

ccflags-y += -Iplatform/hal \
		    -Iutils/cqueue \
		    -Iservices/openamp/open-amp/apps/machine/bes/

