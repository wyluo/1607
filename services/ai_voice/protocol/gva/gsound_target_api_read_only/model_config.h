#ifndef SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_H_
#define SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_H_

#include <cstddef>

// Models can have one or two types of input/output tensors:
// "None state" tensors: hold the model's inputs and outputs.
//    The caller writes to non-state input tensors before each model invocation,
//    invokes the model, the reads the result from the non-state output tensors.
// "State" tensors - hold the model's internal state.
//     After each invocation, the user copies the contents of the output state
//    tensors to the input state tensors. The number, type and dimensions of the
//    input and output state tensors must match.
// Number of input tensors = state + non-state input tensors
// Number of output tensors = state + non-state output tensors
// Models trained with the legacy "estimator" framework didn't use state tensors
//  i.e. they maintained their state internally.
// Models trained with Babelfish maintain their state externally, so they don't
// have input and output state tensors.
extern int kNoneStateInputTensorNum;
extern int kNoneStateOutputTensorNum;
extern int kStateTensorNum;

// The op resolver size and alignment vary for different models.
// The memory is allocated by the caller and the resolver constructed
// by InitOpResolver()
void GetOpResolverSizeAndAlignment(size_t *size, size_t *alignment);
void InitOpResolver(void *ptr);

#endif  // SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_MODEL_CONFIG_H_
