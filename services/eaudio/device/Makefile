
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
	-Iservices/audio_bt \
	-Iplatform/cmsis/inc/ \
	$(EAUDIO_INCLUDES) \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iutils/hwtimer_list \
	$(BT_SERVICE_INCLUDES)
