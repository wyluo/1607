obj-y :=
ccflags-y :=

obj-y += src/alsa_os.o
obj-y += src/alsa.o
obj-y += src/alsa_playback.o
obj-y += src/alsa_capture.o
obj-y += src/alsa_instance.o
obj-y += src/alsa_deamon.o
obj-y += src/alsa_bits_channels_process.o
obj-y += src/alsa_mixer_process.o
obj-y += src/alsa_debug.o
obj-y += src/alsa_trace.o
obj-y += src/alsa_resample_process.o
obj-y += src/alsa_audio_process.o
obj-y += src/alsa_audio_process_cfg.o
obj-y += src/alsa_audio_process_render.o
obj-y += src/alsa_sw_gain_process.o
obj-y += src/alsa_state_hook.o
obj-y += src/alsa_dump.o
obj-y += src/alsa_dump_ftp.o
obj-y += src/alsa_dump_interface.o
obj-y += src/alsa_ultrasound.o
obj-y += src/alsa_adc.o
obj-y += src/alsa_a2dp_source_deamon.o

ifeq ($(AUDIO_SUPPORT_PA_ENVELOPE),1)
obj-y += src/alsa_pa_envelope.o
ccflags-y += $(AUDIO_ALGORITHMS_INCLUDES)
endif

ifeq ($(AUDIO_OUTPUT_SW_GAIN),1)
ccflags-y += -DAUDIO_OUTPUT_SW_GAIN
ccflags-y += -DALSA_SUPPORT_SW_GAIN_PROCESS
endif

ifeq ($(HW_FIR_EQ_PROCESS),1)
ccflags-y += -D__HW_FIR_EQ_PROCESS__
endif

ifeq ($(HW_IIR_EQ_PROCESS),1)
ccflags-y += -D__HW_IIR_EQ_PROCESS__
endif

ifeq ($(SW_IIR_EQ_PROCESS),1)
ccflags-y += -D__SW_IIR_EQ_PROCESS__
endif

ifeq ($(HW_DAC_IIR_EQ_PROCESS),1)
ccflags-y += -D__HW_DAC_IIR_EQ_PROCESS__
endif

ifeq ($(AUDIO_DRC),1)
ccflags-y += -D__AUDIO_DRC__
endif

ifeq ($(AUDIO_LIMITER),1)
ccflags-y += -D__AUDIO_LIMITER__
endif

ifeq ($(CP_ENABLE),1)
ccflags-y += -Iservices/aiot/cp_server/
endif

ifeq ($(MULTI_AUDIO_PROCESS_CFG),1)
ccflags-y += -Iapps/aiot_generic/prj/alios/genie/include/
endif

ccflags-y += -Iservices/aiot/alsa_adapter/
ccflags-y += -Iservices/aiot/alsa_adapter/core/include/config/
ccflags-y += -Iservices/aiot/alsa_adapter/core/include/
ccflags-y += -Iutils/cqueue/ -Iutils/heap/ -Iutils/hwtimer_list/ -Iutils/kfifo/
ccflags-y += -Iservices/audio_process/ \
             -Iservices/aiot/a7_dsp/common/ \
             -Iservices/aiot/transq_msg/ \
             -Inet/net_music/common/base/sink/ \
             -Inet/ftp/ftp_client/ \
             $(AUDIO_ALGORITHMS_INCLUDES)
             -Imultimedia/algorithms/src/audio/process/drc/src/ \
             -Imultimedia/algorithms/src/audio/process/sonic/ \
             $(CODEC_DSP_INCLUDES) \
             $(BLUETOOTH_ADAPTER_INCLUDES)

ifeq ($(NET_FTP_CLIENT_SUPPORT),1)
ccflags-y += -Inet/ftp_client/
endif
ccflags-y += -Wno-error