cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y += $(obj_c:.c=.o)

ifeq ($(UTILS_INTERSYSHCI_ENABLE),1)
obj-y += intersyshci/
ccflags-y += -DUTILS_INTERSYSHCI_ENABLE
ccflags-y += -I$(src)/intersyshci
endif

ifeq ($(UTILS_UARTHCI_ENABLE),1)
obj-y += uarthci/
ccflags-y += -DUTILS_UARTHCI_ENABLE
ccflags-y += -I$(src)/uarthci
endif

ifeq ($(UTILS_SDIOHCI_ENABLE),1)
obj-y += sdiohci/
ccflags-y += -DUTILS_SDIOHCI_ENABLE
ccflags-y += -I$(src)/sdiohci
endif
