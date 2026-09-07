
obj-y := dsp_test_wdt.o test_bss.o test_codec.o test_codec_patten.o \
	test_dsp_swintr.o test_dsp_timer.o\
	test_ipc.o test_ipc_msg.o test_putchar.o test_register.o \
	test_simd.o test_sram_cache.o test_timer.o \
	test_uart.o test_wdt.o testx.o test_uart_rxirq.o test_tcm.o \
	test_i2s.o test_i2s1.o test_tdm.o test_ipc_notify.o test_adda_loop.o \
	test_dsp_hifi_msg.o test_sbc.o rmt_msg_test.o

ccflags-y += \
	-Iplatform/hal/dsp \
	-Iplatform/drivers/hifi4 \
	-Iplatform/drivers/rmt_trace \
	-Iutils/cqueue \
	-Iutils/signal_generator \
	-Iservices/audioflinger \
	-Iservices/corebridge \

ifeq ($(HIFI4_MSG_TEST),1)
ccflags-y +=-DHIFI4_MSG_TEST
endif

ifeq ($(MCU2DSP_HIFI4_MSG_TEST),1)
ccflags-y +=-DMCU2DSP_HIFI4_MSG_TEST
endif

ifeq ($(TRACE_GLOBAL_TAG),1)
ccflags-y += -DTRACE_GLOBAL_TAG
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y +=-DDMA_AUDIO_APP -Iservices/dma_audio/dsp
endif

ifeq ($(SBC_TEST),1)
obj-y += \
	../services/multimedia/audio/codec/sbc/ \
	../services/multimedia/audio/codec/com/hifi4/
ccflags-y += \
	-Iservices/multimedia/audio/codec/sbc/inc \
	-Iservices/multimedia/audio/codec/sbc \
	-Iservices/multimedia/audio/codec/sbc/api \
	-Iplatform/drivers/rmt_trace \
	-Iservices/multimedia/audio/codec/com/hifi4

CFLAGS_test_sbc.o += -DSBC_TEST
ifeq ($(SBC_CHECK_RESULT),1)
CFLAGS_test_sbc.o += -DSBC_CHECK_RESULT
endif
endif

ifeq ($(TEST_BENCH_MARK),1)
obj-y += ../test/dhrystone2/
endif

ifeq ($(COREMARK_TEST),1)
obj-y += ../test/coremark/
ccflags-y += -DCOREMARK_TEST
endif

ifeq ($(TEST_ADDA_LOOP),1)
CFLAGS_test_adda_loop.o += -DTEST_ADDA_LOOP
endif

# default adc is 16bits
ifeq ($(ADC_24BITS),1)
CFLAGS_test_adda_loop.o += -DADC_24BITS
endif
# default dac is 16 bits
ifeq ($(DAC_24BITS),1)
CFLAGS_test_adda_loop.o += -DDAC_24BITS
endif

ifeq ($(TEST_SPEECH_ALGO),1)
obj-y += test_speech_algo.o
endif

ifeq ($(KERNEL),FREERTOS)
# obj-y += test_freertos.o
endif

ifeq ($(CPU),hifi4)
#obj-y += test_backtrace.o
endif

ifeq ($(TEST_HIFI_NNLIB),1)
obj-y += test_hifi_nnlib.o
ccflags-y += -DTEST_HIFI_NNLIB \
             $(HIFI_NN_INCLUDE)
endif

ifeq ($(TEST_HIFI_DSPLIB),1)
obj-y += test_hifi_dsplib.o
ccflags-y += -DTEST_HIFI_DSPLIB \
             $(HIFI_DSP_INCLUDE)
endif
