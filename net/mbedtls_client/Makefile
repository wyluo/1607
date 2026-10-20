cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc -Inet/include/  -Inet/include/byteorder  -Inet/include/os  -Inet/include/unaligned
ccflags-y += -Inet/ -Inet/wifi_stack/v1/net80211 -Inet/wifi_stack/v1/core -Inet/lib -Inet/security

ccflags-y += \
        -Inet/mbedtls/include/ \
        -I$(LWIP_ROOT)/src/include/$(POSIX_PATH)/  \
        -I$(LWIP_ROOT)/src/include/  \
        -I$(LWIP_ROOT)/src/include/lwip/arch/  \
        -I$(LWIP_ROOT)/src/include/ipv4/  \
        -I$(LWIP_ROOT)/src/include/ipv6/  \
        -I$(LWIP_ROOT)/src/include/lwip/  \
