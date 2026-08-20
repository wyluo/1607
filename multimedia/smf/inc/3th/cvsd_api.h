/*
 * cvsd_api.h
 *
 *  Created on: 2021Äê3ÔÂ12ÈÕ
 *      Author: DELL
 */

#ifndef __CVSP_API_H__
#define __CVSP_API_H__

#include <stdbool.h>

#ifndef EXTERNC
#ifndef __cplusplus
#define EXTERNC
#else
#define EXTERNC extern "C"
#endif
#endif

//encoder
EXTERNC int cvsd_encoder_get_size();
EXTERNC bool cvsd_encoder_init(void *hd);
EXTERNC int cvsd_encode(void* hd, short *pInPutData, short *pOutPutdata, int samples);

//decoder
EXTERNC int cvsd_decoder_get_size();
EXTERNC bool cvsd_decoder_init(void* hd);
EXTERNC int cvsd_decode(void* hd, short *pInPutData, short *pOutPutdata, int samples);


#endif /*  */
