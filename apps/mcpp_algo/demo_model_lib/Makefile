cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cc := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y += $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cc:.cpp=.o)

subdir-ccflags-y += \
    $(NN_INCLUDES) \
    -Iapps/mcpp_algo/demo_model_lib/inc \
    -Itests/hwtest/beco_test/manual_model_test/manual_model_lib/inc/

