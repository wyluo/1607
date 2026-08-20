#ifndef _KWSLIB_API_H
#define _KWSLIB_API_H
#include "arm_math.h"
#include "stdio.h"
#ifdef __cplusplus
extern "C" {
#endif

char *sndp_kws_GetVersion(void);

int sndp_kws_AecMemBufSizeInBytes(void);
void sndp_kws_AecInit(void *membuf, int memsize);
void sndp_kws_AecProcess(float *outY, float *inX, float *ref, int numsamples);

int sndp_get_kws_dnn_size();
int sndp_set_kws_dnn_buf(void *p_buf, int buf_size);
void sndp_kws_dnn_init();
int sndp_kws_dnn_process(int* classindex, int* classscore, char** classname,
    short* samps, int numsamples,
    const char** kws_name,
    char* verbose_info, int bufsize,
    int* sum_of_subword_scores,
    q7_t* model_scores, int* num_models);

#ifdef __cplusplus
}
#endif

#endif //#ifndef _KWSLIB_API_H