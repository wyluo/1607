cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(BT_CLOSE),1)
EXCLUDE_OBJS := bt_rf_test.o
obj-y := $(filter-out $(EXCLUDE_OBJS),$(obj-y))
endif

subdir-ccflags-y += -Iplatform/drivers/ana \
        -Iutils/kfifo \
        -Iplatform/drivers/bt \
        -Iplatform/drivers/bt/$(CHIP)/ \
        -Iplatform/drivers/ana/$(CHIP)/ \
        -Iplatform/drivers/wifi\
        -Iplatform/drivers/wifi/$(CHIP) \
        -Iservices/wifi_app/wifi_console\
        -Iservices/nv_section/factory_section/ \
        -Inet/wifi/ -Iutils/hexdump -Iutils/crc \
        -Iapps/app_eshell


