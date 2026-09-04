obj-y :=

CONFIG_FS_PLAT_DRV_BUILD_DEFAULT ?= 1
ifeq ($(CONFIG_FS_PLAT_DRV_BUILD_DEFAULT),1)
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))

obj_c += mtd/ cache/
endif

obj_c += bch/

ifeq ($(AOS_FS_EMMC_CACHE_ENABLE),1)
subdir-ccflags-y += -DFS_EMMC_CACHE_ENABLE
endif

ifeq ($(AOS_FS_SDMMC_CACHE_ENABLE),1)
subdir-ccflags-y += -DFS_SDMMC_CACHE_ENABLE
endif

ifeq ($(EMMC_ENABLE), 1)
obj_c += emmc/
subdir-ccflags-y += -DEMMC_ENABLE
ifeq ($(EMMC_PARTITION_ENABLE), 1)
subdir-ccflags-y += -DEMMC_PARTITION_ENABLE
ifneq ($(AOS_EMMC_PART_NUM),)
subdir-ccflags-y += -DAOS_EMMC_PART_NUM=$(AOS_EMMC_PART_NUM)
endif
endif
endif

ifeq ($(SDMMC_ENABLE), 1)
obj_c += sdemmc/
subdir-ccflags-y += -DSDMMC_ENABLE
ifeq ($(SDMMC_PARTITION_ENABLE), 1)
subdir-ccflags-y += -DSDEMMC_PARTITION_ENABLE
ifneq ($(AOS_SDMMC_PART_NUM),)
subdir-ccflags-y += -DAOS_SDMMC_PART_NUM=$(AOS_SDMMC_PART_NUM)
endif
endif
endif

ifeq ($(USBHOST_MASS_ENABLE), 1)
subdir-ccflags-y += -DUSBHOST_MASS_ENABLE
obj_c += usbhost_mass/
endif

ifeq ($(NANDFLASH_SUPPORT), 1)
subdir-ccflags-y += -DNANDFLASH_SUPPORT

#partition conf def
ifneq ($(AOS_NAND_PART_NUM),)
subdir-ccflags-y += -DAOS_NAND_PART_NUM=$(AOS_NAND_PART_NUM)
endif
ifneq ($(AOS_NANDPART1_BLOCK_NUM),)
subdir-ccflags-y += -DAOS_NANDPART1_BLOCK_NUM=$(AOS_NANDPART1_BLOCK_NUM)
endif
ifneq ($(AOS_NANDPART2_BLOCK_NUM),)
subdir-ccflags-y += -DAOS_NANDPART2_BLOCK_NUM=$(AOS_NANDPART2_BLOCK_NUM)
endif
ifneq ($(AOS_NANDPART3_BLOCK_NUM),)
subdir-ccflags-y += -DAOS_NANDPART3_BLOCK_NUM=$(AOS_NANDPART3_BLOCK_NUM)
endif
ifneq ($(AOS_NANDPART4_BLOCK_NUM),)
subdir-ccflags-y += -DAOS_NANDPART4_BLOCK_NUM=$(AOS_NANDPART4_BLOCK_NUM)
endif

#nandflash yaffs begin
ifeq ($(NANDFLASH_MTD_YAFFS_ENABLE), 1)
subdir-ccflags-y += -DNANDFLASH_MTD_YAFFS_ENABLE
endif

ifeq ($(NANDFLASH_MTD_YAFFS_PARTITION_ENABLE),1)
subdir-ccflags-y += -DNANDFLASH_MTD_YAFFS_PARTITION_ENABLE
endif #NANDFLASH_MTD_YAFFS_PARTITION_ENABLE
#nandflash yaffs end

#nandflash dhara-cache begin
ifeq ($(NANDFLASH_MTD_ENABLE), 1)
subdir-ccflags-y += -DNANDFLASH_MTD_ENABLE
ifeq ($(NANDFLASH_MTD_PARTITION_ENABLE), 1)
subdir-ccflags-y += -DNANDFLASH_MTD_PARTITION_ENABLE
else ifeq ($(NANDFLASH_MTD_MULTIPLE_ENABLE), 1)
subdir-ccflags-y += -DNANDFLASH_MTD_MULTIPLE_ENABLE
endif
endif
#nandflash dhara-cache end

#nandflash dhara begin
ifeq ($(NANDFLASH_PARTITION_ENABLE),1)
subdir-ccflags-y += -DNANDFLASH_PARTITION_ENABLE
endif #NANDFLASH_PARTITION_ENABLE
#nandflash dhara end

endif #NANDFLASH_SUPPORT

#NOR_FLASH_BEGIN
#FLASH_BASE
ifeq ($(call value_zero,$(NORFLASH_FS_SIZE)),n)
subdir-ccflags-y += -DNORFLASH_FS_ADDR=$(NORFLASH_FS_ADDR) -DNORFLASH_FS_SIZE=$(NORFLASH_FS_SIZE)
endif

#FLASH1_CTL_BASE
ifeq ($(call value_zero,$(NORFLASH1_FS_SIZE)),n)
subdir-ccflags-y += -DNORFLASH1_FS_ADDR=$(NORFLASH1_FS_ADDR) -DNORFLASH1_FS_SIZE=$(NORFLASH1_FS_SIZE)
endif

#FLASH2_CTL_BASE
ifeq ($(call value_zero,$(NORFLASH2_FS_SIZE)),n)
subdir-ccflags-y += -DNORFLASH2_FS_ADDR=$(NORFLASH2_FS_ADDR) -DNORFLASH2_FS_SIZE=$(NORFLASH2_FS_SIZE)
endif
#NOR_FLASH_END


obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
        -Iservices/fs/ \
        -Iservices/fs/plat_drv

subdir-ccflags-y += \
        -Iservices/fs/plat_drv/cache/
