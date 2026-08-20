cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := lfs_flash.o partition_conf.o
obj-y += lfs_vfs.o

obj-y += src/

ifeq ($(UTILS_ESHELL_EN),1)
obj-y += eshell_littlefs.o
endif

subdir-ccflags-y += \
    -Iplatform/drivers/ \
    -Iservices/aiot/littlefs/src/

# first run cmd ./tools/mklittlefs -c /data -d 5 -b 4096 -p 848 -s 3637248 out/littlefs.bin
