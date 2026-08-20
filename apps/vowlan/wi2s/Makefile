cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
#obj-y := $(obj-y:.c=.o)
ifeq ($(VOW_HARMAN_10CH), 1)
obj-y := i2s_sync.o
else
obj-y += wi2s.o
endif

ccflags-y +=  \
	-Iapps/main/ \
	-Iapps/common/ \
	-Iplatform/drivers/ana/ \
	-Iplatform/hal/ \
	-Iplatform/hal/best2005/ \
	-Inet/vowlan/

ifeq ($(VOW_SPLIT_L_R_CHANNEL), 1)
subdir-ccflags-y += -D__VOW_SPLIT_L_R_CHANNEL__
endif
