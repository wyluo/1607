
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)library/*.c))
obj-c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)library/vauth/*.c))
obj-c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)library/vtls/*.c))

ifneq ($(UTILS_ESHELL_EN),1)
obj-c := $(filter-out eshell_curl.c ,$(obj-c))
endif
obj-y := $(obj-c:.c=.o)

ccflags-y += \
    -Inet/libcurl/include/\
    -Inet/libcurl/library/\
    -Iplatform/hal/\
    -Iplatform/cmsis/inc\
    -Inet/include/\
    -Inet/\
    -Inet/include/\
    -Inet/include/byteorder/\
    -Inet/include/os/\
    -Inet/include/unaligned/\
    -Inet/net80211/\
    -Inet/core/\
    -Inet/net_os/ \
    -Inet/mbedtls/include/

ccflags-y += \
    -DBUILDING_LIBCURL \
    -DHAVE_CONFIG_H \
    -DCURL_STATICLIB 

ifeq ($(NET_MBEDTLS_SUPPORT),1)
ccflags-y += -DUSE_MBEDTLS
endif

ifeq ($(CURL_USE_HAL_TIME), 1)
ccflags-y += -D_CURL_USE_HAL_TIME_
endif

subdir-ccflags-y += -Wno-error