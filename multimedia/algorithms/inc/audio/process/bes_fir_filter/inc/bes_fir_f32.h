#ifndef __BES_FIR_F32_H__
#define __BES_FIR_F32_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t numTaps;           /**< number of coefficients in the filter. */
    float *pState;              /**< points to the state variable array. The array is of length numTaps+blockSize-1. */
} bes_fir_instance_f32;

bes_fir_instance_f32 *bes_fir_f32_create(uint16_t numTaps, uint32_t blockSize);

int bes_fir_f32_destroy(bes_fir_instance_f32 *S);

void bes_fir_init_f32(
      bes_fir_instance_f32 * S,
      uint16_t numTaps,
      float * pState,
      uint32_t blockSize);
 
void bes_fir_f32(
      bes_fir_instance_f32 * S,
      float * pSrc,
      float * pDst,
      float * coeffs,
      uint32_t blockSize);

#ifdef __cplusplus
}
#endif

#endif