cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

ccflags-y += -Inn/ethosu-driver/include

ifeq ($(ETHOSU_DRIVER_TEST),1)
ccflags-y += -DETHOSU_DRIVER_TEST
ccflags-y += -Inn/ethosu-driver/test
else ifeq ($(TFLITE_IF_TEST),1)
ccflags-y += -DTFLITE_IF_TEST
ccflags-y += -Inn/tflite-micro/interface/test
else ifeq ($(EXECUTORCH_IF_TEST),1)
ccflags-y += -DEXECUTORCH_IF_TEST
ccflags-y += -Inn/executorch/interface/test
else ifeq ($(ETHOSU_PLATFORM_TEST),1)
ccflags-y += -DETHOSU_PLATFORM_TEST
ccflags-y += -Inn/ethosu-platform/applications/inc
else
$(info Need to Need to enable ethosu test case!!!)
endif

ifeq ($(CORE_SUPPORT_AXI_FREQ),1)
ccflags-y += -DCORE_SUPPORT_AXI_FREQ
endif

obj-y := $(obj_c:.c=.o)
