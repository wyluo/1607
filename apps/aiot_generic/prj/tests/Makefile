cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
obj-y += cmsis/
obj-y += cpp/

export BSP_TEST ?= 0
ifeq ($(BSP_TEST),1)
obj-y += bsp/
endif