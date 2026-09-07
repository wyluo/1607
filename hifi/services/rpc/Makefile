cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

RPC_TEST := 1
ifeq ($(RPC_TEST),1)
obj-y += test/
endif

subdir-ccflags-y += -Iplatform/hal \
					-Iplatform/drivers/hifi4 \
					-Iutils/cqueue \
					-Iservices/rpc/inc

