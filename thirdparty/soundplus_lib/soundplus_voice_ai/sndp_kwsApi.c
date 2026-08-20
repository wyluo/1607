#include "arm_math.h"
#include "kwslib_api.h"
#ifndef WIN32
#include "heap_api.h"
#include "hal_trace.h"
#else
#include <stdio.h>
#include <stdlib.h>
#define med_malloc malloc
#define med_free free
typedef unsigned char               bool;
#define true                        1
#define false                       0
#define TRACE printf
#endif
#define DELAY		(70)
#define FRMLEN		(240)
#define REFBUFLEN	(DELAY + FRMLEN)

#define SNDP_KWS_AEC_ENABLE     (0)

#if SNDP_KWS_AEC_ENABLE
static void *pBuff_Aec = NULL;
#endif

static short *pRef_align = NULL;
static void *pBuff_Dnn = NULL;

static int soundplus_inited = 0;

static heap_handle_t g_kws_heap = NULL;
#define KWS_HEAP_SIZE   36*1024
uint8_t g_kws_heap_array[KWS_HEAP_SIZE];

void kws_heap_init(void *begin_addr, size_t size)
{
    if (g_kws_heap == NULL)
        g_kws_heap = heap_register(begin_addr, size);
}

void *kws_malloc(size_t size)
{
    if (size == 0)
        return NULL;

    if (g_kws_heap)
    {
        return heap_malloc(g_kws_heap, size);
    }
    return NULL;
}

void kws_free(void *p)
{
    if (p)
    {
        if (g_kws_heap)
        {
            heap_free(g_kws_heap, p);
            return;
        }
    }
    ASSERT(0,"kws_free p=0x%x,g_kws_heap=0x%x",(uint32_t)p,(uint32_t)g_kws_heap);
}

int soundplus_kws_init()
{
#if SNDP_KWS_AEC_ENABLE
    int memsize_aec;
#endif
    int memsize_dnn;
    
    if (soundplus_inited) {return -1;}
    kws_heap_init(g_kws_heap_array,KWS_HEAP_SIZE);
#if SNDP_KWS_AEC_ENABLE
    memsize_aec = sndp_kws_AecMemBufSizeInBytes();
    pBuff_Aec = (void *)kws_malloc(memsize_aec);
	if(pBuff_Aec == NULL) {return -1;}
    TRACE(1,"memsize_aec=%d", memsize_aec);
    pRef_align = (short *)kws_malloc(REFBUFLEN * sizeof(short));
    if(pRef_align == NULL) {return -1;}
    sndp_kws_AecInit(pBuff_Aec, memsize_aec);
#endif

    memsize_dnn = sndp_get_kws_dnn_size();
    TRACE(1,"memsize_dnn=%d", memsize_dnn);
    pBuff_Dnn = (void *)kws_malloc(memsize_dnn);
	if(pBuff_Dnn == NULL) {return -1;}
    sndp_set_kws_dnn_buf(pBuff_Dnn, memsize_dnn);
    sndp_kws_dnn_init();
    
    soundplus_inited = 1;

    return 0;
}

int soundplus_kws_deinit(void)
{
#if SNDP_KWS_AEC_ENABLE
    if(pBuff_Aec)
    {   
	    kws_free((void *)pBuff_Aec);
        pBuff_Aec = NULL;
    }
#endif
    if(pRef_align)
    {   
	    kws_free((void *)pRef_align);
        pRef_align = NULL;
    }
    if(pBuff_Dnn)
    {   
	    kws_free((void *)pBuff_Dnn);
        pBuff_Dnn = NULL;
    }
    soundplus_inited = 0;
    g_kws_heap = 0;
    return 0;
}

int soundplus_kws_deal_Aec(short* out, short* in, short* ref, int numsamples)
{
    int i;
    float tmpAbs;
    float inM[240] = {0};
    float inR[240] = {0};
#if !SNDP_KWS_AEC_ENABLE
    return 0;
#endif
    
	memmove(pRef_align, pRef_align+FRMLEN, sizeof(short)*DELAY);
	memcpy(pRef_align+DELAY, ref, sizeof(short)*FRMLEN);

    for(i=0; i<numsamples; i++)
    {
        inM[i] = in[i];
        inR[i] = pRef_align[i];
    }
    sndp_kws_AecProcess(inM, inM, inR, numsamples);
    
	for(i=0; i<numsamples; i++)
	{
		tmpAbs = inM[i];
		if (tmpAbs < -32768) tmpAbs = -32768;
		if (tmpAbs > 32767) tmpAbs = 32767;
        out[i] = (short)tmpAbs;
	}

    return 0;
}

int soundplus_kws_recognition(short* in, int numsamples)
{
    int score = 0;
    int ret = -1;
    ret = sndp_kws_dnn_process(NULL, NULL, NULL, in, numsamples, NULL, NULL, 0, &score, NULL, NULL);
    if (ret != -1)
        TRACE(1,"score=%d", score);
    return ret;
}


