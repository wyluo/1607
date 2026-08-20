cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := version.o
obj-y += rpmsg/
obj-y += virtio/
obj-y += remoteproc/

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue

