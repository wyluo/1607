
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)

INCLUDES += -Inet/net_music/xplay/$(XPLAY_VERSION)/xplay/src
INCLUDES += -Inet/net_music/xplay/$(XPLAY_VERSION)/platform/uart
INCLUDES += -Inet/net_music/common/base
INCLUDES += -Iutils/kfifo
INCLUDES += -Iutils/crc
INCLUDES += -Iservices/aiot/factory
INCLUDES += -Iservices/nv_section/factory_section

ccflags-y += $(INCLUDES)
