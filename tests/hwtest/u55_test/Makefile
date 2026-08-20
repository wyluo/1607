cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(U55_FRAMEWORK_TEST),1)
ccflags-y += -DU55_FRAMEWORK_TEST
ccflags-y += \
    -Inn/ethosu-driver/include \
    -Inn/ethosu-platform/applications/inc
else ifeq ($(U55_MAX_POWER_TEST),1)
ccflags-y += -DU55_MAX_POWER_TEST
endif

ifeq ($(TFLITE_IF_TEST),1)
ccflags-y += -DTFLITE_IF_TEST
ccflags-y += -Inn/tflite-micro/interface/test
endif

ifeq ($(EXECUTORCH_IF_TEST),1)
ccflags-y += -DEXECUTORCH_IF_TEST
ccflags-y += -Inn/executorch/interface/test
endif
