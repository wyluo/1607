cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/main/*.c $(cur_dir)/main/*.cpp $(cur_dir)/main/*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/ota_control/*.c $(cur_dir)/ota_control/*.cpp $(cur_dir)/ota_control/*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/ota_main/*.c $(cur_dir)/ota_main/*.cpp $(cur_dir)/ota_main/*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/ota_me/*.c $(cur_dir)/ota_me/*.cpp $(cur_dir)/ota_me/*.S))

obj-y += ../../platform/main/startup_main.S

obj-y += ota_lib/ \
		 ../../apps/pwl/ \
         ../../apps/common/ \
         ../../utils/hwtimer_list/ \
		 ../../utils/retention_ram/

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(call value_zero,$(SLAVE_BIN_FLASH_OFFSET)),y)
BOOT_LOADER_PRE_INIT_HOOK := 1
endif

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

ccflags-y +=  \
    -Iapps/audioplayers \
    -Iapps/battery \
    -Iapps/common \
    -Iapps/main \
    -Iapps/factory \
    -Iapps/pwl \
    -Iapps/key \
    -Iutils/boot_struct \
    -Iutils/crc \
    -Iutils/heap    \
    -Iutils/lzma    \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/nv_section/factory_section \
    -Iservices/audio_manager/inc \
    -Iservices/resources \
    -Iservices/overlay \
    -Iservices/osif \
    -Iservices/audio_bt \
    -Iservices/audioflinger \
    -Iservices/norflash_api \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/ana \
    -Iplatform/hal \
    -Itests/ota_boot/inc \
    -Iutils/hwtimer_list \
    -Iutils/cqueue \
    -Iutils/lockcqueue \
    -Iutils/hci_transport_if \
    -Iutils/retention_ram \
    -Iplatform/hal/best1000 \
    -Iplatform/drivers/norflash \
    -Iutils/boot_struct \
    -Imbed/api \
    -Iinclude

ifeq ($(RTOS),1)
ccflags-y += -DRTOS
endif

ifneq ($(FLASH_FILL),)
ccflags-y += -DFLASH_FILL=$(FLASH_FILL)
endif

ifeq ($(OTA_BOOT_REMAP_SWAP),1)
ccflags-y += -DOTA_BOOT_REMAP_SWAP
endif

ifneq ($(DEBUG_PORT),)
CFLAGS_main.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif
