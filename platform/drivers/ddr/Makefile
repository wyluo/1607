cur_dir :=$(dir $(lastword $(MAKEFILE_LIST)))

export DDR_DIR_TOP := platform/drivers/ddr

ifeq ($(DDR_ENABLE), 1)
obj-y += src/
else
obj-y += ddr_dummy.o

$(obj)/ddr_dummy.o :
	$(call if_changed,cc_dummy)

endif
