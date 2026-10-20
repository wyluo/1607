obj_s :=
INCLUDES :=
DEFS :=
SRCS :=
OBJS :=


MALINKER_LIB_NAME := libmalinker

ifneq ($(SDK), 1)

SONGDB_VERSION ?= v2
MALINKER_MONITOR_ENABLE ?= 1
MALINKER_MONITOR_PWRON_ONOFF ?= 1
MALINKER_AUDIO_PIPELINE_ENABLE ?= 0
MALINKER_SUPPORT_SMF ?= 1

##############################	PATH	##############################
CUR := net/malinker


##############################	INCLUDES	##############################
INCLUDES += -Inet/wifi/
INCLUDES += -Inet/net_music/common/base
INCLUDES += -Inet/net_music/common/base/sys
INCLUDES += -Inet/net_music/common/base/net
INCLUDES += -Inet/net_music/common/base/cJSON
INCLUDES += -Inet/net_music/common/base/cmsis_pthread
INCLUDES += -Inet/net_music/common/base/nm_mutex
INCLUDES += -Inet/websvr/v2/api
INCLUDES += -Inet/websvr/v2/core
# services/fs/fs
INCLUDES += -Iservices/fs/fs

INCLUDES += -I$(CUR)/api
INCLUDES += -I$(CUR)/core
INCLUDES += -I$(CUR)/core/common
INCLUDES += -I$(CUR)/core/device
INCLUDES += -I$(CUR)/core/discovery
INCLUDES += -I$(CUR)/core/discovery/ssdp
INCLUDES += -I$(CUR)/core/file
INCLUDES += -I$(CUR)/core/flash
INCLUDES += -I$(CUR)/core/songdb/$(SONGDB_VERSION)
INCLUDES += -I$(CUR)/core/user
INCLUDES += -I$(CUR)/core/shttpd


##############################	DEFS	##############################
DEFS += -g


##############################	SRCS	##############################
#core/common
#core/device
SRCS += core/device/dev.c
SRCS += core/device/low_power.c
#core/discovery
SRCS += core/discovery/ssdp/http_parser.c
SRCS += core/discovery/ssdp/list.c
SRCS += core/discovery/ssdp/search.c
SRCS += core/discovery/ssdp/ssdp.c
SRCS += core/discovery/ssdp/ssdp_packet.c
SRCS += core/discovery/ssdp/device.c
SRCS += core/discovery/ssdp/iterator.c
SRCS += core/discovery/ssdp/ssdp_log.c
SRCS += core/discovery/ssdp/threadpool.c
SRCS += core/discovery/notify.c
# SRCS += core/discovery/discovery.c
#core/file
SRCS += core/file/file.c
#core/flash
SRCS += core/flash/malinker_flash.c
#core/songdb
SRCS += core/songdb/$(SONGDB_VERSION)/songdb_crud.c
SRCS += core/songdb/$(SONGDB_VERSION)/songdb_server.c
SRCS += core/songdb/$(SONGDB_VERSION)/shttpd_songdb.c
#core/monitor
#core/user
SRCS += core/user/user.c
SRCS += core/user/session.c
#core/shttpd
SRCS += core/shttpd/shttpd_common.c
SRCS += core/shttpd/shttpd_logger.c
SRCS += core/shttpd/shttpd_file.c
SRCS += core/shttpd/shttpd_utils.c
SRCS += core/shttpd/shttpd_user.c
#core
SRCS += core/malinker_shttpd.c
SRCS += core/malinker_server.c
#api
SRCS += api/malinker.c
# #eshell
SRCS += eshell/eshell_malinker_cmd.c
#test


ifeq ($(MALINKER_MONITOR_ENABLE), 1)
DEFS += -DMALINKER_MONITOR_ENABLE
INCLUDES += -I$(CUR)/core/monitor
SRCS += core/monitor/net_monitor.c
SRCS += core/monitor/monitor_server.c
ifeq ($(MALINKER_MONITOR_PWRON_ONOFF), 1)
DEFS += -DMALINKER_MONITOR_PWRON_ONOFF
endif # MALINKER_MONITOR_PWRON_ONOFF
endif # MALINKER_MONITOR_ENABLE

ifeq ($(WIFI_SECTION_ENABLED), 1)
DEFS += -DWIFI_SECTION_ENABLED
INCLUDES += -Iservices/nv_section/wifi_section
ifeq ($(MALINKER_INFO_IN_FLASH), 1)
DEFS += -DMALINKER_INFO_IN_FLASH
endif # MALINKER_INFO_IN_FLASH
endif # WIFI_SECTION_ENABLED

ifeq ($(MALINKER_AUDIO_PIPELINE_ENABLE), 1)
DEFS += -DMALINKER_AUDIO_PIPELINE_ENABLE
INCLUDES += -I$(CUR)/core/audio_pipeline
obj-y += core/audio_pipeline/
else
ifeq ($(MALINKER_SUPPORT_SMF), 1)
DEFS += -DMALINKER_SUPPORT_SMF
INCLUDES += -I$(CUR)/core/audio_pipeline/decrypter
obj-y += core/audio_pipeline/decrypter/
endif # MALINKER_SUPPORT_SMF
endif # MALINKER_AUDIO_PIPELINE_ENABLE


OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
obj-y += $(OBJS)
$(MALINKER_LIB_NAME)-y := $(obj-y)
endif

obj-y := $(MALINKER_LIB_NAME).a
ccflags-y := $(INCLUDES) $(DEFS)
