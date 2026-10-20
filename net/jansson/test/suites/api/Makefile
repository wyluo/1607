cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += \
	-Iplatform/hal \
	-Inet/jansson/src/

ccflags-y += -Wno-stringop-overflow -Wno-unused-function -Wno-format-truncation -Wno-double-promotion
