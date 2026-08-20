cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_s += ../../tests/rom/startup_ARMCM.S

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
	-Iutils/cqueue \
	-Iutils/hwtimer_list \
	-Iservices/audioflinger \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/codec \
	-Iutils/list \
	-Iutils/heap \
	-Iapps/audioplayers \
	-Iapps/key

ifeq ($(DS5_DEBUG), 1)
asflags-y += -DDS5_DEBUG
endif
