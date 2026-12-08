cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y := -Iplatform/hal -Iplatform/cmsis/inc
ccflags-y += -Inet/net_os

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
