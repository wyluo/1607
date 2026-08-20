cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

export RPMSG_DEMO_MASTER ?= 1
ifeq ($(RPMSG_DEMO_MASTER),1)
obj-y += rpmsg-nocopy-ping.o
else
obj-y += rpmsg-nocopy-echo.o
endif

ccflags-y += -Iplatform/hal \
		    -Iutils/cqueue \
		    -Iservices/openamp/open-amp/apps/machine/bes/

