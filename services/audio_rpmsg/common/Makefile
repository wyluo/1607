
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj_c:.c=.o)

ccflags-y += -Iutils/heap

ifneq ($(XMEMORY_HEAP_SIZE),)
ccflags-y += -DXMEMORY_HEAP_SIZE=$(XMEMORY_HEAP_SIZE)
endif
