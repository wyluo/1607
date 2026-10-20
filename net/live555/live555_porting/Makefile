
obj-y :=
ccflags-y :=

obj-c += server/AACSource.c
#obj-c += server/H264FileSource.c
obj-c += server/H264LiveSource.c
obj-c += server/H264Utils.c

obj-cpp += server/ADTSAuidoLiveSource.cpp
obj-cpp += server/ADTSAudioLiveStreamServerMediaSubsession.cpp

obj-cpp += server/FramedLiveSource.cpp
obj-cpp += server/ByteStreamLiveSource.cpp
obj-cpp += server/LiveServerMediaSubsession.cpp
obj-cpp += server/H264VideoLiveServerMediaSubsession.cpp

obj-cpp += server/DynamicRTSPServer.cpp
obj-cpp += server/live555MediaServer.cpp

obj-cpp += client/testRTSPClient.cpp
obj-cpp += testRTSP.cpp
obj-cpp += AACSourceTest.cpp


obj-y += $(obj-c:.c=.o)
obj-y += $(obj-cpp:.cpp=.o)

ccflags-y += \
    -Inet/live555/live555/groupsock/include \
	-Inet/live555/live555/liveMedia/include \
    -Inet/live555/live555/BasicUsageEnvironment/include \
    -Inet/live555/live555/UsageEnvironment/include \
    -Inet/live555/live555_porting/server \
    -Inet/live555/source/audio \
    -Inet/net_music/common/base/recorder \
    -Inet/net_music/common/base/sink/v1 \
    -Inet/net_music/common/base/cmsis_pthread \
    -Iservices/wifi_app/alsa_adapter \
    -Imultimedia/audio/codec/fdkaac_codec_2_0_1/libAACenc/include \
    -Imultimedia/audio/codec/fdkaac_codec_2_0_1/libSYS/include \
    -Iservices/aiot/sys_time 


ccflags-y += -Inet/net_music/common/base
ccflags-y += -Itests/hwtest/csi_test

ccflags-y += -DSOCKLEN_T=socklen_t -DNO_OPENSSL -DPCM_SPEAKER_ENABLE
subdir-ccflags-y += -Wno-error=shadow
