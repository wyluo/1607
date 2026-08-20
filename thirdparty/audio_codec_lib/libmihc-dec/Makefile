mihc_dec-y += src/
APP_MIHC_LIB_NAME := libMIHC_decoder_$(CPU)
$(info $(APP_MIHC_LIB_NAME))
LIB_BIN_DIR := thirdparty/lib/audio_codec/libmihc-dec
mihc_dec-y += $(APP_MIHC_LIB_NAME).a
obj-y += mihc_dec.o
subdir-ccflags-y += -Ithirdparty/audio_codec_lib/mihc/inc