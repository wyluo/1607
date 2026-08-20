cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += helper.o

subdir-ccflags-y += -Iplatform/hal \
		    -Iutils/cqueue \
		    -Iservices/openamp/open-amp/apps/machine/bes/

