cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
                -Ibthost/host/inc/bta/bt \
                -Ibthost/host/inc/service/tws \
                -Iplatform/hal \
                -Iplatform/drivers/bt \
                -Ibthost/host/src/service/iap2/service/protocol/adapter \
                -Iapps/earbuds/conn \
                -Ibthost/host/src/service/audio_policy/bt_focus/inc