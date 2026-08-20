cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-c :=
# obj-c += src/select.c
# obj-c += src/socket.c
obj-c += src/netdb.c
obj-c += src/ipaddr.c

obj-y := $(obj-c:.c=.o)

ccflags-y += \
    -Ilibc_adapter/newlibc/net/include/ \
    -I$(LWIP_ROOT)/src/include/ \
    -Inet/utils
