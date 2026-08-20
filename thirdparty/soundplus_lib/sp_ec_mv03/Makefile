cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)
obj-y := $(obj-y:.cpp=.o)

#obj-y += libSP_EC_MV03.01.26_20201203.a
obj-y += K71_BES_d4ef1032_20201205.a

ccflags-y := \
	$(CMSIS_DSP_INCLUDE) \
	-Iinclude/cmsis_dsp/ \
    -Iplatform/cmsis/inc  \
	-Iservices/bt_app \
	-Iutils/list \
	-Iutils/heap \
	-Iservices/bt_profiles/inc
