cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

export RPMSG_DEMO_MASTER ?= 1
ifeq ($(RPMSG_DEMO_MASTER),1)
subdir-ccflags-y += -DRPMSG_DEMO_MASTER
endif
obj-y += rpmsg_demo.o

ccflags-y += -Iplatform/hal \
		    -Iutils/cqueue \
		    -Iservices/openamp/open-amp/apps/machine/best2003/

