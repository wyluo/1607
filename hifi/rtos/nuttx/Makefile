obj-y := nuttx_hal_api.o
obj-y += nuttx_os.o
obj-y += timer/schedule_timer.o timer/wakeup_timer.o

#obj-y += alsa_plugins/

ccflags-y := \
	-Iservices/audioflinger \
	-Iservices/audio_process \
	-Imultimedia/inc/audio/process/filters/include/ \
	-Iutils/cqueue \
	-Iapps/main \
	-Iapps/audioplayers/alsa_adapter/ \
	-Iutils/list \
	-Imultimedia/inc/audio/process/resample/include/ \
	-Imultimedia/inc/audio/process/floatlimiter/include \
	-Imultimedia/inc/audio/process/drc/include/ \
	-Imultimedia/inc/audio/process/limiter/include/ \
	-Inet/ftp_client/ \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/wifi_app/alsa_adapter \
	-Iservices/cp_accel \
	-Iservices/transq_msg \
	-Iservices/a7_dsp/common \
	-Inet/wifi \
	-Inet/net_os \
    -Iplatform/drivers/ana/

ccflags-y +=  \
	-I$(TOPDIR)/arch/arm/src/chip \


ifeq ($(CHIP_SUBSYS),dsp)
ccflags-y += -I$(TOPDIR)/arch/arm/src/armv7-a
endif

ccflags-y += -std=gnu99

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

