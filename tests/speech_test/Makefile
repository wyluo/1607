cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))


obj-y :=

ifeq ($(ROM_BUILD),1)
obj_s += ../../tests/rom/startup_ARMCM.S
else
obj_s += ../../platform/main/startup_main.S
endif

# Add extern src to compile

# obj_s +=
obj_c 	+= ../../apps/audioplayers/bt_sco_chain_cfg_default.c
obj_c	+= ../../apps/audioplayers/bt_sco_chain_tuning.c
obj_c 	+= ../../apps/audioplayers/bt_sco_chain.c
obj_c 	+= ../../apps/audioplayers/bt_sco_chain_reframe.c

# End

obj-y += ../../tests/speech_test/vqe_impl/

obj-y += $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y +=  \
	-Iapps/main \
	-Iservices/bt_app \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/resources

ccflags-y +=  \
    -Iapps/audioplayers \
    -Iapps/common \
	-Iservices/audio_dump/include \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Itests/speech_test/vqe_impl/inc

ifeq ($(THIRDPARTY_LIB),aispeech)
ccflags-y += -Ithirdparty/userapi/aispeech_app
CFLAGS_kws_test.o += -DKWS_AISPEECH
endif

ccflags-y +=  \
	-Iservices/hw_dsp/inc \
	$(CODEC_DSP_INCLUDES)

ifneq ($(FLASH_FILL),)
ccflags-y += -DFLASH_FILL=$(FLASH_FILL)
endif

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(BOOT_LOADER_ENTRY_HOOK),1)
asflags-y += -DBOOT_LOADER_ENTRY_HOOK
endif

