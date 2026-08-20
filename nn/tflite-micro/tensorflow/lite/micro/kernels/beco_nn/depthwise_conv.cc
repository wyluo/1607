/* Copyright 2024 The TensorFlow Authors. All Rights Reserved.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
==============================================================================*/

#include "tensorflow/lite/micro/kernels/depthwise_conv.h"

#include "dsp/matrix_functions.h"
#include "arm_nnfunctions.h"
#include "beco_nn/beco_nnfunctions.h"
#include "tensorflow/lite/c/builtin_op_data.h"
#include "tensorflow/lite/c/common.h"
#include "tensorflow/lite/kernels/internal/common.h"
#include "tensorflow/lite/kernels/internal/quantization_util.h"
#include "tensorflow/lite/kernels/internal/reference/depthwiseconv_float.h"
#include "tensorflow/lite/kernels/internal/reference/integer_ops/depthwise_conv.h"
#include "tensorflow/lite/kernels/internal/tensor_ctypes.h"
#include "tensorflow/lite/kernels/kernel_util.h"
#include "tensorflow/lite/kernels/padding.h"
#include "tensorflow/lite/micro/kernels/conv.h"
#include "tensorflow/lite/micro/kernels/kernel_util.h"
#include "tensorflow/lite/micro/micro_log.h"

namespace tflite {
namespace {

struct OpData {
  OpDataConv reference_op_data;

  // Index to buffer for optimizations if applicable.
  int buffer_idx;

  int8_t *beco_weights;
  bool is_weight_converted;
  int32_t *beco_bias;
  bool is_bias_converted;

  int input_trans_buffer_idx;
  int output_trans_buffer_idx;
};

// Always inline for optimal code size.
void PopulateDwConvParams(
    cmsis_nn_dw_conv_params* const dw_conv_params,
    cmsis_nn_per_channel_quant_params* const quant_params,
    cmsis_nn_dims* const input_dims, cmsis_nn_dims* const filter_dims,
    cmsis_nn_dims* const bias_dims, cmsis_nn_dims* const output_dims,
    const TfLiteDepthwiseConvParams& params, const OpData& data,
    const TfLiteEvalTensor* input, const TfLiteEvalTensor* filter,
    const TfLiteEvalTensor* bias, TfLiteEvalTensor* output)
    __attribute__((always_inline));

void* Init(TfLiteContext* context, const char* buffer, size_t length) {
  TFLITE_DCHECK(context->AllocatePersistentBuffer != nullptr);
  return context->AllocatePersistentBuffer(context, sizeof(OpData));
}

#if !defined(TFLITE_WEIGHT_2_BECO)
void add_input_zp_2_bias_dwconv(int32_t *bias,
                                int8_t *weight,
                                int input_offset,
                                int input_ch,
                                int kernel_h,
                                int kernel_w)
{
  for (int i = 0; i < input_ch; i++) {
    int sum = 0;
    for (int j = 0; j < kernel_h; j++) {
      for (int k = 0; k < kernel_w; k++) {
          sum += weight[i*kernel_h*kernel_w + j*kernel_w + k] * input_offset;
      }
    }
    bias[i] += sum;
  }
}
#endif

template<typename T>
void dwconv_data_transpose(T* src_data, T* dst_data, int rows, int cols);

template<>
void dwconv_data_transpose<int8_t>(int8_t* src_data, int8_t* dst_data, int rows, int cols)
{
  arm_matrix_instance_q7 pISrc;
  pISrc.numRows = rows;
  pISrc.numCols = cols;
  pISrc.pData = src_data;
  arm_matrix_instance_q7 pIDst;
  pIDst.numRows = cols;
  pIDst.numCols = rows;
  pIDst.pData = dst_data;
  arm_mat_trans_q7(&pISrc, &pIDst);
}

template<>
void dwconv_data_transpose<int16_t>(int16_t* src_data, int16_t* dst_data, int rows, int cols)
{
  arm_matrix_instance_q15 pISrc;
  pISrc.numRows = rows;
  pISrc.numCols = cols;
  pISrc.pData = src_data;
  arm_matrix_instance_q15 pIDst;
  pIDst.numRows = cols;
  pIDst.numCols = rows;
  pIDst.pData = dst_data;
  arm_mat_trans_q15(&pISrc, &pIDst);
}

TfLiteStatus Prepare(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->user_data != nullptr);
  TFLITE_DCHECK(node->builtin_data != nullptr);

  OpData* data = static_cast<OpData*>(node->user_data);
  const auto& params =
      *(reinterpret_cast<TfLiteDepthwiseConvParams*>(node->builtin_data));

  MicroContext* micro_context = GetMicroContext(context);

  TfLiteTensor* input =
      micro_context->AllocateTempInputTensor(node, kDepthwiseConvInputTensor);
  TF_LITE_ENSURE(context, input != nullptr);
  TfLiteTensor* filter =
      micro_context->AllocateTempInputTensor(node, kDepthwiseConvWeightsTensor);
  TF_LITE_ENSURE(context, filter != nullptr);
  TfLiteTensor* output =
      micro_context->AllocateTempOutputTensor(node, kDepthwiseConvOutputTensor);
  TF_LITE_ENSURE(context, output != nullptr);
  TfLiteTensor* bias =
      micro_context->AllocateTempInputTensor(node, kDepthwiseConvBiasTensor);
  TfLiteType bias_type = bias != nullptr ? bias->type : kTfLiteNoType;

  TF_LITE_ENSURE_EQ(context, input->type, output->type);
  TF_LITE_ENSURE_MSG(context,
                     input->type == kTfLiteFloat32 ||
                         input->type == kTfLiteInt16 ||
                         input->type == kTfLiteInt8,
                     "Input data type not supported");
  TF_LITE_ENSURE_MSG(
      context,
      (input->type == kTfLiteFloat32 && filter->type == kTfLiteFloat32) ||
          (input->type == kTfLiteInt16 && filter->type == kTfLiteInt8) ||
          (input->type == kTfLiteInt8 &&
           (filter->type == kTfLiteInt4 || filter->type == kTfLiteInt8)),
      "Hybrid models are not supported on TFLite Micro.");

  // Consistency check tensor dims
  TF_LITE_ENSURE_EQ(context, input->dims->size, 4);
  TF_LITE_ENSURE_EQ(context, filter->dims->size, 4);
  TF_LITE_ENSURE_EQ(context, output->dims->size, 4);
  // Equal batch size in input and output
  TF_LITE_ENSURE_EQ(context, input->dims->data[0], output->dims->data[0]);
  TFLITE_DCHECK_EQ(input->dims->data[0], 1); /* Only batch = 1 is supported */
  // Bias size equal to output channels
  if (bias != nullptr) {
    const int bias_size = NumElements(bias->dims);
    TFLITE_DCHECK_EQ(bias_size, output->dims->data[3]);
  }

  // Initialize cmsis_nn dimensions
  cmsis_nn_dims input_dims;
  input_dims.n = input->dims->data[0];
  input_dims.h = input->dims->data[1];
  input_dims.w = input->dims->data[2];
  input_dims.c = input->dims->data[3];

  cmsis_nn_dims filter_dims;
  filter_dims.n = 1;
  filter_dims.h = filter->dims->data[1];
  filter_dims.w = filter->dims->data[2];
  filter_dims.c = output->dims->data[3];

  cmsis_nn_dims output_dims;
  output_dims.n = output->dims->data[0];
  output_dims.h = output->dims->data[1];
  output_dims.w = output->dims->data[2];
  output_dims.c = output->dims->data[3];

#if !defined(TFLITE_WEIGHT_2_BECO)
  // convert weghts and bias
  data->is_weight_converted = false;
  data->is_bias_converted = false;
  if (filter->type == kTfLiteInt8) {
    int beco_weights_len = filter_dims.h * filter_dims.w * output_dims.c;
    data->beco_weights =
        static_cast<int8_t*>(context->AllocatePersistentBuffer(
            context, beco_weights_len * sizeof(int8_t)));
    int8_t* original_weights = (int8_t*)static_cast<const int8_t*>(filter->data.data);
    dwconv_data_transpose<int8_t>(original_weights, data->beco_weights,
                                  filter_dims.h*filter_dims.w, output_dims.c);
    data->is_weight_converted = true;

    int beco_bias_len = output_dims.c;
    if (input->type == kTfLiteInt8) {
      int zp = -input->params.zero_point;
      if (bias) {
        const int32_t* original_bias = static_cast<const int32_t*>(bias->data.data);
        if (zp != 0) {
          data->beco_bias =
              static_cast<int32_t*>(context->AllocatePersistentBuffer(
                context, beco_bias_len * sizeof(int32_t)));
          memcpy(data->beco_bias, original_bias, beco_bias_len * sizeof(int32_t));
          add_input_zp_2_bias_dwconv(data->beco_bias, data->beco_weights, zp,
                                    output_dims.c, filter_dims.h, filter_dims.w);
          data->is_bias_converted = true;
        } else {
          data->beco_bias = nullptr;
        }
      } else {
        if (zp != 0) {
          data->beco_bias =
              static_cast<int32_t*>(context->AllocatePersistentBuffer(
                context, beco_bias_len * sizeof(int32_t)));
          memset(data->beco_bias, 0, beco_bias_len * sizeof(int32_t));
          add_input_zp_2_bias_dwconv(data->beco_bias, data->beco_weights, zp,
                                    output_dims.c, filter_dims.h, filter_dims.w);
          data->is_bias_converted = true;
        } else {
          data->beco_bias = nullptr;
        }
      }
    } else if (input->type == kTfLiteInt16) {
      if (bias) {
        data->beco_bias =
            static_cast<int32_t*>(context->AllocatePersistentBuffer(
              context, beco_bias_len * sizeof(int32_t)));
        const int64_t* original_bias = static_cast<const int64_t*>(bias->data.data);
        for (int i = 0; i < beco_bias_len; i++) {
          data->beco_bias[i] = (int32_t)original_bias[i];
        }
        data->is_bias_converted = true;
      } else {
        data->beco_bias = nullptr;
      }
    }
  }
#else
  if (filter->type == kTfLiteInt8) {
    data->is_weight_converted = true;
    data->is_bias_converted = true;
    data->beco_weights = (int8_t*)static_cast<int8_t*>(filter->data.data);
    if (bias) {
      data->beco_bias = (int32_t*)static_cast<int32_t*>(bias->data.data);
    } else {
      data->beco_bias = nullptr;
    }
  } else {
    data->is_weight_converted = false;
    data->is_bias_converted = false;
  }
#endif

  if (input->type == kTfLiteInt8 || input->type == kTfLiteInt16) {
    TF_LITE_ENSURE_EQ(context, filter->quantization.type,
                      kTfLiteAffineQuantization);

    if (input->type == kTfLiteInt16) {
      TF_LITE_ENSURE_EQ(context, input->params.zero_point, 0);
      TF_LITE_ENSURE_EQ(context, output->params.zero_point, 0);
    }

    // All per-channel quantized tensors need valid zero point and scale arrays.
    const auto* affine_quantization =
        reinterpret_cast<TfLiteAffineQuantization*>(
            filter->quantization.params);
    TF_LITE_ENSURE(context, affine_quantization);
    TF_LITE_ENSURE(context, affine_quantization->scale);
    TF_LITE_ENSURE(context, affine_quantization->zero_point);
    TF_LITE_ENSURE(
        context, affine_quantization->scale->size == 1 ||
                     affine_quantization->scale->size ==
                         filter->dims->data[kDepthwiseConvQuantizedDimension]);
    TF_LITE_ENSURE_EQ(context, affine_quantization->scale->size,
                      affine_quantization->zero_point->size);

    // Allocate memory for per-channel quantization parameters
    const int num_channels =
        filter->dims->data[kDepthwiseConvQuantizedDimension];

    data->reference_op_data.per_channel_output_multiplier =
        reinterpret_cast<int32_t*>(context->AllocatePersistentBuffer(
            context, num_channels * sizeof(int32_t)));
    data->reference_op_data.per_channel_output_shift =
        reinterpret_cast<int32_t*>(context->AllocatePersistentBuffer(
            context, num_channels * sizeof(int32_t)));
  }

  TF_LITE_ENSURE_STATUS(CalculateOpDataDepthwiseConv(
      context, node, params, input_dims.w, input_dims.h, filter_dims.w,
      filter_dims.h, output_dims.w, output_dims.h, input->type,
      &data->reference_op_data));

  if (input->type == kTfLiteInt8 || input->type == kTfLiteInt16) {
    cmsis_nn_dw_conv_params dw_conv_params;
    dw_conv_params.input_offset = -input->params.zero_point;
    dw_conv_params.output_offset = output->params.zero_point;
    dw_conv_params.stride.h = params.stride_height;
    dw_conv_params.stride.w = params.stride_width;
    dw_conv_params.dilation.h = params.dilation_height_factor;
    dw_conv_params.dilation.w = params.dilation_width_factor;
    dw_conv_params.padding.h = data->reference_op_data.padding.height;
    dw_conv_params.padding.w = data->reference_op_data.padding.width;
    dw_conv_params.ch_mult = params.depth_multiplier;
    dw_conv_params.activation.min = data->reference_op_data.output_activation_min;
    dw_conv_params.activation.max = data->reference_op_data.output_activation_max;

    int32_t buf_size = 0;
    if (filter->type == kTfLiteInt4) {
      buf_size = arm_depthwise_conv_wrapper_s4_get_buffer_size(
        &dw_conv_params, &input_dims, &filter_dims, &output_dims);
    } else if (input->type == kTfLiteInt8) {
      buf_size = beco_depthwise_conv_wrapper_s8_get_buffer_size(
          &input_dims, &output_dims, &dw_conv_params, &filter_dims);
    } else if (input->type == kTfLiteInt16) {
      buf_size = beco_depthwise_conv_wrapper_s16_get_buffer_size(
          &input_dims, &output_dims, &dw_conv_params, &filter_dims);
    }

    if (buf_size > 0) {
      TF_LITE_ENSURE_STATUS(context->RequestScratchBufferInArena(
          context, buf_size, &data->buffer_idx));
    } else {
      data->buffer_idx = -1;
    }
  }

  if (data->is_weight_converted) {
    int input_trans_buffer_size =
        input_dims.h * input_dims.w * input_dims.c;
    int output_trans_buffer_size =
        output_dims.h * output_dims.w * output_dims.c;
    int num_bytes = (input->type == kTfLiteInt8) ? 1 : 2;
    TF_LITE_ENSURE_STATUS(context->RequestScratchBufferInArena(
      context, input_trans_buffer_size*num_bytes, &data->input_trans_buffer_idx));
    TF_LITE_ENSURE_STATUS(context->RequestScratchBufferInArena(
      context, output_trans_buffer_size*num_bytes, &data->output_trans_buffer_idx));
  } else {
    data->input_trans_buffer_idx = -1;
    data->output_trans_buffer_idx = -1;
  }

  micro_context->DeallocateTempTfLiteTensor(output);
  micro_context->DeallocateTempTfLiteTensor(input);
  micro_context->DeallocateTempTfLiteTensor(filter);
  if (bias != nullptr) {
    micro_context->DeallocateTempTfLiteTensor(bias);
  }

  return kTfLiteOk;
}

inline void PopulateDwConvParams(
    cmsis_nn_dw_conv_params* const dw_conv_params,
    cmsis_nn_per_channel_quant_params* const quant_params,
    cmsis_nn_dims* const input_dims, cmsis_nn_dims* const filter_dims,
    cmsis_nn_dims* const bias_dims, cmsis_nn_dims* const output_dims,
    const TfLiteDepthwiseConvParams& params, const OpData& data,
    const TfLiteEvalTensor* input, const TfLiteEvalTensor* filter,
    const TfLiteEvalTensor* bias, TfLiteEvalTensor* output) {
  dw_conv_params->dilation.h = params.dilation_height_factor;
  dw_conv_params->dilation.w = params.dilation_width_factor;

  dw_conv_params->input_offset = -data.reference_op_data.input_zero_point;
  dw_conv_params->output_offset = data.reference_op_data.output_zero_point;
  dw_conv_params->stride.h = params.stride_height;
  dw_conv_params->stride.w = params.stride_width;
  dw_conv_params->padding.h = data.reference_op_data.padding.height;
  dw_conv_params->padding.w = data.reference_op_data.padding.width;

  dw_conv_params->activation.min = data.reference_op_data.output_activation_min;
  dw_conv_params->activation.max = data.reference_op_data.output_activation_max;

  dw_conv_params->ch_mult = params.depth_multiplier;

  quant_params->multiplier =
      data.reference_op_data.per_channel_output_multiplier;
  quant_params->shift = data.reference_op_data.per_channel_output_shift;

  RuntimeShape filter_shape = tflite::micro::GetTensorShape(filter);
  RuntimeShape input_shape = tflite::micro::GetTensorShape(input);
  RuntimeShape output_shape = tflite::micro::GetTensorShape(output);
  RuntimeShape bias_shape = tflite::micro::GetTensorShape(bias);

  TFLITE_DCHECK_LE(dw_conv_params->activation.min,
                   dw_conv_params->activation.max);

  const int batch_size = MatchingDim(input_shape, 0, output_shape, 0);
  const int output_depth = MatchingDim(filter_shape, 3, output_shape, 3);

  if (tflite::micro::GetOptionalTensorData<int8_t>(bias)) {
    TFLITE_DCHECK_EQ(bias_shape.FlatSize(), output_depth);
  }

  input_dims->n = batch_size;
  input_dims->h = input_shape.Dims(1);
  input_dims->w = input_shape.Dims(2);
  input_dims->c = input_shape.Dims(3);

  filter_dims->n = filter_shape.Dims(0);
  filter_dims->h = filter_shape.Dims(1);
  filter_dims->w = filter_shape.Dims(2);
  filter_dims->c = output_depth;

  bias_dims->n = 1;
  bias_dims->h = 1;
  bias_dims->w = 1;
  bias_dims->c = output_depth;

  output_dims->n = batch_size;
  output_dims->h = output_shape.Dims(1);
  output_dims->w = output_shape.Dims(2);
  output_dims->c = output_depth;
}

void EvalQuantizedPerChannel(TfLiteContext* context, TfLiteNode* node,
                             const TfLiteDepthwiseConvParams& params,
                             const OpData& data, const TfLiteEvalTensor* input,
                             const TfLiteEvalTensor* filter,
                             const TfLiteEvalTensor* bias,
                             TfLiteEvalTensor* output) {
  cmsis_nn_dw_conv_params dw_conv_params;
  cmsis_nn_per_channel_quant_params quant_params;
  cmsis_nn_dims input_dims;
  cmsis_nn_dims filter_dims;
  cmsis_nn_dims bias_dims;
  cmsis_nn_dims output_dims;

  PopulateDwConvParams(&dw_conv_params, &quant_params, &input_dims,
                       &filter_dims, &bias_dims, &output_dims, params, data,
                       input, filter, bias, output);

  cmsis_nn_context ctx;
  ctx.buf = nullptr;
  ctx.size = 0;

  if (data.buffer_idx > -1) {
    ctx.buf = context->GetScratchBuffer(context, data.buffer_idx);
  }

  int32_t *bias_data = data.is_bias_converted ? data.beco_bias :
    (int32_t*)tflite::micro::GetOptionalTensorData<int32_t>(bias);
  int8_t* input_data = (int8_t*)tflite::micro::GetTensorData<int8_t>(input);
  int8_t* output_data = tflite::micro::GetTensorData<int8_t>(output);
  int8_t* input_data_trans = (int8_t*)context->GetScratchBuffer(context, data.input_trans_buffer_idx);
  int8_t* output_data_trans = (int8_t*)context->GetScratchBuffer(context, data.output_trans_buffer_idx);
  // hwc -> chw
  dwconv_data_transpose<int8_t>(input_data, input_data_trans,
                                input_dims.h*input_dims.w, input_dims.c);
  BECO_INIT();
  TFLITE_DCHECK_EQ(
      beco_depthwise_conv_wrapper_s8(
          &ctx, &dw_conv_params, &quant_params, &input_dims,
          input_data_trans, &filter_dims,
          data.beco_weights, &bias_dims,
          bias_data, &output_dims,
          output_data_trans),
      ARM_CMSIS_NN_SUCCESS);
  BECO_EXIT(0);
  // chw -> hwc
  dwconv_data_transpose<int8_t>(output_data_trans, output_data,
                                output_dims.c, output_dims.h*output_dims.w);
}

void EvalQuantizedPerChannelInt4(TfLiteContext* context, TfLiteNode* node,
                                 const TfLiteDepthwiseConvParams& params,
                                 const OpData& data,
                                 const TfLiteEvalTensor* input,
                                 const TfLiteEvalTensor* filter,
                                 const TfLiteEvalTensor* bias,
                                 TfLiteEvalTensor* output) {
  cmsis_nn_dw_conv_params dw_conv_params;
  cmsis_nn_per_channel_quant_params quant_params;
  cmsis_nn_dims input_dims;
  cmsis_nn_dims filter_dims;
  cmsis_nn_dims bias_dims;
  cmsis_nn_dims output_dims;

  PopulateDwConvParams(&dw_conv_params, &quant_params, &input_dims,
                       &filter_dims, &bias_dims, &output_dims, params, data,
                       input, filter, bias, output);

  cmsis_nn_context ctx;
  ctx.buf = nullptr;
  /* 'size' is unused */
  ctx.size = 0;

  if (data.buffer_idx > -1) {
    ctx.buf = context->GetScratchBuffer(context, data.buffer_idx);
  }

  TFLITE_DCHECK_EQ(
      arm_depthwise_conv_wrapper_s4(
          &ctx, &dw_conv_params, &quant_params, &input_dims,
          tflite::micro::GetTensorData<int8_t>(input), &filter_dims,
          tflite::micro::GetTensorData<int8_t>(filter), &bias_dims,
          tflite::micro::GetOptionalTensorData<int32_t>(bias), &output_dims,
          tflite::micro::GetTensorData<int8_t>(output)),
      ARM_CMSIS_NN_SUCCESS);
}

void EvalQuantizedPerChannel16x8(TfLiteContext* context, TfLiteNode* node,
                                 const TfLiteDepthwiseConvParams& params,
                                 const OpData& data,
                                 const TfLiteEvalTensor* input,
                                 const TfLiteEvalTensor* filter,
                                 const TfLiteEvalTensor* bias,
                                 TfLiteEvalTensor* output) {
  cmsis_nn_dw_conv_params dw_conv_params;
  cmsis_nn_per_channel_quant_params quant_params;
  cmsis_nn_dims input_dims;
  cmsis_nn_dims filter_dims;
  cmsis_nn_dims bias_dims;
  cmsis_nn_dims output_dims;

  PopulateDwConvParams(&dw_conv_params, &quant_params, &input_dims,
                       &filter_dims, &bias_dims, &output_dims, params, data,
                       input, filter, bias, output);

  cmsis_nn_context ctx;
  ctx.buf = nullptr;
  ctx.size = 0;

  if (data.buffer_idx > -1) {
    ctx.buf = context->GetScratchBuffer(context, data.buffer_idx);
  }

  int32_t *bias_data = data.is_bias_converted ? data.beco_bias :
    (int32_t*)tflite::micro::GetOptionalTensorData<int32_t>(bias);
  int16_t* input_data = (int16_t*)tflite::micro::GetTensorData<int16_t>(input);
  int16_t* output_data = tflite::micro::GetTensorData<int16_t>(output);
  int16_t* input_data_trans = (int16_t*)context->GetScratchBuffer(context, data.input_trans_buffer_idx);
  int16_t* output_data_trans = (int16_t*)context->GetScratchBuffer(context, data.output_trans_buffer_idx);
  // hwc -> chw
  dwconv_data_transpose<int16_t>(input_data, input_data_trans,
                                 input_dims.h*input_dims.w, input_dims.c);
  BECO_INIT();
  TFLITE_DCHECK_EQ(
      beco_depthwise_conv_wrapper_s16(
          &ctx, &dw_conv_params, &quant_params, &input_dims,
          input_data_trans, &filter_dims,
          data.beco_weights, &bias_dims,
          bias_data, &output_dims,
          output_data_trans),
      ARM_CMSIS_NN_SUCCESS);
  BECO_EXIT(0);
  // chw -> hwc
  dwconv_data_transpose<int16_t>(output_data_trans, output_data,
                                 output_dims.c, output_dims.h*output_dims.w);
}

TfLiteStatus Eval(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->user_data != nullptr);
  TFLITE_DCHECK(node->builtin_data != nullptr);

  const auto& params =
      *(reinterpret_cast<TfLiteDepthwiseConvParams*>(node->builtin_data));
  const OpData& data = *(static_cast<OpData*>(node->user_data));

  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kDepthwiseConvOutputTensor);
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvWeightsTensor);
  const TfLiteEvalTensor* bias =
      (NumInputs(node) == 3)
          ? tflite::micro::GetEvalInput(context, node, kDepthwiseConvBiasTensor)
          : nullptr;

  switch (input->type) {  // Already know in/out types are same.
    case kTfLiteFloat32: {
      tflite::reference_ops::DepthwiseConv(
          DepthwiseConvParamsFloat(params, data.reference_op_data),
          tflite::micro::GetTensorShape(input),
          tflite::micro::GetTensorData<float>(input),
          tflite::micro::GetTensorShape(filter),
          tflite::micro::GetTensorData<float>(filter),
          tflite::micro::GetTensorShape(bias),
          tflite::micro::GetOptionalTensorData<float>(bias),
          tflite::micro::GetTensorShape(output),
          tflite::micro::GetTensorData<float>(output));
      break;
    }
    case kTfLiteInt8:
      switch (filter->type) {
        case kTfLiteInt8: {
          EvalQuantizedPerChannel(context, node, params, data, input, filter,
                                  bias, output);
          break;
        }
        case kTfLiteInt4: {
          EvalQuantizedPerChannelInt4(context, node, params, data, input,
                                      filter, bias, output);
          break;
        }
        default: {
          MicroPrintf("Filter type %s (%d) not supported.",
                      TfLiteTypeGetName(filter->type), filter->type);
          return kTfLiteError;
        }
      }
      break;
    case kTfLiteInt16:
      EvalQuantizedPerChannel16x8(context, node, params, data, input, filter,
                                  bias, output);
      break;
    default:
      MicroPrintf("Type %s (%d) not supported.", TfLiteTypeGetName(input->type),
                  input->type);
      return kTfLiteError;
  }
  return kTfLiteOk;
}

TfLiteStatus EvalInt8(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->user_data != nullptr);
  TFLITE_DCHECK(node->builtin_data != nullptr);

  const auto& params =
      *(reinterpret_cast<TfLiteDepthwiseConvParams*>(node->builtin_data));
  const OpData& data = *(static_cast<OpData*>(node->user_data));

  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kDepthwiseConvOutputTensor);
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvWeightsTensor);
  const TfLiteEvalTensor* bias =
      (NumInputs(node) == 3)
          ? tflite::micro::GetEvalInput(context, node, kDepthwiseConvBiasTensor)
          : nullptr;

  EvalQuantizedPerChannel(context, node, params, data, input, filter, bias,
                          output);
  return kTfLiteOk;
}

TfLiteStatus EvalInt16x8(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->user_data != nullptr);
  TFLITE_DCHECK(node->builtin_data != nullptr);

  const auto& params =
      *(reinterpret_cast<TfLiteDepthwiseConvParams*>(node->builtin_data));
  const OpData& data = *(static_cast<OpData*>(node->user_data));

  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kDepthwiseConvOutputTensor);
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvWeightsTensor);
  const TfLiteEvalTensor* bias =
      (NumInputs(node) == 3)
          ? tflite::micro::GetEvalInput(context, node, kDepthwiseConvBiasTensor)
          : nullptr;

  EvalQuantizedPerChannel16x8(context, node, params, data, input, filter, bias,
                              output);
  return kTfLiteOk;
}

TfLiteStatus EvalInt4(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->user_data != nullptr);
  TFLITE_DCHECK(node->builtin_data != nullptr);

  const auto& params =
      *(reinterpret_cast<TfLiteDepthwiseConvParams*>(node->builtin_data));
  const OpData& data = *(static_cast<OpData*>(node->user_data));

  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kDepthwiseConvOutputTensor);
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kDepthwiseConvWeightsTensor);
  const TfLiteEvalTensor* bias =
      (NumInputs(node) == 3)
          ? tflite::micro::GetEvalInput(context, node, kDepthwiseConvBiasTensor)
          : nullptr;

  EvalQuantizedPerChannelInt4(context, node, params, data, input, filter, bias,
                              output);
  return kTfLiteOk;
}

}  // namespace

TFLMRegistration Register_DEPTHWISE_CONV_2D() {
  return tflite::micro::RegisterOp(Init, Prepare, Eval);
}

TFLMRegistration Register_DEPTHWISE_CONV_2D_INT8() {
  return tflite::micro::RegisterOp(Init, Prepare, EvalInt8);
}

TFLMRegistration Register_DEPTHWISE_CONV_2D_INT16() {
  return tflite::micro::RegisterOp(Init, Prepare, EvalInt16x8);
}

TFLMRegistration Register_DEPTHWISE_CONV_2D_INT4() {
  return tflite::micro::RegisterOp(Init, Prepare, EvalInt4);
}

}  // namespace tflite
