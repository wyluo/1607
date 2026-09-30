/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __TFLITE_IF_H__
#define __TFLITE_IF_H__

#include <stdint.h>
#include <stdbool.h>
#include "custom_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

struct TfliteState;
typedef struct TfliteState TfliteState;

/* Opaque handle for OpResolver to hide TFLM implementation details */
struct TfliteOpResolver;
typedef struct TfliteOpResolver TfliteOpResolver;

/* --- Operator Registration Functions --- */
/* Call these functions to register specific operators needed by your model. */
/* Only the operators you explicitly register will be linked into the binary. */
#define TFLITE_IF_FOREACH_OP(X) \
    X(Abs) \
    X(Add) \
    X(AddN) \
    X(ArgMax) \
    X(ArgMin) \
    X(AssignVariable) \
    X(AveragePool2D) \
    X(BatchMatMul) \
    X(BatchToSpaceNd) \
    X(BroadcastArgs) \
    X(BroadcastTo) \
    X(CallOnce) \
    X(Cast) \
    X(Ceil) \
    X(CircularBuffer) \
    X(Concatenation) \
    X(Conv2D) \
    X(Cos) \
    X(CumSum) \
    X(DepthToSpace) \
    X(DepthwiseConv2D) \
    X(Dequantize) \
    X(DetectionPostprocess) \
    X(Div) \
    X(Elu) \
    X(Equal) \
    X(EthosU) \
    X(Exp) \
    X(ExpandDims) \
    X(Fill) \
    X(Floor) \
    X(FloorDiv) \
    X(FloorMod) \
    X(FullyConnected) \
    X(Gather) \
    X(GatherNd) \
    X(Greater) \
    X(GreaterEqual) \
    X(HardSwish) \
    X(If) \
    X(L2Normalization) \
    X(L2Pool2D) \
    X(LeakyRelu) \
    X(Less) \
    X(LessEqual) \
    X(Log) \
    X(LogicalAnd) \
    X(LogicalNot) \
    X(LogicalOr) \
    X(Logistic) \
    X(LogSoftmax) \
    X(MaxPool2D) \
    X(Maximum) \
    X(Mean) \
    X(Minimum) \
    X(MirrorPad) \
    X(Mul) \
    X(Neg) \
    X(NotEqual) \
    X(Pack) \
    X(Pad) \
    X(PadV2) \
    X(Prelu) \
    X(Quantize) \
    X(ReadVariable) \
    X(ReduceMax) \
    X(Relu) \
    X(Relu6) \
    X(Reshape) \
    X(ResizeBilinear) \
    X(ResizeNearestNeighbor) \
    X(ReverseV2) \
    X(Round) \
    X(Rsqrt) \
    X(SelectV2) \
    X(Shape) \
    X(Sin) \
    X(Slice) \
    X(Softmax) \
    X(SpaceToBatchNd) \
    X(SpaceToDepth) \
    X(Split) \
    X(SplitV) \
    X(Sqrt) \
    X(Square) \
    X(SquaredDifference) \
    X(Squeeze) \
    X(StridedSlice) \
    X(Sub) \
    X(Sum) \
    X(Svdf) \
    X(Tanh) \
    X(Transpose) \
    X(TransposeConv) \
    X(UnidirectionalSequenceLSTM) \
    X(Unpack) \
    X(VarHandle) \
    X(While) \
    X(ZerosLike)

#define TFLITE_IF_DECLARE_OP(op_name) \
    void tflite_if_op_add_##op_name(TfliteOpResolver *resolver);
TFLITE_IF_FOREACH_OP(TFLITE_IF_DECLARE_OP)
#undef TFLITE_IF_DECLARE_OP

typedef void (*tflite_if_register_ops_cb)(TfliteOpResolver *resolver);

/**
 * @brief Creates and initializes a TensorFlow Lite inference state object.
 *
 * @param[in] input        Pointer to array of input buffer pointers.
 *                         Each input tensor requires one buffer.
 * @param[in] output       Pointer to array of output buffer pointers.
 *                         Each output tensor requires one buffer.
 * @param[in] tensor_arena  Pre-allocated memory for TensorFlow Lite tensors.
 * @param[in] tensor_arena_size Size of the tensor arena in bytes.
 * @param[in] model_data    Pointer to the TensorFlow Lite model data.
 * @param[in] modelSize    Size of the model data in bytes.
 * @param[in] register_ops Callback to register required operators.
 * @param[in] allocator    Custom memory allocator.
 *
 * @return Pointer to initialized TfliteState object on success, NULL on failure.
 *
 */
TfliteState *tflite_if_create(
    uint8_t **input,
    uint8_t **output,
    uint8_t *tensor_arena,
    size_t tensor_arena_size,
    const void *model_data,
    size_t model_size,
    tflite_if_register_ops_cb register_ops,
    custom_allocator *allocator);

/**
 * @brief Executes TensorFlow Lite inference using the provided state.
 *
 * @param[in] st Pointer to TfliteState object created by tflite_if_create().
 *
 * @return true if inference succeeded, false on error.
 *
 * @note Input data should be populated before calling this function.
 *       Output buffers will contain results after successful execution.
 */
bool tflite_if_process(TfliteState *st);

/**
 * @brief Destroys a TensorFlow Lite inference state object and releases resources.
 *
 * @param[in] st Pointer to TfliteState object to destroy.
 *
 * @note This function will not free the input/output buffers or tensorArena,
 *       as these are owned by the caller.
 */
void tflite_if_destory(TfliteState *st);

/**
 * @brief Diagnose unregistered operators in the model.
 *
 * Iterate over all operator codes in the model, check whether each is
 * registered in the resolver, and print the names of unregistered ones.
 * Useful for locating missing operators when tflite_if_create fails.
 *
 * @param[in] model_data    Pointer to the model data
 * @param[in] model_size    Size of the model data
 * @param[in] register_ops  Operator registration callback
 * @param[in] allocator     Memory allocator
 * @return Number of unregistered operators (0 means all registered),
 *         negative value on invalid argument
 */
int tflite_if_diagnose_ops(
    const void *model_data,
    size_t model_size,
    tflite_if_register_ops_cb register_ops,
    custom_allocator *allocator);

#ifdef __cplusplus
}
#endif

#endif
