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
ifeq ($(WFROM_VER),1)
$(obj)/slave_code.o : $(ROM_DIR)/fmacfw_patch.bin
else
$(obj)/slave_code.o : $(ROM_DIR)/fmacfw_patch_v2.bin
endif
endif
endif

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
obj-y := $(filter-out wifi_rf_drv_hardware.o,$(obj-y))

ifeq ($(WIFI_RF_TEST), 1)
obj-y += rf_uart_cmd/
endif

ifeq ($(WIFI_CALI_ENABLE), 1)
obj-y += rf_cali_v1/
endif

obj-y += rf_drv/

AFLAGS_slave_code.o += -I$(ROM_DIR)

subdir-ccflags-y += -Iplatform/drivers/ana/ -Iplatform/drivers/ana/$(CHIP)/ -Iplatform/drivers/wifi/ \
		-Iplatform/hal/$(CHIP)/ -Iplatform/drivers/cp_accel/ -Iutils/hexdump/ -Iutils/crc/ -Iplatform/cmsis/ \
		-Iutils/heap/ -Iutils/hwtimer_list

subdir-ccflags-y += -DWIFI_STACK_VER=$(WIFI_STACK_VER)
ifeq ($(WIFI_PD_SLEEP),1)
subdir-ccflags-y += -DWIFI_PD_SLEEP
endif

KBUILD_CPPFLAGS += -Werror
KBUILD_CFLAGS += -Werror

ifeq ($(WIFI_RF_USE_BTC_APB_EN),1)
subdir-ccflags-y += -DWIFI_RF_USE_BTC_APB_EN
endif
