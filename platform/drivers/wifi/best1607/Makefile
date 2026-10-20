cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))


ROM_DIR := platform/drivers/wifi/$(CHIP)/rom

ifeq ($(WIFI_FW_RAMRUN),1)
subdir-ccflags-y += -D__WIFI_FW_RAMRUN__
AFLAGS_slave_code.o += -D__WIFI_FW_RAMRUN__
$(obj)/slave_code.o : $(ROM_DIR)/fmacfw.bin
else
ifeq ($(WIFI_FW_PATCH),1)
subdir-ccflags-y += -D__WIFI_FW_PATCH__
AFLAGS_slave_code.o += -D__WIFI_FW_PATCH__
$(obj)/slave_code.o : $(ROM_DIR)/fmacfw_patch.bin
endif
endif

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)


ifeq ($(WIFI_RF_TEST), 1)
obj-y += rf_uart_cmd/
endif

ifeq ($(WIFI_CALI_ENABLE), 1)
obj-y += rf_cali_v1/
endif

obj-y += rf_drv/

AFLAGS_slave_code.o += -I$(ROM_DIR)

ifneq ($(WFRAM_SIZE),)
subdir-ccflags-y += -DWFRAM_SIZE=$(WFRAM_SIZE)
endif

ifneq ($(CONFIG_IGNORE_BLE_REQ_THRES),)
subdir-ccflags-y += -DCONFIG_IGNORE_BLE_REQ_THRES=$(CONFIG_IGNORE_BLE_REQ_THRES)
endif

subdir-ccflags-y += -Iplatform/drivers/ana/ -Iplatform/drivers/ana/$(CHIP)/ -Iplatform/drivers/wifi/ \
    -Iplatform/hal/$(CHIP)/ -Iplatform/drivers/cp_accel/ -Iutils/hexdump/ -Iutils/crc/ -Iutils/heap/ -Iplatform/cmsis/ -Iplatform/drivers/coex/best1607/ \
    -Iplatform/drivers/wifi/best1607/rf_drv/rf_drv_table/

subdir-ccflags-y += -DWIFI_STACK_VER=$(WIFI_STACK_VER)

ifeq ($(PMU_NTC_MONITOR),1)
subdir-ccflags-y += -DPMU_NTC_MONITOR
endif

KBUILD_CPPFLAGS += -Werror
KBUILD_CFLAGS += -Werror
