cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

ifneq ($(OTA_BARE_BOOT),1)
obj-y += ../../platform/main/startup_main.S

ifeq ($(BOOT_LOADER_ENTRY_HOOK),1)
asflags-y += -DBOOT_LOADER_ENTRY_HOOK
endif
ifeq ($(BOOT_LOADER_PRE_INIT_HOOK),1)
asflags-y += -DBOOT_LOADER_PRE_INIT_HOOK
endif
ifeq ($(BOOT_LOADER_POST_INIT_HOOK),1)
asflags-y += -DBOOT_LOADER_POST_INIT_HOOK
endif
ifeq ($(NO_NVIC_INIT),1)
asflags-y += -DNO_NVIC_INIT
endif
ifeq ($(NO_BOOT_INIT),1)
asflags-y += -DNO_BOOT_INIT
endif
ifeq ($(NO_SYSTEM_INIT),1)
asflags-y += -DNO_SYSTEM_INIT
endif
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y +=  \
	-Iutils/boot_struct \

CFLAGS_ota_boot_remap.o += \
	-DOTA_BOOT_OFFSET=$(OTA_BOOT_OFFSET) \
	-DOTA_BOOT_SIZE=$(OTA_BOOT_SIZE) \
	-DOTA_CODE_OFFSET=$(OTA_CODE_OFFSET) \
	-DOTA_REMAP_OFFSET=$(OTA_REMAP_OFFSET)

ifeq ($(OTA_BARE_BOOT),1)
CFLAGS_ota_boot_remap.o += -DOTA_BARE_BOOT
ifeq ($(BOOT_LOADER_ENTRY_HOOK),1)
CFLAGS_ota_boot_remap.o += -DBOOT_LOADER_ENTRY_HOOK
endif
endif

ifneq ($(DEBUG_PORT),)
CFLAGS_ota_boot_remap.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(OTA_BOOT_TO_DUAL_CHIP),1)
CFLAGS_ota_boot_remap.o += -DOTA_BOOT_TO_DUAL_CHIP
endif

ifeq ($(OTA_BOOT_REMAP_SWAP),1)
CFLAGS_ota_boot_remap.o += -DOTA_BOOT_REMAP_SWAP
endif

ifeq ($(FLASH_DEC_ENABLE),1)
CFLAGS_ota_boot_remap.o += -DFLASH_DEC_ENABLE
endif

ifneq ($(FLASH_DEC_OFFSET),)
CFLAGS_ota_boot_remap.o += -DFLASH_DEC_OFFSET=$(FLASH_DEC_OFFSET)
endif # FLASH_DEC_OFFSET

ifneq ($(FLASH_DEC_SIZE),)
CFLAGS_ota_boot_remap.o += -DFLASH_DEC_SIZE=$(FLASH_DEC_SIZE)
endif # FLASH_DEC_SIZE

ifeq ($(FLASH_DEC_ENABLE),1)

ifeq ($(FLASH_DEC_OFFSET),)
$(error FLASH_DEC_OFFSET should be set along with FLASH_DEC_ENABLE)
endif

ifeq ($(FLASH_DEC_SIZE),)
$(error FLASH_DEC_SIZE should be set along with FLASH_DEC_ENABLE)
endif

endif # FLASH_DEC_ENABLE