PATH_CUR := $(dir $(lastword $(MAKEFILE_LIST)))

INCLUDES += -I$(PATH_CUR)

SRCS += app_xplay.c

INCLUDES += -Inet/net_music/xplay/$(XPLAY_VERSION)/platform/flash
INCLUDES += -Inet/net_music/xplay/$(XPLAY_VERSION)/platform

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
obj-y += $(OBJS)

ccflags-y := $(INCLUDES) $(DEFS)
