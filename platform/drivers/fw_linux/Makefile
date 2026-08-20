cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c += drivers/rpmsg/
obj_c += loader/


obj_c += devices/$(CHIP)_evb/remoteproc/
obj_c += devices/$(CHIP)_evb/regulator/
obj_c += devices/$(CHIP)_evb/reset/
#obj_c += clk-ca/

#obj_c += regulator-cm-rpmsg/

#obj_c += osl/

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
				   -Iutils/heap/ \
				   -Iinclude/rtos/cmsis/ \
				   -Iinclude/open-amp/ \
				   -Iplatform/drivers/fw_linux \
				   -Iplatform/drivers/fw_linux/drivers/rpmsg \
				   -Iplatform/drivers/fw_linux/loader \
				   -Iplatform/drivers/fw_linux/drivers/rpmsg/rpmsg_dev/inc \
				   -Iplatform/drivers/fw_linux/drivers/rpmsg/mbox/ 
