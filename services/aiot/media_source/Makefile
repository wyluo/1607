obj-y :=
ccflags-y :=

obj-c += audio/audio_recorder.c
obj-c += audio/audio_pcm_player.c
obj-c += audio/audio_amrwb_live.c
obj-c += audio/audio_pcm_live.c

obj-c += video/video_h264_live.c
obj-c += video/video_stream_distribution.c

obj-c += utils/h264_utils.c
obj-c += utils/media_log.c

obj-y += $(obj-c:.c=.o)
obj-y += $(obj-cpp:.cpp=.o)

# test case.
# obj-y += tests/

ccflags-y += \
    -Inet/net_music/common/base \
    -Inet/net_music/common/base/recorder \
    -Inet/net_music/common/base/cmsis_pthread \
    -Inet/net_music/common/base/sink \
    -Iservices/aiot/alsa_adapter \
    -Iservices/aiot/media_source/inc \
    -Iservices/aiot/codec/amrwb/inc

# h264 video source.
# ccflags-y += -Itests/hwtest/csi_test