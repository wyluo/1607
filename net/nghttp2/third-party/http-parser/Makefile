
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
    -Iplatform/hal/\
    -Iplatform/cmsis/inc\
    -Irtos/rtx/TARGET_CORTEX_M/\
    -Inet/net_os/\
    -I$(LWIP_ROOT)/src/include/\
    -I$(LWIP_ROOT)/src/include/lwip/\
    -I$(LWIP_ROOT)/src/include/lwip/arch\
    -I$(LWIP_ROOT)/src/include/ipv4/ \
    -Inet/nghttp2/library/ \
    -Inet/nghttp2/library/includes/
