cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/*/*.s))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/*/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/*/*.cpp))

OTA_BOOT_LIB_NAME := ota_boot

$(OTA_BOOT_LIB_NAME)-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += $(OTA_BOOT_LIB_NAME).a

ifeq ($(RTOS),1)
ccflags-y += -DRTOS
endif

ifneq ($(FLASH_FILL),)
ccflags-y += -DFLASH_FILL=$(FLASH_FILL)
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
    -Iutils/heap    \
	-Iservices/nv_section/factory_section \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/overlay \
	-Iservices/osif \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/ana \
    -Iplatform/hal \
	-Itests/ota_boot/inc \
    -Iutils/hwtimer_list \
	-Iutils/cqueue \
	-Iutils/retention_ram \
	-Iplatform/hal/best1000 \
	-Iplatform/drivers/norflash \
	-Iutils/boot_struct/ \
	-Imbed/api/

