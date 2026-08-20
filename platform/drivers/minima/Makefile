cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y += Dmip/ \
	initClockTop/ \
	minima_avs/ \
	minima_dvfs/ \
	minima_driver_adaptation/ \

subdir-ccflags-y += \
	-DSENSOR_HUB_MINIMA \
	-Iplatform/drivers/minima/Dmip \
	-Iplatform/drivers/minima/initClockTop \
	-Iplatform/drivers/minima/minima_avs \
	-Iplatform/drivers/minima/minima_dvfs \
	-Iplatform/drivers/minima/minima_driver_adaptation \

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
