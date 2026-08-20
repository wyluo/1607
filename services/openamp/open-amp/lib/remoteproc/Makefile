
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += remoteproc.o
obj-y += remoteproc_virtio.o
obj-y += rsc_table_parser.o

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue
