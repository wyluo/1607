cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
subdir-ccflags-y := -DBES_MODIFICATION

# Convert macro definitions to ensure build/compile flag compatibility
ifeq ($(U55_TEST),1)
export ETHOSU_TEST := 1
endif

ifeq ($(U55_FRAMEWORK_TEST),1)
export ETHOSU_PLATFORM_TEST := 1
endif

# Add all test items
ifneq ($(filter 1,$(ETHOSU_TEST)),)
obj-y += test/
endif

ifeq ($(BECO),1)
obj-y += beco/
endif

ifeq ($(NN_LIB),1)
obj-y += cmsis-nn/
endif

ifneq ($(filter u55 u65 u85,$(ETHOSU_ARCH)),)
obj-y += ethosu-driver/
subdir-ccflags-y += -DETHOSU -DETHOSU_ARCH=$(ETHOSU_ARCH) -DETHOSU$(patsubst u%,%,$(ETHOSU_ARCH))

ifeq ($(TFLITE_IF_TEST),1)
export TFLITE_MICRO_ENABLE := 1

else ifeq ($(EXECUTORCH_IF_TEST),1)
export EXECUTORCH_ENABLE := 1

else ifneq ($(ETHOSU_DRIVER_TEST),1)
export TFLITE_MICRO_ENABLE := 1
obj-y += ethosu-platform/
obj-y += ethosu-software/
endif

else ifneq ($(ETHOSU_ARCH),)
$(error Invalid NPU configuration: ETHOSU_ARCH='$(ETHOSU_ARCH)'. Supported values: u55 u65 u85)
endif

ifeq ($(TFLITE_MICRO_ENABLE),1)
obj-y += tflite-micro/
endif

ifeq ($(EXECUTORCH_ENABLE),1)
obj-y += executorch/
endif

ifneq ($(ETHOSU_LOG_ENABLE),)
subdir-ccflags-y += -DETHOSU_LOG_ENABLE=$(ETHOSU_LOG_ENABLE)
endif

ifneq ($(ETHOSU_LOG_SEVERITY),)
subdir-ccflags-y += -DETHOSU_LOG_SEVERITY=$(ETHOSU_LOG_SEVERITY)
endif

ifneq ($(NN_DATA_RAM_LOC),)
subdir-ccflags-y += -DNN_DATA_RAM_LOC=$(NN_DATA_RAM_LOC)
endif

ifneq ($(NN_MODEL_RAM_LOC),)
subdir-ccflags-y += -DNN_MODEL_RAM_LOC=$(NN_MODEL_RAM_LOC)
endif

ifeq ($(NN_INCLUDES),)
export NN_INCLUDES := -Inn/cmsis-nn/Include \
                      -Iinclude/cmsis_dsp \
                      -Iplatform/cmsis/DSP_Lib/Include \
                      -Inn/beco/Include
endif
