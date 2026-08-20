cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
               -Iplatform/drivers/fw_linux/drivers/partition/inc \
               -Iplatform/drivers/emmc/host/inc \
               -Iplatform/drivers/emmc/host/card \
               -Iplatform/drivers/emmc/host/core \
               -Iplatform/drivers/emmc/host/hci
