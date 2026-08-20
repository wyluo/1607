cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
SRCS:=
obj_s :=
obj_cpp :=
INCLUDES :=
DEFS :=

SRCS += wifi_section.c
SRCS += wifi_section_conn.c

INCLUDES += -Iutils/crc

ifeq ($(XPLAY_INFO_IN_FLASH),1)
DEFS += -DXPLAY_INFO_IN_FLASH
SRCS += wifi_section_xplay.c
endif

ifeq ($(MALINKER_INFO_IN_FLASH),1)
DEFS += -DMALINKER_INFO_IN_FLASH
SRCS += wifi_section_malinker.c
endif

ifeq ($(NAN_INFO_IN_FLASH), 1)
DEFS += -DNAN_INFO_IN_FLASH
SRCS += wifi_section_nan.c
endif

export WIFI_SECTION_FLUSH_EXECUTION_INTERVAL_MS ?= 1200000
DEFS += -DWIFI_SECTION_FLUSH_EXECUTION_INTERVAL_MS=$(WIFI_SECTION_FLUSH_EXECUTION_INTERVAL_MS)

export WIFI_SECTION_ASYNC_FLUSH_CONFIRM_TIME_MS ?= 5000
DEFS += -DWIFI_SECTION_ASYNC_FLUSH_CONFIRM_TIME_MS=$(WIFI_SECTION_ASYNC_FLUSH_CONFIRM_TIME_MS)

ifeq ($(NORFLASH_API_FLUSH_IN_SLEEP_HOOK),1)
DEFS += -DNORFLASH_API_FLUSH_IN_SLEEP_HOOK
endif

obj-y := $(SRCS:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := $(INCLUDES) $(DEFS)
