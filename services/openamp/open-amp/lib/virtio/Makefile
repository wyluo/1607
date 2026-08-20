cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := virtio.o
obj-y += virtqueue.o

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue

