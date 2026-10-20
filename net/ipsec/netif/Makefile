cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(NUTTX_BUILD),1)
subdir-ccflags-y += \
			 -Iinclude/rtos/nuttx/ \
			 -I$(NUTTX_ROOT)/libs/libxx/libcxxabi/include \
			 -I$(NUTTX_ROOT)/../frameworks/kvdb/include \
			 -I$(NUTTX_ROOT)/../external/zlib/ \
			 -I$(NUTTX_ROOT)/../external/opus/opus/src \
			 -I$(NUTTX_ROOT)/../external/opus/opus/include/ \
			 -I$(NUTTX_ROOT)/../external/opus/opus/celt \
			 -I$(NUTTX_ROOT)/../apps/include/ \
			 -I$(NUTTX_ROOT)/../nuttx/include/ \
			 -Inet/ipsec/include/ \
			 -Inet/ipsec/include/ipsec/ \
			 -Iplatform/hal/ \
			 -Inet/ipsec/include/netif/
else
subdir-ccflags-y += -Irtos/liteos/liteos_m/ \
			 -Iinclude/rtos/freertos/ \
			 -I$(LWIP_ROOT)/src/include/ \
			 -I$(LWIP_ROOT)/src/include/lwip/arch/ \
			 -I$(LWIP_ROOT)/src/include/lwip/priv/ \
			 -Iutils/encrypt/ \
			 -Inet/ipsec/include/ \
			 -Inet/ipsec/include/ipsec/ \
			 -Inet/ipsec/include/netif/
endif