cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(BTHCI_DEBUG),1)
subdir-ccflags-y += -DBTHCI_DEBUG
endif

ifeq ($(BT_RF_TEST_MODULE),1)
subdir-ccflags-y += -DBT_RF_TEST_MODULE
endif

ifeq ($(HCI_UART_USE_CTSRTS),1)
subdir-ccflags-y += -DHCI_UART_USE_CTSRTS
endif

ifeq ($(BTHCI_H5_ENABLE),1)
subdir-ccflags-y += -DBTHCI_H5_ENABLE
endif

ifneq ($(DEBUG_PORT),)
subdir-ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifdef HCI_UART_BAUD_RATE
ifneq ($(HCI_UART_BAUD_RATE),0)
subdir-ccflags-y += -DHCI_UART_BAUD_RATE=$(HCI_UART_BAUD_RATE)
endif
endif

subdir-ccflags-y += -Iutils/cqueue \
				-Iutils/eshell \
				-Iutils/list \
				-Iplatform/drivers/ana \
				-Iplatform/drivers/bt \
				-Iplatform/drivers/bt/$(CHIP)\
				-Iplatform/hal/$(CHIP)\
				-Iservices/bes_bth_api/bt_api/common \
				-Iservices/nv_section/factory_section


ifeq ($(USE_CALIB_DATA),1)
subdir-ccflags-y += -Iservices/nv_section
endif

ifeq ($(USE_CALIB_DATA_FROM_FLASH),1)
subdir-ccflags-y += -Iservices/nv_section/factory_section
endif

ifeq ($(USE_CALIB_DATA_FROM_EFUSE),1)
subdir-ccflags-y += -Iservices/nv_section/factory_efuse
endif

ifeq ($(BTHCI_PWRON_ALLOW_SLEEP),1)
subdir-ccflags-y += -DBTHCI_PWRON_ALLOW_SLEEP
endif

ifeq ($(BT_SLEEP_DISABLE_VPA),1)
subdir-ccflags-y += -DBT_SLEEP_DISABLE_VPA
endif

ifeq ($(CONN_DEV_EVENTY_NOTIFY),1)
subdir-ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv/conn
endif

ifneq ($(filter $(BT_COEX_SUPPORT),$(VALID_BT_COEX_VALUES)),)
subdir-ccflags-y += -Iservices/bt_coex_manager
endif