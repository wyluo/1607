
LIB_NAME := libnet_music
src_obj :=
ccflags-y :=

subdir-ccflags-y :=
INCLUDES :=
DEFS :=

export NET_MUSIC_FDKAAC_DEC_SUPPORT ?= 0
export NET_MUSIC_OPENSSL_SUPPORT ?= 0
export AIRPLAY1_SUPPORT ?= 0

ifneq ($(SDK), 1)
ifeq ($(MDNS_SUPPORT),1)
src_obj += mdns/
endif

ifeq ($(DLNA_SUPPORT),1)
NET_MUSIC_FDKAAC_DEC_SUPPORT := 1
DEFS += -DDLNA_SUPPORT
src_obj += dlna/
export DLNA_QPLAY_SUPPORT ?= 1
ifeq ($(DLNA_QPLAY_SUPPORT),1)
DEFS += -DDLNA_QPLAY_SUPPORT
endif # DLNA_QPLAY_SUPPORT
endif # DLNA_SUPPORT

ifeq ($(SPOTIFY_SUPPORT), 1)
src_obj += spotify/
endif

ifeq ($(NECM_SUPPORT), 1)
src_obj += netease_cloudmusic/
endif

ifeq ($(AIRPLAY_SUPPORT), 1)
DEFS += -DAIRPLAY_SUPPORT
NET_MUSIC_FDKAAC_DEC_SUPPORT := 1
export AIRPLAY_TRIGGER_SUPPORT ?= 0
ifeq ($(AIRPLAY_TRIGGER_SUPPORT), 1)
export NET_MUSIC_SINK_TRIGGER_SUPPORT := 1
export NET_MUSIC_SINK_TRIGGER_VERSION := 1
endif
export AIRPLAY_BIS_SUPPORT ?= 0
ifeq ($(AIRPLAY_BIS_SUPPORT), 1)
export NET_MUSIC_SINK_BIS_SUPPORT := 1
endif
src_obj += airplay/
endif

ifeq ($(MIDI_SUPPORT), 1)
src_obj += midi/
DEFS += -DMIDI_SUPPORT
endif

ifeq ($(HTTP_MEDIA_EN), 1)
src_obj += http_media/
else
ifeq ($(HISTREAMER_HTTP_HLS_EN), 1)
src_obj += http_media/
endif
endif

src_obj += project/

ifeq ($(AIRPLAY1_SUPPORT), 1)
src_obj += airplay1/
DEFS += -DAIRPLAY1_SUPPORT
NET_MUSIC_OPENSSL_SUPPORT := 1
endif

ifeq ($(WIFICONFIG_SUPPORT), 1)
src_obj += wificonfig/
endif

ifeq ($(NET_MUSIC_BASE_SUPPORT),1)
export NET_MUSIC_RECORDER_SUPPORT ?= 0
export NET_MUSIC_SINK_SUPPORT ?= 1
export NET_MUSIC_SINK_TRIGGER_SUPPORT ?= 0
export NET_MUSIC_SINK_BIS_SUPPORT ?= 0
export NET_MUSIC_SINK_TRIGGER_VERSION ?= 2
export NET_MUSIC_CJSON_SUPPORT ?= 1
src_obj += common/
#src_obj += net_music/
src_obj += test/
src_obj += broadcast/
endif

ifeq ($(XPLAY_SUPPORT), 1)
src_obj += xplay/
endif

$(LIB_NAME)-y := $(src_obj)
endif #SDK=0

obj-y += $(LIB_NAME).a

export NET_MUSIC_ROOT := net/net_music

INCLUDES += -I$(NET_MUSIC_ROOT)/common/base
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/cmsis_pthread
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/vfile
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/ramfs
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/cJSON
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/sloop
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/nm_mutex
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/net
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/list
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/sys
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/memory
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/pipe
INCLUDES += -I$(NET_MUSIC_ROOT)/common/base/string

subdir-ccflags-y += $(INCLUDES)
subdir-ccflags-y += $(DEFS)
