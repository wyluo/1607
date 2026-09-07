
obj-y := besaudio_pcm.o besbt_pcm.o besnuttx_pcm.o besnuttx_ctl.o

ccflags-y := \
	-Iservices/audioflinger \
	-Iservices/audio_process \
	-Iservices/multimedia/audio/process/filters/include/ \
	-Iutils/cqueue \
	-Iapps/main \
	-Iapps/audioplayers/alsa_adapter/ \
	-Iutils/list \
	-Iservices/multimedia/audio/process/resample/include/ \
	-Iservices/multimedia/audio/process/floatlimiter/include \
	-Iservices/multimedia/audio/process/drc/include/ \
	-Iservices/multimedia/audio/process/limiter/include/ \
	-Inet/ftp_client/ \
	-Iservices/wifi_app/alsa_adapter

ccflags-y += -I$(TOPDIR)/../vendor/bes/component/alsa/alsa-dist/include \
	-I$(TOPDIR)/../vendor/bes/component/alsa/alsa-adp/include

