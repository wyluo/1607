cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

PACK_FS_NAME ?= littlefs

ifeq ($(PACK_FS_SIZE),0)
${error "PACK_FS_SIZE must larger than 0"}
endif
export FS_LOAD_FROM_FLASH ?= 0
ifeq ($(FS_LOAD_FROM_FLASH),1)
ccflags-y += -DFS_LOAD_FROM_FLASH=1
endif
export FS_BLK_SIZE  ?= 4096

obj-y := 
ifeq ($(AIOT_LFS_EN),1)
obj-y += littlefs/vfs_ops.o

ccflags-y += \
    -Iservices/aiot/littlefs/src/ \
    -Iservices/aiot/littlefs/

ccflags-y += -DLFS_BLOCK_SIZE=$(FS_BLK_SIZE)
ccflags-y += -DLFS_BIN_SIZE=$(PACK_FS_SIZE)

CMDGENFSBIN = $(srctree)/tools/mklittlefs -c $1 -d 5 -b $(FS_BLK_SIZE) -s $(PACK_FS_SIZE) $2

      cmd_pack_fs_img = ( $(call create_dir,$(dir $@)) ) && $(call CMDGENFSBIN,$(srctree)/${PACK_FS_PATH},$@)
quiet_cmd_pack_fs_img = PACK    $@

PACK_FS_FILES := $(shell find $(srctree)/${PACK_FS_PATH} -type f)
$(srctree)/out/fs/$(PACK_FS_NAME).bin : ${PACK_FS_FILES}
	$(call if_changed,pack_fs_img)

$(obj)/littlefs/vfs_ops.o : $(srctree)/out/fs/$(PACK_FS_NAME).bin
endif # AIOT_LFS_EN

ifeq ($(PSRAMFS_ENABLE),1)
ifeq ($(FS_LOAD_FROM_FLASH),1)
ccflags-y += -DFLASHFS_BASE=$(FLASHFS_BASE) -DFLASHFS_SIZE=$(FLASHFS_SIZE)
else
obj-y += incbin_fs.o
$(obj)/incbin_fs.o : out/$(T)/$(PACK_FS_NAME).bin
AFLAGS_incbin_fs.o += -DFS_BIN_NAME=$(PACK_FS_NAME).bin -Iout/$(T)/
endif # FS_LOAD_FROM_FLASH

obj-y += load_fs2psram.o
$(obj)/load_fs2psram.o : out/$(T)/$(PACK_FS_NAME).bin

CMDLZMAFILE = $(srctree)/tools/lzma e $1 $2

      cmd_lzma_fs_img = $(call CMDLZMAFILE,$(srctree)/out/fs/$(PACK_FS_NAME).bin,$@)
quiet_cmd_lzma_fs_img = LZMA    $@

      cmd_cp_fs_img = $(call CMDCPFILE,$(srctree)/out/fs/$(PACK_FS_NAME).bin,$@)
quiet_cmd_cp_fs_img = CP    $@

$(srctree)/out/$(T)/$(PACK_FS_NAME).bin : $(srctree)/out/fs/$(PACK_FS_NAME).bin
ifeq ($(LZMA_DECOMP_EN),1)
	$(call if_changed,lzma_fs_img)
else
	$(call if_changed,cp_fs_img)
endif

endif # PSRAMFS_ENABLE
