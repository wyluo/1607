#ifndef SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_HOTWORD_DSP_API_H_
#define SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_HOTWORD_DSP_API_H_

#include <stddef.h>

// This API creates a global singleton behind the scenes. It's the caller's
// responsibility to store the contents of the model and arena buffers in
// aligned memory and pass its pointers to this library.

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

// Specifies the required alignment for the hotword_memmap.
#define kGoogleHotwordRequiredDataAlignment 16

// The audio buffer is input to the model in blocks of 160 (10 msec @ 16 kHz)
// 16-bit samples
#define kGoogleHotwordInBlockSize 160

// Called to set up a Google hotword engine.
// model is the hotword model file (read-only)
// arena is a (read/write) memory allocation for the model's exclusive use.
// model and arena must be aligned to kGoogleHotwordRequiredDataAlignment
// model_size and arena_size must be specified in bytes.
// Returns 0 if successful, and a non-zero error code otherwise.
int GoogleHotwordDspLoad(const void* model,
                         size_t model_size,
                         void* arena,
                         size_t arena_size);

// Call with every block of samples to process. If a hotword is detected, this
// function returns the index of the hotword that was detected, otherwise 0.
// The preamble_length_ms will be set by the callee to the number of
// milliseconds of buffered audio to be transferred to the host for
// verification.
int GoogleHotwordDspProcess(const void* samples, int num_samples,
                            int* preamble_length_ms);

// If there's a break in the audio stream (e.g. when Sound Activity Detection is
// enabled), call this before any subsequent calls to GoogleHotwordDspProcess.
void GoogleHotwordDspReset(void);

// Returns the maximum possible audio preamble length in milliseconds.
int GoogleHotwordDspGetMaximumAudioPreambleMs(void);

// Returns an internal version number that this library was built at.
int GoogleHotwordVersion(void);

// Returns the DSP platform identifier null terminated string
const char *GoogleHotwordDspIdentifier(void);

#ifdef __cplusplus
}  // extern "C"
#endif  // __cplusplus

#endif  // SPEECH_MICRO_TENSORFLOW_LITE_MICRO_API_HOTWORD_DSP_API_H_
