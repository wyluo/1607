cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

NO_PSRAM_DRIVER := 0
ifeq ($(CHIP_HAS_APSRAM)-$(APSRAM_ENABLE),1-1)
obj-y += apsram/
ifeq ($(APSRAM_USE_PSRAM_CFG),1)
NO_PSRAM_DRIVER := 1
endif
endif

ifneq ($(NO_PSRAM_DRIVER),1)
ifeq ($(CHIP_HAS_PSRAM)-$(PSRAM_ENABLE),1-1)
ifeq ($(CHIP_PSRAM_CTRL_VER),6)
obj-y += psram_best1700/
else ifeq ($(filter 1 2 3 4 5 7 8,$(CHIP_PSRAM_CTRL_VER)),)
obj-y += psram/
else
obj-y += psram_dummy.o

$(obj)/psram_dummy.o :
	$(call if_changed,cc_dummy)

endif
endif
endif
