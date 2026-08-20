cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
obj-y += src/printf.o

ifeq ($(LLD_PRINT_ENABLE),1)
obj-y += src/vsprintf.o
endif

ccflags-y += -Wno-double-promotion
ccflags-y += -Ilibc_adapter/newlibc/machine/include/