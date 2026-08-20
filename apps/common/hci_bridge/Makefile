cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iapps/common/hcl_bridge \
    -Iutils/hci_transport_if

ifeq ($(HCI_UART_USE_CTSRTS),1)
subdir-ccflags-y += -DHCI_UART_USE_CTSRTS
endif
