/***************************************************************************
 *
 * Copyright 2015-2021 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "hal_trace.h"
#include "i2s_audio_primitive.h"

#define DUMMY_DATA 0x5D5D

void audio_data_dump(uint8_t *buf, uint32_t samp_size, uint32_t chan_num, uint32_t samp_num)
{
    if (samp_size == 2) {
        int16_t *d = (int16_t *)buf;
        uint32_t i;
        TRACE(1, "AUD_DATA_DUMP16: size=%d, chan=%d, num=%d",samp_size, chan_num, samp_num);
        for(i = 0; i < samp_num; i += 8) {
            TRACE(1, "%d %d %d %d %d %d %d %d",
                d[i+0],d[i+1],d[i+2],d[i+3],d[i+4],d[i+5],d[i+6],d[i+7]);
        }
    } else if (samp_size == 3) {
        int32_t *d = (int32_t *)buf;
        uint32_t i;
        TRACE(1, "AUD_DATA_DUMP32: size=%d, chan=%d, num=%d",samp_size, chan_num, samp_num);
        for(i = 0; i < samp_num; i += 8) {
            TRACE(1, "%d %d %d %d %d %d %d %d",
                d[i+0],d[i+1],d[i+2],d[i+3],d[i+4],d[i+5],d[i+6],d[i+7]);
        }
    } else {
        int32_t *d = (int32_t *)buf;
        uint32_t i;
        TRACE(1, "AUD_DATA_DUMP32: size=%d, chan=%d, num=%d",samp_size, chan_num, samp_num);
        for(i = 0; i < samp_num; i += 8) {
            TRACE(1, "%d %d %d %d %d %d %d %d",
                d[i+0],d[i+1],d[i+2],d[i+3],d[i+4],d[i+5],d[i+6],d[i+7]);
        }
    }
}

void audio_data_gen(uint8_t *buf, uint32_t samp_rate, uint32_t samp_size, uint32_t chan_num, uint32_t samp_num)
{
    static int16_t tone_48k_16b_1ch[] = {
        0,2500,5000,7500,10000,12500,15000,17500,20000,22500,25000,27500,
        27500,25000,22500,20000,17500,15000,12500,10000,7500,5000,2500,1,
        -1,-2500,-5000,-7500,-10000,-12500,-15000,-17500,-20000,-22500,-25000,-27500,
        -27500,-25000,-22500,-20000,-17500,-15000,-12500,-10000,-7500,-5000,-2500,-2};

    static int32_t tone_48k_24b_1ch[] = {
        31,250000,500000,750000,1000000,1250000,1500000,1750000,2000000,2250000,2500000,2750000,
        2750000,2500000,2250000,2000000,1750000,1500000,1250000,1000000,750000,500000,250000,41,
        -51,-250000,-500000,-750000,-1000000,-1250000,-1500000,-1750000,-2000000,-2250000,-2500000,-2750000,
        -2750000,-2500000,-2250000,-2000000,-1750000,-1500000,-1250000,-1000000,-750000,-500000,-250000,-61};

    static int32_t tone_48k_32b_1ch[] = {
        3,250000,500000,750000,1000000,1250000,1500000,1750000,2000000,2250000,2500000,2750000,
        2750000,2500000,2250000,2000000,1750000,1500000,1250000,1000000,750000,500000,250000,4,
        -5,-250000,-500000,-750000,-1000000,-1250000,-1500000,-1750000,-2000000,-2250000,-2500000,-2750000,
        -2750000,-2500000,-2250000,-2000000,-1750000,-1500000,-1250000,-1000000,-750000,-500000,-250000,-6};

    static int16_t tone_16k_16b_1ch[] = {
        7,15000,27500,32500,
        32500,27500,15000, 8,
        -9,-15000,-27500,-32500,
        -32500, -27500, -15000, -10};

    static int32_t tone_16k_24b_1ch[] = {
        15,150000,275000,325000,
        325000,275000,150000, 16,
        -17,-150000,-275000,-325000,
        -325000, -275000, -150000, -18};

    static int32_t tone_16k_32b_1ch[] = {
        11,1500000,2750000,3250000,
        3250000,2750000,1500000, 12,
        -13,-1500000,-2750000,-3250000,
        -3250000, -2750000, -1500000, -14};

    uint32_t i=0,j=0,k=0;

    TRACE(1, "%s: samp_rate=%d, samp_size=%d, chan_num=%d, samp_num=%d",__func__,
        samp_rate, samp_size, chan_num, samp_num);

    if (samp_rate == 48000) {
        if (samp_size == 2) {
            int16_t *d = (int16_t *)buf;
            int16_t *src = tone_48k_16b_1ch;
            uint32_t src_size = ARRAY_SIZE(tone_48k_16b_1ch);

            for (k = 0; k < samp_num / chan_num; k++) {
                for (i = 0; i < chan_num;i++) {
                    d[i] = src[j];
                }
                d += chan_num;
                j++;
                if (j >= src_size) {
                    j = 0;
                }
            }
        } else if (samp_size == 3) {
            int32_t *d = (int32_t *)buf;
            int32_t *src = tone_48k_24b_1ch;
            uint32_t src_size = ARRAY_SIZE(tone_48k_24b_1ch);

            for (k = 0; k < samp_num / chan_num; k++) {
                for (i = 0; i < chan_num;i++) {
                    d[i] = src[j];
                }
                d += chan_num;
                j++;
                if (j >= src_size) {
                    j = 0;
                }
            }
        } else {
            int32_t *d = (int32_t *)buf;
            int32_t *src = tone_48k_32b_1ch;
            uint32_t src_size = ARRAY_SIZE(tone_48k_32b_1ch);

            for (k = 0; k < samp_num / chan_num; k++) {
                for (i = 0; i < chan_num;i++) {
                    d[i] = src[j];
                }
                d += chan_num;
                j++;
                if (j >= src_size) {
                    j = 0;
                }
            }
        }
    }
    else if (samp_rate == 16000) {
        if (samp_size == 2) {
            int16_t *d = (int16_t *)buf;
            int16_t *src = tone_16k_16b_1ch;
            uint32_t src_size = ARRAY_SIZE(tone_16k_16b_1ch);

            for (k = 0; k < samp_num / chan_num; k++) {
                for (i = 0; i < chan_num;i++) {
                    d[i] = src[j];
                }
                d += chan_num;
                j++;
                if (j >= src_size) {
                    j = 0;
                }
            }
        } else if (samp_size == 3) {
            int32_t *d = (int32_t *)buf;
            int32_t *src = tone_16k_24b_1ch;
            uint32_t src_size = ARRAY_SIZE(tone_16k_24b_1ch);

            for (k = 0; k < samp_num / chan_num; k++) {
                for (i = 0; i < chan_num;i++) {
                    d[i] = src[j];
                }
                d += chan_num;
                j++;
                if (j >= src_size) {
                    j = 0;
                }
            }
        } else {
            int32_t *d = (int32_t *)buf;
            int32_t *src = tone_16k_32b_1ch;
            uint32_t src_size = ARRAY_SIZE(tone_16k_32b_1ch);

            for (k = 0; k < samp_num / chan_num; k++) {
                for (i = 0; i < chan_num;i++) {
                    d[i] = src[j];
                }
                d += chan_num;
                j++;
                if (j >= src_size) {
                    j = 0;
                }
            }
        }
    }
    else {
        ASSERT(1, "%s: not support samprate %d", __func__, samp_rate);
    }
    audio_data_dump(buf, samp_size, chan_num, samp_num);
}

void memcpy_24bit_1ch_to_16bit_8ch_h8_l16(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 8) {
        dst[0] = (int16_t)(((*src) >> 16)&0xFF); //high 31:16
        dst[1] = (int16_t)(*src); //low 15:0
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst[4] = DUMMY_DATA;
        dst[5] = DUMMY_DATA;
        dst[6] = DUMMY_DATA;
        dst[7] = DUMMY_DATA;
        dst += 8;
        samp_num -= 8;
        src++;
    }
}

void memcpy_32bit_1ch_to_16bit_8ch_h16_l16(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 8) {
        dst[0] = (int16_t)((*src) >> 16); //high 31:16
        dst[1] = (int16_t)(*src); //low 15:0
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst[4] = DUMMY_DATA;
        dst[5] = DUMMY_DATA;
        dst[6] = DUMMY_DATA;
        dst[7] = DUMMY_DATA;
        dst += 8;
        samp_num -= 8;
        src++;
    }
}

void memcpy_32bit_1ch_to_16bit_8ch_l16_h16(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 8) {
        dst[0] = (int16_t)(*src); //low 15:0
        dst[1] = (int16_t)(*src>>16); //high 31:16
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst[4] = DUMMY_DATA;
        dst[5] = DUMMY_DATA;
        dst[6] = DUMMY_DATA;
        dst[7] = DUMMY_DATA;
        dst += 8;
        samp_num -= 8;
        src++;
    }
}



void memcpy_16bit_1ch_to_16bit_8ch(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int16_t *src = (int16_t *)s;

    while (samp_num >= 8) {
        dst[0] = *src++;
        dst[1] = DUMMY_DATA;
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst[4] = DUMMY_DATA;
        dst[5] = DUMMY_DATA;
        dst[6] = DUMMY_DATA;
        dst[7] = DUMMY_DATA;
        dst += 8;
        samp_num -= 8;
    }
}

void memcpy_16bit_1ch_to_16bit_4ch(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int16_t *src = (int16_t *)s;

    while (samp_num >= 4) {
        dst[0] = *src++;
        dst[1] = DUMMY_DATA;
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst += 4;
        samp_num -= 4;
    }
}

void memcpy_16bit_1ch_to_16bit_2ch(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int16_t *src = (int16_t *)s;

    while (samp_num >= 2) {
        dst[0] = *src++;
        dst[1] = DUMMY_DATA;
        dst += 2;
        samp_num -= 2;
    }
}

void memcpy_16bit_1ch_mono_to_16bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int16_t *dst = (int16_t *)d;
    int16_t *src = (int16_t *)s;

    while (samp_num >= 2) {
        dst[0] = *src++;
        dst[1] = dst[0];
        dst += 2;
        samp_num -= 2;
    }
}

void memcpy_32bit_1ch_to_32bit_8ch(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int32_t *dst = (int32_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 8) {
        dst[0] = *src++;
        dst[1] = DUMMY_DATA;
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst[4] = DUMMY_DATA;
        dst[5] = DUMMY_DATA;
        dst[6] = DUMMY_DATA;
        dst[7] = DUMMY_DATA;
        dst += 8;
        samp_num -= 8;
    }
}

void memcpy_32bit_1ch_to_32bit_4ch(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int32_t *dst = (int32_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 4) {
        dst[0] = *src++;
        dst[1] = DUMMY_DATA;
        dst[2] = DUMMY_DATA;
        dst[3] = DUMMY_DATA;
        dst += 4;
        samp_num -= 4;
    }
}

void memcpy_32bit_1ch_to_32bit_2ch(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int32_t *dst = (int32_t *)d;
    int32_t *src = (int32_t *)s;

//    TRACE(1, "32B_2CH: src=%d,%d,%d,%d", src[0],src[1],src[2],src[3]);

    while (samp_num >= 2) {
        dst[0] = *src++;
        dst[1] = DUMMY_DATA;
        dst += 2;
        samp_num -= 2;
    }
}

void memcpy_32bit_1ch_mono_to_32bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int32_t *dst = (int32_t *)d;
    int32_t *src = (int32_t *)s;

//    TRACE(1, "32B_2CH: src=%d,%d,%d,%d", src[0],src[1],src[2],src[3]);

    while (samp_num >= 2) {
        dst[0] = *src++;
        dst[1] = src[0];
        dst += 2;
        samp_num -= 2;
    }
}

void memcpy_24bit_1ch_mono_to_h24_32bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int32_t *dst = (int32_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 2) {
        dst[0] = *src<<8;
        dst[1] = *src<<8;
        dst += 2;
        src += 1;
        samp_num -= 2;
    }
}

void memcpy_24bit_1ch_mono_to_l24_32bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num)
{
    int32_t *dst = (int32_t *)d;
    int32_t *src = (int32_t *)s;

    while (samp_num >= 2) {
        dst[0] = *src;
        dst[1] = *src;
        dst += 2;
        src += 1;
        samp_num -= 2;
    }
}

