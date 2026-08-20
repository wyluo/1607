cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
	-Iplatform/drivers/cp_subsys \
	-Iplatform/drivers/dsp_m55 \
	-Iutils/hwtimer_list \
	-Iapps/common \
	-Iapps/dsp_m55 \
	-Iapps/cross_core_common \
	-I$(LEA_PLAYER_PATH)/inc/ \
	-Iapps/audioplayers/a2dp_decoder_off_bth

ifeq ($(T), dsp_m55)
CFLAGS_dsp_m55_core_app.o += -DC0_API
endif

ifeq ($(T), dsp_m55c1)
CFLAGS_dsp_m55_core_app.o += -DC1_API
endif

ifeq ($(T), cp_subsys1)
CFLAGS_dsp_m55_core_app.o += -DC1_API
endif

ifeq ($(T), cp_subsys2)
CFLAGS_dsp_m55_core_app.o += -DC2_API
endif