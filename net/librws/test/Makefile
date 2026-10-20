cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
    -Inet/librws/include/ \
    -I$(LWIP_ROOT)/src/include/$(POSIX_PATH)/  \
    -I$(LWIP_ROOT)/src/include/  \
    -I$(LWIP_ROOT)/src/include/lwip/arch/  \
    -I$(LWIP_ROOT)/src/include/ipv4/  \
    -I$(LWIP_ROOT)/src/include/ipv6/  \
    -I$(LWIP_ROOT)/src/include/lwip/  \
    -Inet/include/linux/ \
    -Iservices/dlna/cgdevicelayer/include/cybergarage/util/ \
    -Iservices/dlna/adaplayer/common/src/ \
    -Inet/ \
    -Inet/mbedtls/include \
    -Inet/mbedtls_client/ \
    -Irtos/rhino/kernel/include/

ifeq ($(NET_MBEDTLS_SUPPORT),1)
ccflags-y += -DCG_USE_MBEDTLS
endif

