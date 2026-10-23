cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += wifi_rf_cmd.o

ifeq ($(RF_DIG_GAIN_USED), 1)
obj-y += wifi_power_offset_cfg.o
endif

ifeq ($(WIFI_RF_TEST_MODULE), 1)
obj-y += factory_mode.o
endif

ifeq ($(UART_DDEMO_TEST), 1)
obj-y += wifi_device_uart.o
endif

ccflags-y +=
