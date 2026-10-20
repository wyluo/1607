cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc -Inet/include/  -Inet/include/byteorder  -Inet/include/linux  -Inet/include/unaligned
ccflags-y += -Inet/ -Inet/mac80211 -Inet/core -Inet/lib -Inet/net_os -Inet/security  -Inet/ftpd

ccflags-y += \
        -Inet/mbedtls/include/ \
        -I$(LWIP_ROOT)/src/include/$(POSIX_PATH)/  \
        -I$(LWIP_ROOT)/src/include/  \
        -I$(LWIP_ROOT)/src/include/lwip/arch/  \
        -I$(LWIP_ROOT)/src/include/ipv4/  \
        -I$(LWIP_ROOT)/src/include/ipv6/  \
        -I$(LWIP_ROOT)/src/include/lwip/

ccflags-y += -Wno-format-overflow
ccflags-y += -Wno-incompatible-pointer-types
ccflags-y += -Wno-restrict
