obj-y :=
DEFS :=
SRCS :=
ccflags-y :=

CUR := $(shell pwd)/$(dir $(lastword $(MAKEFILE_LIST)))

obj_c += rpmsg_dev_snd.c
obj_c += rpmsg_src.c
obj_c += rpmsg_audio.c
obj_c += rpmsg_cmd.c
obj_c += rpmsg_sink.c
ifeq ($(LOOP_PLAY_RECORD_SUPPORT),1)
obj_c += rpmsg_mic_dummy.c
else
obj_c += rpmsg_mic.c
endif

obj-y += $(patsubst %.c,%.o,$(obj_c))
obj-y += common/
obj-y += device/

ccflags-y += -Iplatform/drivers/fw_linux/drivers/rpmsg/rpmsg_dev/inc
ccflags-y += -Iinclude/open-amp/openamp
ccflags-y += -Iservices/audio_rpmsg/common
ccflags-y += -Iservices/audio_rpmsg/device

ifeq ($(LOOP_PLAY_RECORD_SUPPORT),1)
ccflags-y += -DLOOP_PLAY_RECORD_SUPPORT
endif
ifeq ($(RPMSG_AUDIO_DEBUG),1)
ccflags-y += -DRPMSG_AUDIO_DEBUG
endif
