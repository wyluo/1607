cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := lib/
ifeq ($(OPENAMP_ECHO_EXAMPLE), 1)
obj-y += apps/examples/bes_echo_bth2m55/
obj-y += apps/examples/bes_echo_bth2sens/
obj-y += apps/examples/bes_echo_bth2hifi4/
endif

ifeq ($(OPENAMP_NO_RPTUN), 1)
obj-y += apps/examples/bes_echo_bth2a7/
obj-y += apps/machine/$(CHIP)/
obj-y += apps/system/generic/machine/bes/
endif

subdir-ccflags-y += -Iplatform/hal \
		    -Iservices/openamp/rptun/include

