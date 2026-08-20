cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(WIFI_IPERF_SUPPORT),1)
ccflags-y += -DWIFI_IPERF_SUPPORT -DIPERF_TEST
endif

ifeq ($(USB_CDC_TEST),1)
ccflags-y += -Itests/usb_cdc
ccflags-y += -DUSB_CDC_TEST
endif

ifeq ($(NO_FLASH_INIT),1)
ccflags-y += -DNO_FLASH_INIT
endif

ccflags-y += -Inet/iperf -Inet/utils -Iservices/nv_section/factory_section

ccflags-y += -Inet/ \
             -Inet/wifi/ \
             -Inet/net_os/ \
             -Inet/include/os/ \
             -Inet/rndis/include/ \

ifeq ($(AIOT_NET_DEBUG),1)
ccflags-y += -Iservices/aiot/net_debug/ -Inet/wifi_stack/v2/drv/rwnx_drv/fullmac/
endif

ifeq ($(BEST2002_BOOT_FOR_DPD),1)
CFLAGS_wifi_test.o += -DBEST2002_BOOT_FOR_DPD
endif
