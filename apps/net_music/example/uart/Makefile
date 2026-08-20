cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

SRCS += app_uart_example.c
SRCS += app_uart_simple.c

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
obj-y += $(OBJS)

INCLUDES += -Inet/net_music/xplay/$(XPLAY_VERSION)/platform/uart
INCLUDES += -Inet/net_music/common/base
INCLUDES += -Iutils/kfifo

ccflags-y += $(INCLUDES)
