obj-y :=

FS_BUILD_DEFAULT ?=  1
ifeq ($(FS_BUILD_DEFAULT),1)
obj-y += inode/ mount/ driver/ conf/ fs/
obj-y += fatfs/ littlefs/ vfs/ nofs/
obj-y += partition/

CONFIG_FS_PLAT_DRV_ENABLE ?= 1
endif

ifeq ($(CONFIG_FS_PLAT_DRV_ENABLE),1)
obj-y += plat_drv/
endif

ifeq ($(OPENAMP_ENABLE), 1)
obj-y += rpmsgfs/
subdir-ccflags-y += -Iinclude/open-amp
ifeq ($(RPMSGFS_CLIENT), 1)
subdir-ccflags-y += -DBES_AOS_RPMSGFS_CLIENT
endif

ifeq ($(RPMSGFS_SERVER), 1)
subdir-ccflags-y += -DBES_AOS_RPMSGFS_SERVER
endif
endif

ifeq ($(AOS_FS_POSIX), 1)
subdir-ccflags-y += -DAOS_FS_POSIX
endif

ccflags-y += \
        -Iservices/fs
