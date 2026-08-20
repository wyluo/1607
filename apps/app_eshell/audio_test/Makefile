cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o)

obj-y += mic_loop_spk/

obj-y += ../../../utils/signal_generator/
obj-y += ../../../utils/local_pcm/

ccflags-y += -DUTILS_ESHELL_AUDIO_TEST

subdir-ccflags-y += \
    -Iapps/app_eshell \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/ana \
    -Iutils/cqueue/

subdir-ccflags-y += \
    -Iservices/bone_sensor \
    -Iservices/resources \
    -Iservices/overlay \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iapps/cross_core_common \
    -Iutils/cqueue \
    -Iutils/stream_mcps/ \
    -Iutils/signal_generator \
    -Iutils/local_pcm \
    -Iapps/anc/inc \
    -Iservices/audio_manager \
    -Iservices/audio_dump/include
