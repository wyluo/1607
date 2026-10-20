obj-y      :=
DEFS       :=
SRCS       :=
ccflags-y  :=
CUR        := $(shell pwd)/$(dir $(lastword $(MAKEFILE_LIST)))

DIR_NETMUSIC_BASE := $(CUR)/../../net_music/common/base
DIR_SRC   := $(CUR)/src
DIR_SHTTPD   := $(CUR)/src/shttpd
DIR_TEST    := $(CUR)/test

DEFS += -DNO_SSL
DEFS += -DNO_CGI
DEFS += -DNO_AUTH
DEFS += -DNO_SSI
DEFS += -D_DEBUG
DEFS += -DHAVE_MD5

INCLUDES += -I$(DIR_NETMUSIC_BASE)
INCLUDES += -I$(DIR_NETMUSIC_BASE)/cmsis_pthread
INCLUDES += -I$(DIR_NETMUSIC_BASE)/list
INCLUDES += -I$(DIR_NETMUSIC_BASE)/net
INCLUDES += -I$(DIR_NETMUSIC_BASE)/nm_mutex
INCLUDES += -I$(DIR_NETMUSIC_BASE)/memory
INCLUDES += -I$(DIR_SHTTPD)
INCLUDES += -I$(DIR_SRC)
INCLUDES += -I$(DIR_SRC)/monitor
INCLUDES += -I$(DIR_SRC)/service
INCLUDES += -Inet/lwip_2.1.2/src/include/
INCLUDES += -Inet/lwip_2.1.2/src/include/compat/posix/

NET_WEBSVR_VFILE_SUPPORT ?= 0
ifeq ($(NET_WEBSVR_VFILE_SUPPORT),1)
KBUILD_CPPFLAGS += -DNET_WEBSVR_VFILE_SUPPORT
SRCS += src/shttpd/io_vfile.c
SRCS += test/test_vfile.c
INCLUDES += -I$(DIR_NETMUSIC_BASE)/vfile
INCLUDES += -I$(DIR_NETMUSIC_BASE)/vfile/resource
endif

NET_WEBSVR_FS_SUPPORT ?= 0
ifeq ($(NET_WEBSVR_FS_SUPPORT),1)
SRCS += test/test_dir.c
KBUILD_CPPFLAGS += -DNET_WEBSVR_FS_SUPPORT
ifeq ($(MODULE_KERNEL_STUB),1)
IS_FS_OHOS := 1
else
IS_FS_OHOS := 0
endif
ifeq ($(IS_FS_OHOS),1)
KBUILD_CPPFLAGS += -DIS_FS_OHOS
INCLUDES += -Iliteos/liteos_m/kal/posix/musl/include/
INCLUDES += -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kal/libc/newlib/porting/include/
INCLUDES += -I$(EXTERN_ROOT_PATH)utils/native/lite/include \
               -I$(EXTERN_ROOT_PATH)utils/native/lite/memory/include \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/include/rtos/liteos/liteos_m/kal/cmsis \
               -I$(EXTERN_ROOT_PATH)utils/native/lite/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/arch/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/arch/arm/cortex-m55/gcc/NTZ \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/arch/arm/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/arch/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kernel/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kal/libc/newlib/porting/include \
               -I$(EXTERN_ROOT_PATH)third_party/bounds_checking_function/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kal/posix/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/cpup \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/exchook \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/fs/vfs \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/fs/littlefs \
               -I$(EXTERN_ROOT_PATH)third_party/littlefs \
               -I$(EXTERN_ROOT_PATH)third_party/littlefs/bd \
               -I$(EXTERN_ROOT_PATH)third_party/FatFs/source \
               -I$(EXTERN_ROOT_PATH)third_party/FatFs/adapter \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/fs/fatfs \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/power \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/components/signal \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/utils \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/rtos/liteos/liteos_m \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/rtos/liteos/liteos_m/kal/cmsis \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/platform/cmsis/inc \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/platform/hal \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/platform/drivers/ana \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/services/wifi_app/wifi_console \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/utils/crc32 \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/utils/kfifo \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/net/wifi \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/platform/hal/best2003 \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/display/hal \
               -I$(EXTERN_ROOT_PATH)drivers/peripheral/display/hal \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/display/interface \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/touch \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/touch/include \
               -I$(EXTERN_ROOT_PATH)vendor/bestechnic/1700_display_demo/graphic_config \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/ui \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/gpu \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/key \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/peripheral/key/include \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/utils/hwtimer_list \
               -I$(EXTERN_ROOT_PATH)utils/native/lite/include \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/platform/mipi \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/drivers/misc/flash \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/fs \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/fs/mmc_fs \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/services/watch_ota/bes_ota/inc \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/services/watch_ota/ota_utils \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/platform/drivers/usb/usb_dev/inc \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/utils/list \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/services/mtpfs_port_register \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/log_store_module \
               -I$(EXTERN_ROOT_PATH)third_party/FatFs/adapter \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/ui \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/components/utils/include \
               -I$(EXTERN_ROOT_PATH)base/hiviewdfx/hilog_lite/interfaces/native/innerkits/hilog \
               -I$(EXTERN_ROOT_PATH)base/hiviewdfx/hilog_lite/interfaces/native/innerkits \
               -I$(EXTERN_ROOT_PATH)third_party/bounds_checking_function/include \
               -I$(EXTERN_ROOT_PATH)third_party/bounds_checking_function/include
endif  # IS_FS_OHOS==1
endif  # NET_WEBSVR_FS_SUPPORT==1

SRCS += src/websvr.c
SRCS += src/websvr_api.c

SRCS += src/shttpd/string.c
SRCS += src/shttpd/shttpd.c
SRCS += src/shttpd/log.c
SRCS += src/shttpd/md5.c
SRCS += src/shttpd/port.c
#SRCS += src/shttpd/io_file.c
SRCS += src/shttpd/io_file_emmc.c
SRCS += src/shttpd/io_socket.c
SRCS += src/shttpd/io_emb.c
SRCS += src/shttpd/io_dir.c
SRCS += src/shttpd/compat_unix.c

# SRCS += src/monitor/websvr_monitor.c
# SRCS += src/monitor/websvr_monitor_net.c
# SRCS += src/monitor/websvr_monitor_system.c

SRCS += src/service/websvr_fw_upload.c

SRCS += test/test_main.c
SRCS += test/test_websvr_api.c
SRCS += test/test_websvr.c
# SRCS += test/test_websvr_monitor.c
SRCS += test/test_org.c
SRCS += test/test_filelist.c
SRCS += test/test_init.c
SRCS += test/test_net.c
SRCS += test/test_post_file.c

SRCS += test/service/test_websvr_fw_upload.c

obj-y += $(patsubst %.c,%.o,$(SRCS))

WEBSVR_NAME := websvr_v1
$(WEBSVR_NAME)-y := $(obj-y)
obj-y := $(WEBSVR_NAME).a

ccflags-y += $(DEFS) $(INCLUDES)


