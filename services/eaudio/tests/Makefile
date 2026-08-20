
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

KBUILD_CFLAGS += -DEAUDIO_TEST

ccflags-y := \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/cmsis/inc/ \
	$(EAUDIO_INCLUDES) \
	$(ESHELL_INCLUDES) \
	$(BT_SERVICE_INCLUDES) \
	$(EPLAYER_INCLUDES) \
	$(ECOMM_INCLUDES) \
	-Iservices/audio_bt \
	-Iapps/common
