cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)net_memory.c))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)net_debug.c))

# ================
# net_build_info.c
# ================
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)net_build_info.c))
CFLAGS_net_build_info.o += -DNET_COMMIT_ID=$(NET_COMMIT_ID)
CFLAGS_net_build_info.o += -DNET_BUILD_DATE=$(NET_BUILD_DATE)

ifneq ($(ARM_CMSE),1)
ifeq ($(HW_CHECKSUM_EN),1)
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)hw_checksum.c))
HW_CHECKSUM_HAL_SUPPORT ?= 0
ifeq ($(HW_CHECKSUM_HAL_SUPPORT),1)
CFLAGS_hw_checksum.o += -DHW_CHECKSUM_HAL_SUPPORT
endif
endif
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)strdup.c))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)mymemcpy.c))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)net_misc.c))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)net_random.c))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)net_system.c))
endif

obj-y := $(obj-y:.c=.o)

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc -Inet/include/  -Inet/include/byteorder  -Inet/include/os  -Inet/include/unaligned
ccflags-y += -Inet/net80211 -Inet/core -Inet/lib -Inet/net_os -Inet/security -Inet/ -Iutils/hwtimer_list -Iutils/hexdump
