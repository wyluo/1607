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

#include "tensorflow/lite/kernels/internal/reference/fully_connected.h"

#include "dsp/matrix_functions.h"
#include "arm_nnfunctions.h"
#include "beco_nn/beco_nnfunctions.h"
#include "tensorflow/lite/c/builtin_op_data.h"
#include "tensorflow/lite/c/common.h"
#include "tensorflow/lite/kernels/internal/common.h"
#include "tensorflow/lite/kernels/internal/portable_tensor_utils.h"
#include "tensorflow/lite/kernels/internal/quantization_util.h"
#include "tensorflow/lite/kernels/internal/reference/integer_ops/fully_connected.h"
#include "tensorflow/lite/kernels/internal/tensor_ctypes.h"
#include "tensorflow/lite/kernels/kernel_util.h"
#include "tensorflow/lite/micro/kernels/fully_connected.h"
#include "tensorflow/lite/micro/kernels/kernel_util.h"
#include "tensorflow/lite/micro/micro_arena_constants.h"
#include "tensorflow/lite/micro/micro_log.h"

namespace tflite {
namespace {

struct OpData {
  OpDataFullyConnected reference_op_data;

  // Index to buffers for optimizations if applicable.
  int buffer_idx;

  int32_t batches;
  int32_t dim_vec;
  int32_t dim_col;

  int8_t *beco_weights;
  bool is_weight_converted;
  int32_t *beco_bias;
  bool is_bias_converted;
};

void* Init(TfLiteContext* context, const char* buffer, size_t length) {
  TFLITE_DCHECK(context->AllocatePersistentBuffer != nullptr);
  return context->AllocatePersistentBuffer(context, sizeof(OpData));
}

#if !defined(TFLITE_WEIGHT_2_BECO)
void add_input_zp_2_bias_fc(int32_t *bias,
                            int8_t *weight,
                            int input_offset,
                            int dim_vec,
                            int dim_col)
{
  for (int i = 0; i < dim_col; i++) {
    int sum = 0;
    for (int j = 0; j < dim_vec; j++) {
        sum += weight[j*dim_col + i] * input_offset;
    }
    bias[i] += sum;
  }
}

void fc_data_transpose(int8_t *src, int8_t *dst, int rows, int cols)
{
  arm_matrix_instance_q7 pISrc;
  pISrc.numRows = rows;
  pISrc.numCols = cols;
  pISrc.pData = src;
  arm_matrix_instance_q7 pIDst;
  pIDst.numRows = cols;
  pIDst.numCols = rows;
  pIDst.pData = dst;
  arm_mat_trans_q7(&pISrc, &pIDst);
}
#endif

TfLiteStatus Prepare(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->user_data != nullptr);
  TFLITE_DCHECK(node->builtin_data != nullptr);

  OpData* data = static_cast<OpData*>(node->user_data);
  const auto params =
      static_cast<const TfLiteFullyConnectedParams*>(node->builtin_data);

  MicroContext* micro_context = GetMicroContext(context);
  TfLiteTensor* input =
      micro_context->AllocateTempInputTensor(node, kFullyConnectedInputTensor);
  TF_LITE_ENSURE(context, input != nullptr);
  TfLiteTensor* filter = micro_context->AllocateTempInputTensor(
      node, kFullyConnectedWeightsTensor);
  TF_LITE_ENSURE(context, filter != nullptr);
  TfLiteTensor* bias =
      micro_context->AllocateTempInputTensor(node, kFullyConnectedBiasTensor);
  TfLiteTensor* output = micro_context->AllocateTempOutputTensor(
      node, kFullyConnectedOutputTensor);
  TF_LITE_ENSURE(context, output != nullptr);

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

  const RuntimeShape filter_shape = GetTensorShape(filter);
  const RuntimeShape output_shape = GetTensorShape(output);
  const int filter_dim_count = filter_shape.DimensionsCount();
  const int output_dim_count = output_shape.DimensionsCount();

  TFLITE_DCHECK_GE(output_dim_count, 2);
  TFLITE_DCHECK_LE(output_dim_count, 4);

  data->batches = FlatSizeSkipDim(output_shape, output_dim_count - 1);
  data->dim_vec = filter_shape.Dims(filter_dim_count - 1);
  data->dim_col = output_shape.Dims(output_dim_count - 1);

  cmsis_nn_dims output_dims;
  output_dims.n = data->batches;
  output_dims.h = 1;
  output_dims.w = 1;
  output_dims.c = data->dim_col;

#if !defined(TFLITE_WEIGHT_2_BECO)
  // convert weights and bias
  data->is_weight_converted = false;
  data->is_bias_converted = false;
  if (filter->type == kTfLiteInt8) {
    int beco_weights_len = data->dim_vec * data->dim_col;
    data->beco_weights =
        static_cast<int8_t*>(context->AllocatePersistentBuffer(
            context, beco_weights_len * sizeof(int8_t)));
    int8_t* original_weights = (int8_t*)static_cast<const int8_t*>(filter->data.data);
    fc_data_transpose(original_weights, data->beco_weights, data->dim_col, data->dim_vec);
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
          add_input_zp_2_bias_fc(data->beco_bias, data->beco_weights, zp,
                                 data->dim_vec, data->dim_col);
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
          add_input_zp_2_bias_fc(data->beco_bias, data->beco_weights, zp,
                                 data->dim_vec, data->dim_col);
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
  }
#endif

  // Set buffer index to a reset value
  data->buffer_idx = -1;

  TF_LITE_ENSURE_STATUS(CalculateOpDataFullyConnected(
      context, params->activation, input->type, input, filter, bias, output,
      &(data->reference_op_data)));

  //  Currently only Int8 is supported for per channel quantization.
  TF_LITE_ENSURE(
      context, !data->reference_op_data.is_per_channel ||
                   (data->reference_op_data.is_per_channel &&
                    input->type == kTfLiteInt8 && filter->type != kTfLiteInt4));

  int32_t buf_size = 0;
  if (input->type == kTfLiteInt16) {
    TF_LITE_ENSURE_EQ(context, input->params.zero_point, 0);
    TF_LITE_ENSURE_EQ(context, output->params.zero_point, 0);
    buf_size = beco_fully_connected_s16_get_buffer_size(&output_dims);
  } else if (input->type == kTfLiteInt8 && filter->type != kTfLiteInt4) {
    buf_size = beco_fully_connected_s8_get_buffer_size(&output_dims);
  }

  if (buf_size > 0) {
    TF_LITE_ENSURE_STATUS(context->RequestScratchBufferInArena(
        context, buf_size, &data->buffer_idx));
  }

  micro_context->DeallocateTempTfLiteTensor(output);
  micro_context->DeallocateTempTfLiteTensor(input);
  micro_context->DeallocateTempTfLiteTensor(filter);
  if (bias != nullptr) {
    micro_context->DeallocateTempTfLiteTensor(bias);
  }

  return kTfLiteOk;
}

void PopulateCommonParams(TfLiteContext* context,
                          cmsis_nn_per_tensor_quant_params* const quant_params,
                          cmsis_nn_dims* const input_dims,
                          cmsis_nn_dims* const filter_dims,
                          cmsis_nn_dims* const bias_dims,
                          cmsis_nn_dims* const output_dims,
                          cmsis_nn_context* const ctx, const OpData& data) {
  quant_params->multiplier = data.reference_op_data.output_multiplier;
  quant_params->shift = data.reference_op_data.output_shift;

  input_dims->n = data.batches;
  input_dims->h = 1;
  input_dims->w = 1;
  input_dims->c = data.dim_vec;

  filter_dims->n = data.dim_vec;
  filter_dims->h = 1;
  filter_dims->w = 1;
  filter_dims->c = data.dim_col;

  bias_dims->n = 1;
  bias_dims->h = 1;
  bias_dims->w = 1;
  bias_dims->c = data.dim_col;

  output_dims->n = data.batches;
  output_dims->h = 1;
  output_dims->w = 1;
  output_dims->c = data.dim_col;

  ctx->buf = nullptr;
  ctx->size = 0;
  if (data.buffer_idx > -1) {
    ctx->buf = context->GetScratchBuffer(context, data.buffer_idx);
  }
}

TfLiteStatus EvalQuantizedInt4(TfLiteContext* context, TfLiteNode* node,
                               const OpData& data,
                               const TfLiteEvalTensor* input,
                               const TfLiteEvalTensor* filter,
                               const TfLiteEvalTensor* bias,
                               TfLiteEvalTensor* output) {
  const RuntimeShape output_shape = tflite::micro::GetTensorShape(output);

  cmsis_nn_per_tensor_quant_params quant_params;
  cmsis_nn_dims input_dims;
  cmsis_nn_dims filter_dims;
  cmsis_nn_dims bias_dims;
  cmsis_nn_dims output_dims;
  cmsis_nn_context ctx;

  PopulateCommonParams(context, &quant_params, &input_dims, &filter_dims,
                       &bias_dims, &output_dims, &ctx, data);

  const int32_t* bias_data =
      tflite::micro::GetOptionalTensorData<int32_t>(bias);

  cmsis_nn_fc_params fc_params;
  fc_params.input_offset = -data.reference_op_data.input_zero_point;
  fc_params.output_offset = data.reference_op_data.output_zero_point;
  fc_params.filter_offset = 0;
  fc_params.activation.min = data.reference_op_data.output_activation_min;
  fc_params.activation.max = data.reference_op_data.output_activation_max;

  TF_LITE_ENSURE_EQ(
      context,
      arm_fully_connected_s4(
          &ctx, &fc_params, &quant_params, &input_dims,
          tflite::micro::GetTensorData<int8_t>(input), &filter_dims,
          tflite::micro::GetTensorData<int8_t>(filter), &bias_dims, bias_data,
          &output_dims, tflite::micro::GetTensorData<int8_t>(output)),
      ARM_CMSIS_NN_SUCCESS);

  return kTfLiteOk;
}

TfLiteStatus EvalQuantizedInt8(TfLiteContext* context, TfLiteNode* node,
                               const OpData& data,
                               const TfLiteEvalTensor* input,
                               const TfLiteEvalTensor* filter,
                               const TfLiteEvalTensor* bias,
                               TfLiteEvalTensor* output) {
  const RuntimeShape output_shape = tflite::micro::GetTensorShape(output);
  const int output_dim_count = output_shape.DimensionsCount();

  cmsis_nn_per_tensor_quant_params per_tensor_quant_params;
  cmsis_nn_dims input_dims;
  cmsis_nn_dims filter_dims;
  cmsis_nn_dims bias_dims;
  cmsis_nn_dims output_dims;
  cmsis_nn_context ctx;

  PopulateCommonParams(context, &per_tensor_quant_params, &input_dims,
                       &filter_dims, &bias_dims, &output_dims, &ctx, data);

  cmsis_nn_fc_params fc_params;
  fc_params.input_offset = -data.reference_op_data.input_zero_point;
  fc_params.filter_offset = -data.reference_op_data.filter_zero_point;
  fc_params.output_offset = data.reference_op_data.output_zero_point;
  fc_params.activation.min = data.reference_op_data.output_activation_min;
  fc_params.activation.max = data.reference_op_data.output_activation_max;

  if (data.is_weight_converted) {
    int32_t *bias_data = data.is_bias_converted ? data.beco_bias :
      (int32_t*)tflite::micro::GetOptionalTensorData<int32_t>(bias);
    int8_t* input_data = (int8_t*)tflite::micro::GetTensorData<int8_t>(input);
    int8_t* output_data = tflite::micro::GetTensorData<int8_t>(output);

    if (data.reference_op_data.is_per_channel) {
      cmsis_nn_per_channel_quant_params per_channel_quant_params = {
        data.reference_op_data.per_channel_output_multiplier,
        data.reference_op_data.per_channel_output_shift
      };
      for (int i = 0; i < data.batches; i++) {
        BECO_INIT();
        TF_LITE_ENSURE_EQ(
            context,
            beco_fully_connected_s8_pc(
                &ctx, &fc_params, &per_channel_quant_params, &input_dims,
                &input_data[i*data.dim_vec], &filter_dims,
                data.beco_weights, &bias_dims, bias_data,
                &output_dims, &output_data[i*data.dim_col]),
            ARM_CMSIS_NN_SUCCESS);
        BECO_EXIT();
      }
    } else {
      for (int i = 0; i < data.batches; i++) {
        BECO_INIT();
        TF_LITE_ENSURE_EQ(
            context,
            beco_fully_connected_s8(
                &ctx, &fc_params, &per_tensor_quant_params, &input_dims,
                &input_data[i*data.dim_vec], &filter_dims,
                data.beco_weights, &bias_dims, bias_data,
                &output_dims, &output_data[i*data.dim_col]),
            ARM_CMSIS_NN_SUCCESS);
        BECO_EXIT(0);
      }
    }
  }

  return kTfLiteOk;
}

TfLiteStatus EvalQuantizedInt16(TfLiteContext* context, TfLiteNode* node,
                                const OpData& data,
                                const TfLiteEvalTensor* input,
                                const TfLiteEvalTensor* filter,
                                const TfLiteEvalTensor* bias,
                                TfLiteEvalTensor* output) {
  cmsis_nn_per_tensor_quant_params quant_params;
  cmsis_nn_dims input_dims;
  cmsis_nn_dims filter_dims;
  cmsis_nn_dims bias_dims;
  cmsis_nn_dims output_dims;
  cmsis_nn_context ctx;

  PopulateCommonParams(context, &quant_params, &input_dims, &filter_dims,
                       &bias_dims, &output_dims, &ctx, data);

  cmsis_nn_fc_params fc_params;
  fc_params.input_offset = -data.reference_op_data.input_zero_point;
  fc_params.output_offset = data.reference_op_data.output_zero_point;
  fc_params.filter_offset = 0;
  fc_params.activation.min = data.reference_op_data.output_activation_min;
  fc_params.activation.max = data.reference_op_data.output_activation_max;

  if (data.is_weight_converted) {
    int32_t *bias_data = data.is_bias_converted ? data.beco_bias : nullptr;
    int16_t* input_data = (int16_t*)tflite::micro::GetTensorData<int16_t>(input);
    int16_t* output_data = tflite::micro::GetTensorData<int16_t>(output);

    for (int i = 0; i < data.batches; i++) {
      BECO_INIT();
      TF_LITE_ENSURE_EQ(
          context,
          beco_fully_connected_s16(
              &ctx, &fc_params, &quant_params, &input_dims,
              &input_data[i*data.dim_vec], &filter_dims,
              data.beco_weights, &bias_dims, bias_data,
              &output_dims, &output_data[i*data.dim_col]),
          ARM_CMSIS_NN_SUCCESS);
      BECO_EXIT(0);
    }
  }

  return kTfLiteOk;
}

TfLiteStatus Eval(TfLiteContext* context, TfLiteNode* node) {
  TFLITE_DCHECK(node->builtin_data != nullptr);
  const auto* params =
      static_cast<const TfLiteFullyConnectedParams*>(node->builtin_data);

  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedWeightsTensor);
  const TfLiteEvalTensor* bias =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedBiasTensor);
  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kFullyConnectedOutputTensor);

  TFLITE_DCHECK(node->user_data != nullptr);
  const OpData& data = *(static_cast<const OpData*>(node->user_data));

  // Checks in Prepare ensure input, output and filter types are all the same.
  switch (input->type) {
    case kTfLiteFloat32: {
      const float* bias_data =
          tflite::micro::GetOptionalTensorData<float>(bias);
      tflite::reference_ops::FullyConnected(
          FullyConnectedParamsFloat(params->activation),
          tflite::micro::GetTensorShape(input),
          tflite::micro::GetTensorData<float>(input),
          tflite::micro::GetTensorShape(filter),
          tflite::micro::GetTensorData<float>(filter),
          tflite::micro::GetTensorShape(bias), bias_data,
          tflite::micro::GetTensorShape(output),
          tflite::micro::GetTensorData<float>(output));
      break;
    }
    case kTfLiteInt8: {
      switch (filter->type) {
        case kTfLiteInt4:
          return EvalQuantizedInt4(context, node, data, input, filter, bias,
                                   output);
        case kTfLiteInt8:
          return EvalQuantizedInt8(context, node, data, input, filter, bias,
                                   output);
        default:
          MicroPrintf("Filter Type %s (%d) not supported.",
                      TfLiteTypeGetName(filter->type), filter->type);
          return kTfLiteError;
      }
      break;
    }
    case kTfLiteInt16: {
      return EvalQuantizedInt16(context, node, data, input, filter, bias,
                                output);
    }
    default: {
      MicroPrintf("Type %s (%d) not supported.", TfLiteTypeGetName(input->type),
                  input->type);
      return kTfLiteError;
    }
  }
  return kTfLiteOk;
}

TfLiteStatus EvalInt4(TfLiteContext* context, TfLiteNode* node) {
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedWeightsTensor);
  const TfLiteEvalTensor* bias =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedBiasTensor);
  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kFullyConnectedOutputTensor);

  TFLITE_DCHECK(node->user_data != nullptr);
  const OpData& data = *(static_cast<const OpData*>(node->user_data));

  // Checks in Prepare ensure input, output and filter types are all the same.
  if (input->type != kTfLiteInt8 && filter->type != kTfLiteInt4) {
    MicroPrintf("Type %s (%d) not supported.", TfLiteTypeGetName(input->type),
                input->type);
    return kTfLiteError;
  }

  return EvalQuantizedInt4(context, node, data, input, filter, bias, output);
}

// Note that the current function names are not ideal at all (this EvalInt8
// function internally calls EvalQuantizedInt8, and there is similar name
// aliasing in the Eval function too). We will be attempting to have a more
// descriptive naming convention but holding off on that for now, since the
// renaming might be coupled with reducing code duplication and some additional
// refactoring.
TfLiteStatus EvalInt8(TfLiteContext* context, TfLiteNode* node) {
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedWeightsTensor);
  const TfLiteEvalTensor* bias =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedBiasTensor);
  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kFullyConnectedOutputTensor);

  TFLITE_DCHECK(node->user_data != nullptr);
  const OpData& data = *(static_cast<const OpData*>(node->user_data));

  // Checks in Prepare ensure input, output and filter types are all the same.
  if (input->type != kTfLiteInt8) {
    MicroPrintf("Type %s (%d) not supported.", TfLiteTypeGetName(input->type),
                input->type);
    return kTfLiteError;
  }

  return EvalQuantizedInt8(context, node, data, input, filter, bias, output);
}

TfLiteStatus EvalInt16(TfLiteContext* context, TfLiteNode* node) {
  const TfLiteEvalTensor* input =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedInputTensor);
  const TfLiteEvalTensor* filter =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedWeightsTensor);
  const TfLiteEvalTensor* bias =
      tflite::micro::GetEvalInput(context, node, kFullyConnectedBiasTensor);
  TfLiteEvalTensor* output =
      tflite::micro::GetEvalOutput(context, node, kFullyConnectedOutputTensor);

  TFLITE_DCHECK(node->user_data != nullptr);
  const OpData& data = *(static_cast<const OpData*>(node->user_data));

  // Checks in Prepare ensure input, output and filter types are all the same.
  if (input->type != kTfLiteInt16) {
    MicroPrintf("Type %s (%d) not supported.", TfLiteTypeGetName(input->type),
                input->type);
    return kTfLiteError;
  }

  return EvalQuantizedInt16(context, node, data, input, filter, bias, output);
}

}  // namespace

TFLMRegistration Register_FULLY_CONNECTED() {
  return tflite::micro::RegisterOp(Init, Prepare, Eval);
}

TFLMRegistration Register_FULLY_CONNECTED_INT4() {
  return tflite::micro::RegisterOp(Init, Prepare, EvalInt4);
}

TFLMRegistration Register_FULLY_CONNECTED_INT8() {
  return tflite::micro::RegisterOp(Init, Prepare, EvalInt8);
}

TFLMRegistration Register_FULLY_CONNECTED_INT16() {
  return tflite::micro::RegisterOp(Init, Prepare, EvalInt16);
}

TFLMInferenceRegistration RegisterInference_FULLY_CONNECTED() {
  return tflite::micro::RegisterOp(Eval);
}

}  // namespace tflite
