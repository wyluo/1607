cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += ../../../utils/crc/
ccflags-y += -Iutils/crc
ccflags-y += -Iutils/boot_struct
ccflags-y += -Iplatform/hal

ifeq ($(SDIO_DOWNLOAD_DEBUG),1)
CFLAGS_sdio_download.o += -DSDIO_DOWNLOAD_DEBUG
endif
