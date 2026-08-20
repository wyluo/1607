cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj-y := $(obj-y:.c=.o)


ccflags-y += \
    -Ilibc_adapter/newlibc/fs/include/ \
    -Iservices/aiot/vfs/littlefs/ \
    -Ilibc_adapter/utils/ \
    -Iservices/wifi_app/vfs/littlefs/