cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o)

subdir-ccflags-y += -Irtos/liteos/liteos_m/ \
			 -Iinclude/rtos/freertos/ \
			 -I$(LWIP_ROOT)/src/include/ \
			 -I$(LWIP_ROOT)/src/include/lwip/arch/ \
			 -Iutils/encrypt/ \
			 -Inet/ipsec/include/ \
			 -Inet/ipsec/include/ipsec/ \
			 -Iplatform/hal/ \
			 -Inet/ipsec/include/netif/