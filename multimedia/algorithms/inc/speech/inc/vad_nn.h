
#ifndef __VAD_NN_H__
#define __VAD_NN_H__

#ifdef __cplusplus
extern "C" {
#endif

struct VadNnState_;

typedef struct VadNnState_ VadNnState;
typedef struct DenoiseState DenoiseState;

VadNnState *vad_nn_create(int32_t sample_rate, int32_t frame_size);
int32_t vad_nn_destroy(VadNnState *st);
float vad_nn_process(VadNnState *st, int16_t *pcm_buf, int32_t pcm_len);

#ifdef __cplusplus
}
#endif
#endif
