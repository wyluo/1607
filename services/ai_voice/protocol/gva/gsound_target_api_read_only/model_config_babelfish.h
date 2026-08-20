#ifndef SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_BABELFISH_H_
#define SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_BABELFISH_H_

#include "tensorflow/lite/micro/kernels/register_speech_micro_ops.h"

#include "tensorflow/lite/micro/audio_frontend/micro/kernels/register_audio_frontend_ops.h"
#include "tensorflow/lite/micro/compatibility.h"
#include "tensorflow/lite/micro/kernels/add.h"
#include "tensorflow/lite/micro/kernels/fully_connected.h"
#include "tensorflow/lite/micro/kernels/mul.h"
#include "tensorflow/lite/micro/kernels/softmax.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

// Op resolver for wideband models
class HotwordBabelfishOpResolver : public tflite::MicroMutableOpResolver<25> {
 public:
  HotwordBabelfishOpResolver() {
    // Audio frontend ops
    AddCustom("Energy", ::tflite::Register_ENERGY());
    AddCustom("FftAutoScale", ::tflite::Register_FFT_AUTO_SCALE());
    AddCustom("FilterBank", ::tflite::Register_FILTER_BANK());
    AddCustom("FilterBankLog", ::tflite::Register_FILTER_BANK_LOG());
    AddCustom("FilterBankSpectralSubtraction",
              ::tflite::Register_FILTER_BANK_SPECTRAL_SUBTRACTION());
    AddCustom("FilterBankSquareRoot",
              ::tflite::Register_FILTER_BANK_SQUARE_ROOT());
    AddCustom("Framer", ::tflite::Register_FRAMER());
    AddCustom("Pcan", ::tflite::micro::speech_micro::Register_PCAN());
    AddCustom("Rfft", ::tflite::Register_RFFT_INT16());
    AddCustom("Stacker", ::tflite::Register_STACKER());
    AddCustom("Window", ::tflite::Register_WINDOW());

    // NN ops
    AddAdd(::tflite::Register_ADD_INT8());
    AddCast();
    AddConcatenation();
    AddDepthwiseConv2D();
    AddFullyConnected(::tflite::Register_FULLY_CONNECTED_INT8());
    AddIf();
    AddMul(::tflite::Register_MUL_INT8());
    AddQuantize();
    AddReshape();
    AddSlice();
    AddSoftmax(tflite::Register_SOFTMAX_INT8());
    AddStridedSlice();

    // Classifier
    AddCustom("BasicClassifier",
              ::tflite::micro::speech_micro::Register_BASIC_CLASSIFIER());
  }

 private:
  TF_LITE_REMOVE_VIRTUAL_DELETE
};

constexpr int kHotwordBabelfishNoneStateInputTensorNum = 1;
constexpr int kHotwordBabelfishNoneStateOutputTensorNum = 3;
constexpr int kHotwordBabelfishStateTensorNum = 7;

#endif  // SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_BABELFISH_H_
