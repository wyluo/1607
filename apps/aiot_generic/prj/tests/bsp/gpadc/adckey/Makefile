cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))



ccflags-y += -Iapps/aiot_generic/prj/tests/bsp \
             -Iapps/aiot_generic/ \
             -Iplatform/drivers/ \
             -Iplatform/hal/ \
             -Iplatform/hal/$(CHIP)/