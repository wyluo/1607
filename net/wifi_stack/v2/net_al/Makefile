cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
#obj-y := $(obj-y:.c=.o)
obj-y :=

ifeq ($(NUTTX_BUILD), 1)
obj-y += nuttx/
else # !NUTTX_BUILD
obj-y += lwip/
endif # NUTTX_BUILD

subdir-ccflags-y += -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc
subdir-ccflags-y += -Inet/wifi_stack/v2/rtos_al -Inet/wifi_stack/v2/net_al \
                    -Inet/wifi/wifi_rpmsg -Inet/include
