cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(VIRTIO_DRIVER_ONLY),1)
subdir-ccflags-y += -DVIRTIO_DRIVER_ONLY
endif

ifeq ($(VIRTIO_DEVICE_ONLY),1)
subdir-ccflags-y += -DVIRTIO_DEVICE_ONLY
endif

obj-y := libmetal/ open-amp/

ifeq ($(OPENAMP_ENABLE), 1)
obj-y += rptun/
endif

subdir-ccflags-y += -Iplatform/hal \
                    -Iservices/openamp/rptun/include

