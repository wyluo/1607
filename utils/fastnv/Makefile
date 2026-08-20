cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iutils/hexdump    \
        -Iapps/key  \
        -Iservices/bt_app   \
        $(BLUETOOTH_ADAPTER_INCLUDES) \
        -Iutils/crc   \
        -Iplatform/drivers/ana \
        -Iplatform/drivers/norflash \
        -Iservices/nv_section/customparam_section

ifeq ($(FLASH_SUSPEND),1)
CFLAGS_fastnv.o += -DFLASH_SUSPEND
endif
