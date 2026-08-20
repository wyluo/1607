cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := flash.o
obj-y += partition_conf.o

# obj-y += littlefs_vfs.o
obj-y += dirent.o
obj-y += lfs_eshell.o

ccflags-y += \
    -Iplatform/drivers/ \
    -Ithirdparty/littlefs/flash_partition
