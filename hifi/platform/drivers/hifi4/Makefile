
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(DSP_HIFI4_RMT_TRC_IN_MSG_CHAN), 1)
ccflags-y += -Iplatform/main
endif

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
