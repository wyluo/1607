cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += \
    -Irtos/liteos/liteos_a/bounds_checking_function/include/ \
    -Irtos/liteos/liteos_a/kernel/common/ \
    -Irtos/liteos/liteos_a/kernel/include/ \
    -Irtos/liteos/liteos_a/arch/arm/ \
    -Irtos/liteos/liteos_a/kernel/base/include/ \
    -Irtos/liteos/liteos_a/config/board/ \
    -Irtos/liteos/liteos_a/platform/include/ \
    -Irtos/liteos/liteos_a/arch/arm/include/ \
    -Irtos/liteos/liteos_a/arch/arm/arm/include/