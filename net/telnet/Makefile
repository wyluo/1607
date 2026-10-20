cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

subdir-ccflags-y += -Inet/$(LWIP_VER)/src/include/lwip
subdir-ccflags-y += -Inet/$(LWIP_VER)/src/include/lwip/arch/
subdir-ccflags-y += -Iutils/kfifo

subdir-ccflags-y += -Wno-format-overflow
subdir-ccflags-y += -Wno-incompatible-pointer-types