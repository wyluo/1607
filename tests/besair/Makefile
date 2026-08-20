cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

/*obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))*/
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifeq ($(BUILD_IN_FLASH),1)
obj_s := startup_main.S
else
obj_s := startup_ARMCM4.S
endif

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iutils/cqueue \
	-Iutils/hwtimer_list \
	-Iservices/audioflinger \
	-Iservices/audio_manager \
	-Iplatform/drivers/codec \
	-Iservices/audio_bt \
	-Iplatform/drivers/bt \
	-Iutils/list \
	-Iutils/heap \
	-Iutils/hsm \
	-Iapps/audioplayers \
	-Iapps/earbuds/conn \
	-Iapps/earbuds/test \
	-Iapps/key \
	-Iapps/common \
	-Iapps/main \
	-Iapps/earbuds/conn \
	-Iapps/earbuds/test

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif
