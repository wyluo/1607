
CFLAGS +=

WEBSVR_NAME := websvr_v2
ifneq ($(SDK), 1)
WEBSVR_FILE_SYS_SUPPORT ?= 0
WEBSVR_VFILE_SUPPORT ?= 0

PATH_WEBSVR  := net/websvr/v2
PATH_NM_BASE := net/net_music/common/base
PATH_NM_COMMON := net/net_music/common

INCLUDES += -I$(PATH_WEBSVR)
INCLUDES += -I$(PATH_WEBSVR)/core
INCLUDES += -I$(PATH_WEBSVR)/service
INCLUDES += -I$(PATH_WEBSVR)/api
INCLUDES += -I$(PATH_WEBSVR)/test
INCLUDES += -I$(PATH_NM_BASE)
INCLUDES += -I$(PATH_NM_BASE)/cmsis_pthread
INCLUDES += -I$(PATH_NM_BASE)/net
INCLUDES += -I$(PATH_NM_BASE)/nm_mutex
INCLUDES += -I$(PATH_NM_BASE)/sys
INCLUDES += -I$(PATH_NM_BASE)/list

ifeq ($(WEBSVR_IS_OHOS_BUILD),1)
INCLUDES += -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/include/rtos/liteos/liteos_m/kal/cmsis \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kernel/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kal/libc/newlib/porting/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/kal/posix/include \
               -I$(EXTERN_ROOT_PATH)kernel/liteos_m/utils \
               -I$(EXTERN_ROOT_PATH)device/soc/bestechnic/bes2700/liteos_m/sdk/bsp/rtos/liteos/liteos_m
WEBSVR_USE_LIBC_FS := 1
endif

SRCS += core/string.c
SRCS += core/shttpd.c
SRCS += core/log.c
SRCS += core/compat_unix.c
SRCS += core/llist.c
SRCS += core/net.c
SRCS += core/worker.c
SRCS += core/http.c
SRCS += core/opt.c
SRCS += core/conn.c

SRCS += core/io_stream.c
SRCS += core/io_socket.c
SRCS += core/io_emb.c

SRCS += core/multipart_parser.c

SRCS += api/websvr.c
SRCS += api/websvr_api.c

SRCS += service/websvr_wificonfig.c
SRCS += service/websvr_webpage.c
SRCS += service/webpage/page.c
SRCS += service/websvr_fw_upload.c

#test
SRCS += test/test_main.c
SRCS += test/test_websvr_api.c
SRCS += test/test_websvr_wificonfig.c
SRCS += test/test_org.c
SRCS += test/test_webpage.c
SRCS += test/test_websvr_fw_upload.c
SRCS += test/test_multipart_parser.c
SRCS += test/test_post_file_html_form.c

SRCS += eshell/eshell_test_websvr.c
SRCS += eshell/eshell_websvr_cmd.c

ifeq ($(WEBSVR_FILE_SYS_SUPPORT), 1)
DEFS += -DWEBSVR_FILE_SYS_SUPPORT
# INCLUDES += services/fs/
SRCS += core/io_dir.c
SRCS += core/io_file_emmc.c
SRCS += api/websvr_post_file.c
SRCS += test/test_post_file_in_emmc.c
WEBSVR_USE_LIBC_FS ?= 0
ifeq ($(WEBSVR_USE_LIBC_FS), 1)
KBUILD_CPPFLAGS += -DWEBSVR_USE_LIBC_FS
endif
endif

ifeq ($(XPLAY_WIFICONFIG_SUPPORT), 1)
DEFS += -DXPLAY_WIFICONFIG_SUPPORT
INCLUDES += -Inet/net_music/xplay/v1/platform/flash
endif

ifeq ($(WEBSVR_VFILE_SUPPORT), 1)
DEFS += -DWEBSVR_VFILE_SUPPORT
SRCS += core/io_vfile.c
SRCS += test/test_vfile.c
INCLUDES += -I$(PATH_NM_BASE)/vfile
INCLUDES += -I$(PATH_NM_BASE)/vfile/resource
INCLUDES += -I$(PATH_NM_COMMON)/nplayer/test
endif

obj-y := $(patsubst %.c,%.o,$(SRCS))
$(WEBSVR_NAME)-y := $(obj-y)
endif

obj-y := $(WEBSVR_NAME).a
subdir-ccflags-y += $(DEFS) $(INCLUDES)
