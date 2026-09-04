obj-y :=

FS_BUILD_DEFAULT ?=  1
ifeq ($(FS_BUILD_DEFAULT),1)
obj-y += inode/ mount/ driver/ conf/ fs/
obj-y += fatfs/ littlefs/ vfs/ nofs/ procfs/
obj-y += partition/

CONFIG_FS_PLAT_DRV_ENABLE ?= 1
endif

ifeq ($(CONFIG_FS_PLAT_DRV_ENABLE),1)
obj-y += plat_drv/
endif

#complie zipfs
ifeq ($(CONFIG_FS_ZIPFS), 1)
obj-y += zipfs/
subdir-ccflags-y += -DCONFIG_FS_ZIPFS
endif

#complie tmpfs
ifeq ($(CONFIG_FS_TMPFS), 1)
obj-y += tmpfs/
subdir-ccflags-y += -DCONFIG_FS_TMPFS
endif

ifeq ($(CONFIG_BES_AOS_NET), 1)
obj-y += socket/
subdir-ccflags-y += -Iservices/fs/socket
AOS_FS_POSIX := 1
subdir-ccflags-y += -DCONFIG_BES_AOS_NET
subdir-ccflags-y += -Inet/lwip_2.1.2/src/include/lwip
endif

#complie yaffs
ifeq ($(CONFIG_FS_YAFFS), 1)
obj-y += yaffs/
subdir-ccflags-y += -DCONFIG_FS_YAFFS
endif

#complie rpmsgfs
ifeq ($(OPENAMP_ENABLE), 1)
obj-y += rpmsgfs/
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

ifeq ($(AOS_FS_USE_HAL_RTC_TIME), 1)
subdir-ccflags-y += -DAOS_FS_USE_HAL_RTC_TIME -Iplatform/drivers/ana
endif

#show all open files fd and path
ifeq ($(CONFIG_AOS_FS_LSOF),1)
subdir-ccflags-y += -DCONFIG_AOS_FS_LSOF
endif

#complie romfs
ifeq ($(CONFIG_FS_ROMFS), 1)
obj-y += romfs/
subdir-ccflags-y += -DCONFIG_FS_ROMFS
endif

ccflags-y += \
        -Iservices/fs
