cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_files := \
	applications/inference_process/src/inference_process.cpp \
	lib/layer_by_layer_profiler/src/layer_by_layer_profiler.cpp \
	lib/arm_profiler/src/arm_profiler.cpp \
	lib/ethosu_monitor/src/ethosu_monitor.cpp

# $(info src_files: $(src_files))

obj-y += $(src_files:.cpp=.o)

LIC_FILE_PATTERN := NOTICE

subdir-ccflags-y += -Wno-double-promotion

ccflags-y := \
    -Inn/tflite-micro/ \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/flatbuffers/include/ \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/gemmlowp/ \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/kissfft/  \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/ruy/ \
	-Inn/ethosu-software/applications/inference_process/include \
	-Inn/ethosu-software/applications/inference_process/src \
	-Inn/ethosu-driver/include/ \
	-Inn/ethosu-software/lib/crc/include \
	-Inn/ethosu-software/lib/ethosu_log/include \
	-Inn/ethosu-software/lib/layer_by_layer_profiler/include \
	-Inn/ethosu-software/lib/ethosu_profiler/include \
	-Inn/ethosu-software/lib/arm_profiler/include \
	-Inn/ethosu-software/lib/ethosu_monitor/include
