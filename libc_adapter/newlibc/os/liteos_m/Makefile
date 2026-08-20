cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += \
    -Irtos/liteos/liteos_m/kernel/include/ \
    -Irtos/liteos/liteos_m/ \
    -Irtos/liteos/liteos_m/utils/ \
    -Irtos/liteos/liteos_m/components/bounds_checking_function/include/