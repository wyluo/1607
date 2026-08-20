cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := rpmsg.o
obj-y += rpmsg_virtio.o

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue

