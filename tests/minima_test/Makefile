cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y +=-Iplatform/drivers/minima/minima_dvfs \
	-Iplatform/drivers/minima/minima_avs \
	-Iplatform/drivers/minima/Dmip \
	-Iplatform/drivers/minima/initClockTop \

ifeq ($(MINIMA_TEST),1)
ccflags-y +=-DMINIMA_TEST
endif
