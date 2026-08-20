obj-y := \
    app_audio_route_manager.o \
    app_bt_audio_adapter.o \
    audio_codec_api.o \
    audio_manager.o \
    audio_player_adapter.o

ifneq ($(BTH_SUBSYS_ONLY), 1)
obj-y += audio_codec_ipc_api.o
endif

ccflags-y += \
    -Iservices/audio_manager/inc

