cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc -Inet/include/  -Inet/include/byteorder  -Inet/include/linux  -Inet/include/unaligned
ccflags-y += -Inet/ -Inet/mac80211 -Inet/core -Inet/lib -Inet/net_os -Inet/security

ccflags-y += \
        -Inet/cJSON
