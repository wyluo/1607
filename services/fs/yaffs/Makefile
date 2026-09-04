cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

yaffs_vfs.c_CFLAGS += -finstrument-functions

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)yaffs/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)yaffs/direct/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

subdir-ccflags-y += -DCONFIG_YAFFS_DIRECT -DCONFIG_YAFFS_PROVIDE_DEFS -DCONFIG_YAFFS_DEFINES_TYPES -Dloff_t=off_t

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
        -Iservices/fs \
        -Iservices/fs/yaffs \
        -Iservices/fs/yaffs/yaffs \
        -Iservices/fs/yaffs/direct
