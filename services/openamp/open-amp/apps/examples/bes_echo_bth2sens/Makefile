cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(RPMSG_DEMO_MASTER),1)
obj-y += rpmsg-nocopy-ping.o
else
obj-y += rpmsg-nocopy-echo.o
endif

ccflags-y += -Iplatform/hal \
		    -Iutils/cqueue \
		    -Iservices/openamp/rptun \
		    -Iservices/openamp/open-amp/apps/machine/bes/

