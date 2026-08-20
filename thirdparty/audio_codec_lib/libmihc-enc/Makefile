APP_MIHC_LIB_NAME := libMIHC_encoder_$(CPU)
$(info $(APP_MIHC_LIB_NAME))
LIB_BIN_DIR := thirdparty/lib/audio_codec/libmihc-enc
mihc_enc-y += $(APP_MIHC_LIB_NAME).a
obj-y += mihc_enc.o
subdir-ccflags-y += -Ithirdparty/audio_codec_lib/mihc/inc