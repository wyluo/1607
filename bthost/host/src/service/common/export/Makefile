
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_cpp:.cpp=.o)

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/drivers/bt \
	-Iutils/cqueue \
	-Iservices/audio_manager/inc \
	-Iapps/key \
	-Iapps/earbuds/app_ibrt/inc \
	-Iservices/nv_section/factory_section
