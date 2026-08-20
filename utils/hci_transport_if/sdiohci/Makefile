cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := -Iutils/hci_transport_if -Iutils/heap

HCI_SDIO_BUS_SPEED ?= 12
ifneq ($(HCI_SDIO_BUS_SPEED),)
ccflags-y += -DHCI_SDIO_BUS_SPEED=$(HCI_SDIO_BUS_SPEED)
endif

HCI_SDIO_HOST_PWRON_DEV ?= 0
ifeq ($(HCI_SDIO_HOST_PWRON_DEV),1)
ccflags-y += -DHCI_SDIO_HOST_PWRON_DEV
endif

HCI_SDIO_HOST_PWRON_IO ?= 0
ifneq ($(HCI_SDIO_HOST_PWRON_IO),)
ccflags-y += -DHCI_SDIO_HOST_PWRON_IO=$(HCI_SDIO_HOST_PWRON_IO)
endif

HCI_SDIO_HOST_WAKEUP_DEV ?= 0
ifeq ($(HCI_SDIO_HOST_WAKEUP_DEV),1)
ccflags-y += -DHCI_SDIO_HOST_WAKEUP_DEV
endif

HOST_WAKEUP_DEVICE_IOMUX ?= 30
ifneq ($(HOST_WAKEUP_DEVICE_IOMUX),)
ccflags-y += -DHOST_WAKEUP_DEVICE_IOMUX=$(HOST_WAKEUP_DEVICE_IOMUX)
endif

HCI_SDIO_DEVICE_WAKEUP_HOST ?= 0
ifeq ($(HCI_SDIO_DEVICE_WAKEUP_HOST),1)
ccflags-y += -DHCI_SDIO_DEVICE_WAKEUP_HOST
endif

DEVICE_WAKEUP_HOST_IOMUX ?= 31
ifneq ($(DEVICE_WAKEUP_HOST_IOMUX),)
ccflags-y += -DDEVICE_WAKEUP_HOST_IOMUX=$(DEVICE_WAKEUP_HOST_IOMUX)
endif
