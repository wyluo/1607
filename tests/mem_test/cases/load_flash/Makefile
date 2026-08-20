cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

FLASH_TEST_BIN_NAME ?= noapp_test
$(obj)/load_flash_bin.o : out/$(FLASH_TEST_BIN_NAME)/$(FLASH_TEST_BIN_NAME).bin
AFLAGS_load_flash_bin.o += -DFLASH_TEST_BIN_NAME=$(FLASH_TEST_BIN_NAME).bin -Iout/$(FLASH_TEST_BIN_NAME)
ccflags-y += -DMTEST_LOAD_FLASH_BIN