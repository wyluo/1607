#ifndef SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_WIDEBAND_H_
#define SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_WIDEBAND_H_

#include "tensorflow/lite/micro/kernels/register_speech_micro_ops.h"

#include "tensorflow/lite/micro/audio_frontend/micro/kernels/register_audio_frontend_ops.h"
#include "tensorflow/lite/micro/compatibility.h"
#include "tensorflow/lite/micro/kernels/fully_connected.h"
#include "tensorflow/lite/micro/kernels/softmax.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"

// Op resolver for wideband models
class HotwordWidebandOpResolver : public tflite::MicroMutableOpResolver<19> {
 public:
  HotwordWidebandOpResolver() {
    // Audio frontend ops
    AddCast();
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
    AddFullyConnected(::tflite::Register_FULLY_CONNECTED_INT8());
    AddIf();
    AddQuantize();
    AddReshape();
    AddSoftmax(tflite::Register_SOFTMAX_INT8_INT16());
    AddSvdf();

    // Classifier
    AddCustom("BasicClassifier",
              ::tflite::micro::speech_micro::Register_BASIC_CLASSIFIER());
  }

 private:
  TF_LITE_REMOVE_VIRTUAL_DELETE
};

constexpr int kHotwordWidebandNoneStateInputTensorNum = 1;
constexpr int kHotwordWidebandNoneStateOutputTensorNum = 3;
constexpr int kHotwordWidebandStateTensorNum = 0;

#endif  // SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_WIDEBAND_H_
