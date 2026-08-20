cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))


obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += core/
obj-y += input/
obj-y += output/

subdir-ccflags-y += \
				-Iplatform/hal \
				-Iutils/cqueue \
				-Iutils/heap \
				-Iutils/crc \
				-Iservices/camera/input/api \
				-Iservices/camera/output/api \
				-Iservices/camera/core/api
