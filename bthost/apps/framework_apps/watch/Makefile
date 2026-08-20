cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bt_spp/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bt_spp/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bt_spp/*.cpp))

# tempory not support
# obj_s += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)factory_test/*.S))
# obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)factory_test/*.c))
# obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)factory_test/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += bt_app/

subdir-ccflags-y += \
	-Ibthost/host/src/framework/include \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iplatform/drivers/bt \
	-Iservices/nv_section/factory_section \
	-Iservices/nv_section/userdata_section \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iapps/main
