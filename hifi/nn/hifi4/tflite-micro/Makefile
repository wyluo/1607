
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

TENSORFLOW_ROOT := $(cur_dir)

MICROLITE_IF_TEST_SRCS := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)interface/test/*.cc))

ifeq ($(wildcard $(TENSORFLOW_ROOT)tensorflow),)
MICROLITE_CC_SRCS :=

ifneq ($(findstring $(CPU), hifi4 hifi5 hifi5s),)
subdir-ccflags-y += -DXTENSA
endif

else

# The explicitly specified list of sources and headers that are shared between
# TfLite and TFLM are in the ci/sync_from_upstream_tf.sh script.
TFL_CC_SRCS := \
$(shell find $(TENSORFLOW_ROOT)tensorflow -type d \( -path $(TENSORFLOW_ROOT)tensorflow/lite/experimental -o -path $(TENSORFLOW_ROOT)tensorflow/lite/micro \) -prune -false -o -name "*.cc" -o -name "*.c")

TFL_CC_SRCS := $(patsubst $(cur_dir)/%,%, $(wildcard $(TFL_CC_SRCS)))

TFL_CC_HDRS := \
$(shell find $(TENSORFLOW_ROOT)tensorflow -type d \( -path $(TENSORFLOW_ROOT)tensorflow/lite/experimental -o -path $(TENSORFLOW_ROOT)tensorflow/lite/micro \) -prune -false -o -name "*.h")

ifeq ($(TF_LITE_STATIC_MEMORY),)
EXCLUDED_TFL_CC_SRCS := \
    $(TENSORFLOW_ROOT)tensorflow/lite/array.cc
TFL_CC_SRCS := $(filter-out $(EXCLUDED_TFL_CC_SRCS), $(TFL_CC_SRCS))

EXCLUDED_TFL_CC_HDRS := \
    $(TENSORFLOW_ROOT)tensorflow/lite/array.h
TFL_CC_HDRS := $(filter-out $(EXCLUDED_TFL_CC_HDRS), $(TFL_CC_HDRS))
endif

MICROLITE_CC_BASE_SRCS := \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/*.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/arena_allocator/*.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/memory_planner/*.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/tflite_bridge/*.cc))
ifneq ($(findstring $(CPU), m33 m55),)
MICROLITE_CC_BASE_SRCS += \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/cortex_m_generic/*.cc))
endif

MICROLITE_CC_KERNEL_SRCS := \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/*.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)signal/micro/kernels/*.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)signal/src/*.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)signal/src/kiss_fft_wrappers/*.cc))
ifeq ($(ETHOSU_ARCH), u55)
MICROLITE_CC_KERNEL_SRCS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/ethos_u/*.cc))
endif

MICROLITE_BENCHMARK_SRCS := \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/benchmarks/*benchmark.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/tools/benchmarking/*benchmark.cc))

MICROLITE_TEST_SRCS := \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)signal/micro/src/*_test.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)signal/micro/kernels/*_test.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/*_test.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/*_test.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/arena_allocator/*_test.cc)) \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/memory_planner/*_test.cc))

MICROLITE_IF_SRCS := \
    $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)interface/src/*.cc))

MICROLITE_FILTE_OUT_SRCS := \
    tensorflow/lite/micro/hexdump.cc \
    tensorflow/lite/micro/kernels/conv_test_common.cc

ifneq ($(findstring $(CPU), m33 m55),)
MICROLITE_FILTE_OUT_SRCS += \
    tensorflow/lite/micro/micro_time.cc \
    tensorflow/lite/micro/debug_log.cc
endif

ifeq ($(ETHOSU_ARCH), u55)
MICROLITE_FILTE_OUT_SRCS += tensorflow/lite/micro/kernels/ethosu.cc
endif

MICROLITE_CMSIS_FILTE_OUT_SRCS := \
    tensorflow/lite/micro/kernels/add.cc \
    tensorflow/lite/micro/kernels/batch_matmul.cc \
    tensorflow/lite/micro/kernels/conv.cc \
    tensorflow/lite/micro/kernels/depthwise_conv.cc \
    tensorflow/lite/micro/kernels/fully_connected.cc \
    tensorflow/lite/micro/kernels/maximum_minimum.cc \
    tensorflow/lite/micro/kernels/mul.cc \
    tensorflow/lite/micro/kernels/pad.cc \
    tensorflow/lite/micro/kernels/pooling.cc \
    tensorflow/lite/micro/kernels/softmax.cc \
    tensorflow/lite/micro/kernels/svdf.cc \
    tensorflow/lite/micro/kernels/transpose_conv.cc \
    tensorflow/lite/micro/kernels/transpose.cc \
    tensorflow/lite/micro/kernels/unidirectional_sequence_lstm.cc

MICROLITE_HIFI_FILTE_OUT_SRCS := \
    tensorflow/lite/micro/kernels/activations.cc \
    tensorflow/lite/micro/kernels/add.cc \
    tensorflow/lite/micro/kernels/batch_matmul.cc \
    tensorflow/lite/micro/kernels/batch_to_space_nd.cc \
    tensorflow/lite/micro/kernels/ceil.cc \
    tensorflow/lite/micro/kernels/circular_buffer.cc \
    tensorflow/lite/micro/kernels/comparisons.cc \
    tensorflow/lite/micro/kernels/concatenation.cc \
    tensorflow/lite/micro/kernels/conv.cc \
    tensorflow/lite/micro/kernels/decompress.cc \
    tensorflow/lite/micro/kernels/depth_to_space.cc \
    tensorflow/lite/micro/kernels/depthwise_conv.cc \
    tensorflow/lite/micro/kernels/dequantize.cc \
    tensorflow/lite/micro/kernels/elementwise.cc \
    tensorflow/lite/micro/kernels/expand_dims.cc \
    tensorflow/lite/micro/kernels/fill.cc \
    tensorflow/lite/micro/kernels/floor.cc \
    tensorflow/lite/micro/kernels/fully_connected.cc \
    tensorflow/lite/micro/kernels/hard_swish.cc \
    tensorflow/lite/micro/kernels/l2norm.cc \
    tensorflow/lite/micro/kernels/leaky_relu.cc \
    tensorflow/lite/micro/kernels/logical.cc \
    tensorflow/lite/micro/kernels/logistic.cc \
    tensorflow/lite/micro/kernels/logistic_common.cc \
    tensorflow/lite/micro/kernels/lstm_eval.cc \
    tensorflow/lite/micro/kernels/maximum_minimum.cc \
    tensorflow/lite/micro/kernels/mul.cc \
    tensorflow/lite/micro/kernels/neg.cc \
    tensorflow/lite/micro/kernels/pack.cc \
    tensorflow/lite/micro/kernels/pad.cc \
    tensorflow/lite/micro/kernels/pooling.cc \
    tensorflow/lite/micro/kernels/prelu.cc \
    tensorflow/lite/micro/kernels/prelu_common.cc \
    tensorflow/lite/micro/kernels/quantize.cc \
    tensorflow/lite/micro/kernels/reduce.cc \
    tensorflow/lite/micro/kernels/reshape.cc \
    tensorflow/lite/micro/kernels/resize_bilinear.cc \
    tensorflow/lite/micro/kernels/resize_nearest_neighbor.cc \
    tensorflow/lite/micro/kernels/round.cc \
    tensorflow/lite/micro/kernels/slice.cc \
    tensorflow/lite/micro/kernels/softmax.cc \
    tensorflow/lite/micro/kernels/space_to_batch_nd.cc \
    tensorflow/lite/micro/kernels/split.cc \
    tensorflow/lite/micro/kernels/split_v.cc \
    tensorflow/lite/micro/kernels/squared_difference.cc \
    tensorflow/lite/micro/kernels/strided_slice.cc \
    tensorflow/lite/micro/kernels/sub.cc \
    tensorflow/lite/micro/kernels/svdf.cc \
    tensorflow/lite/micro/kernels/tanh.cc \
    tensorflow/lite/micro/kernels/transpose_conv.cc \
    tensorflow/lite/micro/kernels/transpose.cc \
    tensorflow/lite/micro/kernels/unidirectional_sequence_lstm.cc \
    tensorflow/lite/micro/kernels/unpack.cc

ifneq ($(findstring $(CPU), hifi4 hifi5 hifi5s),)
XTENSA ?= 1
endif

ifeq ($(BECO),1)
    MICROLITE_CC_KERNEL_SRCS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/beco_nn/*.cc)) \
                                $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/cmsis_nn/*.cc))
    MICROLITE_FILTE_OUT_SRCS += tensorflow/lite/micro/kernels/cmsis_nn/batch_matmul.cc \
                                tensorflow/lite/micro/kernels/cmsis_nn/conv.cc \
                                tensorflow/lite/micro/kernels/cmsis_nn/depthwise_conv.cc \
                                tensorflow/lite/micro/kernels/cmsis_nn/fully_connected.cc \
                                $(MICROLITE_CMSIS_FILTE_OUT_SRCS)
ifeq ($(CPU),m55)
    MICROLITE_FILTE_OUT_SRCS += tensorflow/lite/micro/kernels/beco_nn/batch_matmul.cc
else
    MICROLITE_FILTE_OUT_SRCS += tensorflow/lite/micro/kernels/beco_nn/batch_matmul_m55.cc
endif
else ifeq ($(NN_LIB),1)
    MICROLITE_CC_KERNEL_SRCS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/cmsis_nn/*.cc))
    MICROLITE_FILTE_OUT_SRCS += $(MICROLITE_CMSIS_FILTE_OUT_SRCS)
else ifeq ($(XTENSA),1)
    MICROLITE_CC_KERNEL_SRCS += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)tensorflow/lite/micro/kernels/xtensa/*.cc))
    MICROLITE_FILTE_OUT_SRCS += $(MICROLITE_HIFI_FILTE_OUT_SRCS)
endif


MICROLITE_CC_BASE_SRCS += $(TFL_CC_SRCS)
MICROLITE_CC_BASE_SRCS += $(MICROLITE_CC_KERNEL_SRCS)
MICROLITE_CC_BASE_SRCS += $(MICROLITE_IF_SRCS)

# Filter out test and benchmark
MICROLITE_CC_SRCS := $(filter-out $(MICROLITE_TEST_SRCS), $(MICROLITE_CC_BASE_SRCS))
MICROLITE_CC_SRCS := $(filter-out $(MICROLITE_BENCHMARK_SRCS), $(MICROLITE_CC_SRCS))
MICROLITE_CC_SRCS := $(filter-out $(MICROLITE_FILTE_OUT_SRCS), $(MICROLITE_CC_SRCS))

LIC_FILE_PATTERN := NOTICE

ifeq ($(CMSIS_NN_PATH),)
export CMSIS_NN_PATH := nn/cmsis-nn
endif

subdir-ccflags-y += \
    -Inn/tflite-micro/ \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/flatbuffers/include/ \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/gemmlowp/ \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/kissfft/  \
    -Inn/tflite-micro/tensorflow/lite/micro/tools/make/downloads/ruy/ \
    -Inn/ethosu-driver/include \
    -Inn/beco/Tests

subdir-ccflags-y += -DCMSIS_NN -DTF_LITE_DISABLE_X86_NEON -DTF_LITE_USE_CTIME -DNDEBUG
ifneq ($(CPU),m33)
subdir-ccflags-y += -DARM_MODEL_USE_PMU_COUNTERS
endif

ifeq ($(NUTTX_BUILD),1)
subdir-ccflags-y += -DFLATBUFFERS_PREFER_PRINTF
endif

ifeq ($(XTENSA),1)
subdir-ccflags-y += -fno-exceptions -fno-threadsafe-statics -Wnon-virtual-dtor \
                    -Werror -fno-unwind-tables -fno-asynchronous-unwind-tables \
                    -ffunction-sections -fdata-sections -fmessage-length=0 \
                    -DTF_LITE_STATIC_MEMORY -Wsign-compare -Wdouble-promotion \
                    -Wunused-variable -Wunused-function -Wswitch -Wall \
                    -Wextra -Wmissing-field-initializers -Wstrict-aliasing \
                    -Wno-unused-parameter -DXTENSA -DKERNELS_OPTIMIZED_FOR_SPEED \
                    -DFLOAT_OPT_FLAG=1 -stdlib=libc++ -DTF_LITE_MCU_DEBUG_LOG \
                    -mcoproc -mlongcalls \
                    -Inn/hifi-nn \
                    -Inn/hifi-nn/include \
                    -Inn/hifi-nn/include/nnlib \
                    -Inn/hifi-nn/algo/common/include
ifeq ($(CPU),hifi4)
subdir-ccflags-y += -DHIFI4 -DNNLIB_V2
else
subdir-ccflags-y += -DHIFI5 -DNNLIB_HIFI5
endif
endif

ifneq ($(TFLM_OPERATORS_NUM),)
subdir-ccflags-y += -DTFLM_OPERATORS_NUM=$(TFLM_OPERATORS_NUM)
endif

endif # Build src files

LIB_BIN_DIR := $(HIFI_LIB_PATH)/tflite-micro/libs
ifeq ($(XTENSA_CORE), hifi4_bes_asic_call0_abi)
TFLITE_MICRO_LIB_NAME := lib_TFLite-Micro_call0_abi_${CPU}
else
TFLITE_MICRO_LIB_NAME := lib_TFLite-Micro_${CPU}
endif

ifeq ($(BECO), 1)
TFLITE_MICRO_LIB_NAME := lib_TFLite-Micro_${CPU}_BECO
subdir-ccflags-y += -DTFLITE_WEIGHT_2_BECO
endif

$(TFLITE_MICRO_LIB_NAME)-y := $(MICROLITE_CC_SRCS:.cc=.o)
obj-y := $(TFLITE_MICRO_LIB_NAME).a $(MICROLITE_IF_TEST_SRCS:.cc=.o)

ifneq ($(TFLITE_IF_TEST_MODEL),)
subdir-ccflags-y += -DTFLITE_IF_TEST_MODEL=$(TFLITE_IF_TEST_MODEL)
endif

subdir-ccflags-y += -Wno-double-promotion -Wno-unused-variable -Wno-unused-function -Wno-shadow -Wno-float-conversion

subdir-ccflags-y += \
    $(NN_INCLUDES) \
    -I$(CMSIS_NN_PATH) \
    -Iutils/heap/ \
    -I$(HIFI_LIB_PATH)/tflite-micro/interface/inc
