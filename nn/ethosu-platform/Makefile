cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(BES_ETHOSU_TEST),1)
src_files := applications/bes_demo/bes_ethosu_test.cpp
else ifeq ($(ETHOSU_DRIVER_TEST),1)
src_files := \
	applications/driver_unit_tests/command_stream.cpp \
	applications/driver_unit_tests/conv_unit_test.cpp \
	applications/driver_unit_tests/irq_unit_test.cpp
else
src_files := applications/baremetal/inference_test.cpp
endif

ifneq ($(ETHOSU_TEST_MODEL),)
subdir-ccflags-y += -Inn/ethosu-platform/applications/baremetal/models/$(ETHOSU_TEST_MODEL)
else
subdir-ccflags-y += -Inn/ethosu-platform/applications/baremetal/models/ethos-u55-256/conv_1_4_500k
endif

# $(info src_files: $(src_files))

obj-y := $(src_files:.cpp=.o)

LIC_FILE_PATTERN := NOTICE

subdir-ccflags-y += \
	-Iutils/heap \
	-Imultimedia/inc/speech/inc \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Inn/ethosu-driver/include \
	-Inn/ethosu-platform/targets/demo \
	-Inn/ethosu-platform/applications/inc \
	-Inn/ethosu-software/lib/ethosu_monitor/include \
	-Inn/ethosu-software/applications/inference_process/include \
	-Inn/ethosu-software/lib/arm_profiler/include \
	-Inn/tflite-micro/ \
	-Inn/tflite-micro/interface/inc \
	-Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/flatbuffers/include \
	-Inn/ethosu-software/lib/ethosu_log/include \
