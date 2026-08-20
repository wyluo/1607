
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
	-Iutils/hci_transport_if \
	-Iapps/common

ifneq ($(UTILS_UARTHCI_BAUD_RATE),)
ccflags-y += -DUTILS_UARTHCI_BAUD_RATE=$(UTILS_UARTHCI_BAUD_RATE)
endif