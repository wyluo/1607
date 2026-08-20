#ifndef __LVAD_h__
#define __LVAD_h__

#include "base_types.h"

enum {
	LVAD_Status_Silence = 0,
	LVAD_Status_Start,
	LVAD_Status_Active,
	LVAD_Status_End,
};

#ifdef __cplusplus
extern "C"{
#endif

/**
 * LVAD_Init - Initialize a VAD object.
 *
 * nSampleRate: Sampling rate
 * nFrameStep: Length of input sample, must be power of 2
 *
 * Returns handle on success, NULL on error.
 */
HANDLE LVAD_Init(INT nSampleRate, INT nFrameStep, BYTE *lpbyMemPool, INT nMemSize, INT *pnErr);

/**
 * LVAD_Release - Release a VAD object.
 *
 * Returns 0 on success, otherwise on error.
 */
INT LVAD_Release(HANDLE hVAD);

INT LVAD_Reset(HANDLE hVAD);

/**
 * LVAD_CheckEPD - Check EPD status of current frame.
 *
 * Returns 0 if silence, 1 if voice start, and 2 if voice end.
 */
INT LVAD_CheckEPD(HANDLE hVAD, SHORT lpsSample[]);

INT LVAD_GetStartEPD(HANDLE hVAD);
INT LVAD_SetAsActive(HANDLE hVAD);
INT LVAD_ClearEPD(HANDLE hVAD);

INT LVAD_GetMemoryUsage(INT nSampleRate, INT nFrameStep);

#ifdef __cplusplus
}
#endif

#endif	//__LVAD_h__
