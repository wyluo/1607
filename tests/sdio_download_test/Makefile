
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifneq ($(filter 1,$(SDIO_HOST_FIRMWARE_TEST) $(SDIO_HOST_PROGRAMMER_TEST)),)
SDIO_BIN_NAME ?= best2002_sdio_ramrun_chip_fw
$(obj)/sdio_host.o : tests/sdio_download_test/$(SDIO_BIN_NAME).bin
AFLAGS_sdio_host.o += -DSDIO_BIN_NAME=$(SDIO_BIN_NAME).bin -Wa,-Itests/sdio_download_test
endif

ifeq ($(SDIO_HOST_FIRMWARE_TEST),1)
#obj-y += ../../utils/crc/
obj-y += ../../platform/drivers/sdio_download/
ccflags-y += -Iplatform/drivers/sdio_download
ccflags-y += -Iutils/crc
ccflags-y += -Iutils/boot_struct
CFLAGS_sdio_host_firmware_test.o += -DSDIO_HOST_FIRMWARE_TEST -Iplatform/drivers/ana
endif

ifeq ($(SDIO_HOST_PROGRAMMER_TEST),1)
obj-y += ../../platform/drivers/sdio_download/
ccflags-y += -Iplatform/drivers/sdio_download
CFLAGS_sdio_host_programmer_test.o += -DSDIO_HOST_PROGRAMMER_TEST
endif

