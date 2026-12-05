cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)



ccflags-y += \
            -Iplatform/drivers/ana \
            -Iplatform/drivers/codec_dsp \
            -Iservices/nv_section/aud_section \
            -Iservices/nv_section/include \
            -Iutils/hwtimer_list
