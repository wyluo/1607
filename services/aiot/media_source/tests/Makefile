obj-y :=
ccflags-y :=

obj-c += eshell/audio_amrwb_test.c
obj-c += eshell/eshell_media_source.c

obj-y += $(obj-c:.c=.o)
obj-y += $(obj-cpp:.cpp=.o)

ccflags-y += \
    -Inet/net_music/common/base/cmsis_pthread \
	-Iservices/aiot/media_source/inc \
    -Iservices/aiot/codec/amrwb/inc