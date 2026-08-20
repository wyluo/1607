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
#ifdef MTEST_AUD_ADDA_TOOL
#include "string.h"
#include "math.h"
#include "cmsis.h"
#include "arm_math.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_aud.h"
#include "hal_uart.h"
#include "tgt_hardware.h"
#include "audioflinger.h"
#include "analog.h"
#include "aud_wave.h"
#include "aud_adda_loop.h"
#include "aud_adda_tool.h"

//#define ADDA_TOOL_PRINT_ADC_DATA
//#define ADDA_TOOL_PRINT_DAC_DATA
//#define ADDA_TOOL_DUMP_FFT_DATA        (0)

#define AUD_WAVE_BUF_SIZE (48*1024)
#define ADC_DATA_SKIP_CNT (20)

#define MDELAY(ms) hal_sys_timer_delay(MS_TO_TICKS(ms))

static aud_wave_t *play_wave = NULL;
static aud_wave_t aud_wave[ADDA_TOOL_WAVE_QTY];
static enum ADDA_TOOL_WAVE_TYPE_T play_wave_type = ADDA_TOOL_WAVE_OUT;
static uint32_t aud_wave_buf_idx = 0;
static uint8_t  aud_wave_buf[AUD_WAVE_BUF_SIZE];

#define FLOAT_I(f)       ((int)(f))
#define FLOAT_P(f)       ((int)((int)((f)*1000000.0)-(int)(f)*1000000))
#define DOUBLE_I(f)      ((long long int)(f))
#define DOUBLE_P(f)      ((long long int)((long long int)((f)*(double)1000.0)-(long long int)(f)*(double)1000))

#define FFT_WIN
#define FFT_SAMP_COUNT   (512)
#define FFT_DIV          (32767.0f*512)
#define FFT_BUFF_SIZE    (4*1024)
#define FFT_CFG_BUF_SIZE (8*1024)

POSSIBLY_UNUSED static float adda_snr_db = 0.0f;
POSSIBLY_UNUSED static float adda_thd_db = 0.0f;
POSSIBLY_UNUSED static float fft_buffer[FFT_BUFF_SIZE];
POSSIBLY_UNUSED static float fft2_buffer[FFT_SAMP_COUNT];

typedef struct {
    float in[FFT_CFG_BUF_SIZE];
    float *out;
    arm_rfft_fast_instance_f32 fft;
    int N;
    int mode;
    bool init;
} fft_cfg_t;

POSSIBLY_UNUSED static fft_cfg_t fft_cfg;

int adda_tool_init_wave(enum ADDA_TOOL_WAVE_TYPE_T type,
    uint32_t f, uint32_t fs, uint32_t bits, uint32_t chan_num, uint32_t ms)
{
    uint32_t samp_size, buf_size;
    float *buf;
    aud_wave_t *wave = &aud_wave[type];

    TRACE(1, "%s: type=%d, f=%d Hz, fs=%d Hz, bits=%d, chan_num=%d",
        __func__, type, f, fs, bits, chan_num);

    // allocate buffer for wave
    samp_size = (bits == 24 ? 4 : (bits / 8));
    buf_size = (fs / 1000) * samp_size * chan_num * ms;
    ASSERT(buf_size <= (AUD_WAVE_BUF_SIZE - aud_wave_buf_idx),
        "alloc buffer failed: buf_size=%d, idx=%d", buf_size, aud_wave_buf_idx);

    buf = (float *)&aud_wave_buf[aud_wave_buf_idx];
    aud_wave_buf_idx += buf_size;
    TRACE(1, "buf_idx=%d, last %d B", aud_wave_buf_idx, AUD_WAVE_BUF_SIZE - aud_wave_buf_idx);

    // init wave cfg
    wave->buf = buf;
    wave->buf_size = buf_size;
    wave->freq = f;
    wave->samp_rate = fs;
    wave->samp_size = samp_size;
    wave->samp_chan = chan_num;
    wave->rpos = 0;
    if (type == ADDA_TOOL_WAVE_OUT) {
        int rlen;

        wave->amp = 20000;
        wave->swgain = 200.0;
        rlen = audio_wave_gen_sin(wave->buf, ARRAY_SIZE(aud_wave_buf), (float)f, (float)fs, wave->amp);
        ASSERT(rlen > 0, "%s: invalid rlen=%d", __func__, rlen);
        wave->samp_count = rlen;

        play_wave = &aud_wave[type];
        play_wave_type = type;
    } else if (type == ADDA_TOOL_WAVE_IN) {
        wave->amp = 1;
        wave->swgain = 1.0;
        wave->samp_count = (fs / 1000) * chan_num * ms;
    }

    // init wave ctrl state
    wave->ctrl.start = false;
    wave->ctrl.ready = false;
    wave->ctrl.skip_cnt = 0;
    if (type == ADDA_TOOL_WAVE_OUT) {
        wave->ctrl.int_data = false;//sample value is float value
    } else {
        wave->ctrl.int_data = true;//sample value is integer value
    }

    TRACE(1, "%s:wave: buf=%x,bsize=%d,f=%d,sr=%d,ss=%d,sc=%d,scnt=%d", __func__,
        (int)wave->buf, wave->buf_size, wave->freq,
        wave->samp_rate, wave->samp_size, wave->samp_chan, wave->samp_count);
    return 0;
}

int adda_tool_start(enum ADDA_TOOL_WAVE_TYPE_T type, bool on)
{
    aud_wave_t *w = &aud_wave[type];

    if (on) {
        analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ADD_DAC);
        if (type == ADDA_TOOL_WAVE_OUT) {
            w->rpos = 0;
            w->ctrl.skip_cnt = 0;
            w->ctrl.ready = true;
            w->ctrl.start = true;
        } else if (type == ADDA_TOOL_WAVE_IN) {
            w->wpos = 0;
            w->ctrl.skip_cnt = ADC_DATA_SKIP_CNT;
            w->ctrl.ready = false;
            w->ctrl.start = true;
        }
    } else {
        analog_aud_dac_dc_auto_calib_set_mode(ANA_DAC_DC_CALIB_MODE_ADC_ONLY);
        if (type == ADDA_TOOL_WAVE_OUT) {
            w->ctrl.start = false;
            w->ctrl.ready = false;
            w->ctrl.skip_cnt = 0;
            w->rpos = 0;
        } else if (type == ADDA_TOOL_WAVE_IN) {
            w->ctrl.start = false;
            w->ctrl.ready = false;
            w->ctrl.skip_cnt = ADC_DATA_SKIP_CNT;
            w->wpos = 0;
        }
    }
    TRACE(1, "%s: type=%d, on=%d, start=%d,ready=%d,skip_cnt=%d", __func__,
        type, on, w->ctrl.start, w->ctrl.ready, w->ctrl.skip_cnt);
    return 0;
}

void adda_tool_set_play_wave_type(enum ADDA_TOOL_WAVE_TYPE_T type)
{
    uint32_t lock;

    lock = int_lock();
    play_wave_type = type;
    play_wave = &aud_wave[type];
    int_unlock(lock);

    TRACE(1, "%s: play_wave_type=%d, play_wave=%x", __func__, play_wave_type, (int)play_wave);
}

#ifdef ADDA_TOOL_PRINT_ADC_DATA
static void adda_tool_print_adc_data(aud_wave_t *wave)
{
#define BSIZE 8
    uint32_t i;

    TRACE(1, "DATA FORMAT: %d Hz, %d bits, %d chan, num=%d, buf=%x",
        wave->samp_rate, wave->samp_size * 8, wave->samp_chan, wave->samp_count, (int)wave->buf);

    if (wave->samp_size == 4) {
        int32_t *src = (int32_t *)wave->buf;
        uint32_t num = wave->samp_count / BSIZE * BSIZE;

        for (i = 0; i < num; i += BSIZE) {
            TRACE(1, "\t %d, %d, %d, %d, %d, %d, %d, %d",
            src[i+0],src[i+1],src[i+2],src[i+3],
            src[i+4],src[i+5],src[i+6],src[i+7]);
            MDELAY(1);
        }
    }
    else if (wave->samp_size == 2) {
        int16_t *src = (int16_t *)wave->buf;
        uint32_t num = wave->samp_count / BSIZE * BSIZE;

        for (i = 0; i < num; i += BSIZE) {
            TRACE(1, "\t %d, %d, %d, %d, %d, %d, %d, %d",
            src[i+0],src[i+1],src[i+2],src[i+3],
            src[i+4],src[i+5],src[i+6],src[i+7]);
            MDELAY(1);
        }
    }
}
#endif

#ifdef ADDA_TOOL_PRINT_DAC_DATA
static void adda_tool_print_dac_data(aud_wave_t *wave)
{
    float *src_start = (float *)&(wave->buf[0]);
    float *src       = (float *)&(wave->buf[wave->rpos]);
    float *src_end   = (float *)&(wave->buf[wave->samp_count]);
    bool int_data    = wave->ctrl.int_data;
    uint32_t i;

    TRACE(1, "DATA FORMAT: %d Hz,  %d bits, %d chan, num=%d, buf=%x, rpos=%d",
        wave->samp_rate, wave->samp_size * 8, wave->samp_chan, wave->samp_count, (int)wave->buf, wave->rpos);

    TRACE(1, "src=%x, src_end=%x", (int)src, (int)src_end);

    if (wave->samp_size == 2) {
        int32_t samp_val;
        int16_t dst[2][16] = {0};
        uint32_t j = 0, cnt = 0;

        while (cnt < wave->samp_count) {
            if (src == src_end) {
                src = src_start;
            }
            if (int_data) {
                int32_t src_samp = *(int32_t *)src;
                samp_val = (int32_t)src_samp;
                src++;
            } else {
                float src_samp = *(float *)src;
                samp_val = (int32_t)(wave->swgain*src_samp);
                src++;
            }
            for (i = 0; i < wave->samp_chan; i++) {
                dst[i][j] = (int16_t)samp_val;
            }
            cnt++;
            j++;
            if (j >= 8) {
                i = 0;
                TRACE(1, "\t %d, %d, %d, %d, %d, %d, %d, %d,",
                dst[i][j-8], dst[i][j-7], dst[i][j-6], dst[i][j-5],
                dst[i][j-4], dst[i][j-3], dst[i][j-2], dst[i][j-1]);
                j = 0;
            }
            MDELAY(1);
        }
    } else if (wave->samp_size == 4) {
        int32_t samp_val;
        int32_t dst[2][16] = {0};
        uint32_t j = 0, cnt = 0;

        while (cnt < wave->samp_count) {
            if (src == src_end) {
                src = src_start;
            }
            if (int_data) {
                int32_t src_samp = *(int32_t *)src;
                samp_val = (int32_t)src_samp;
                src++;
            } else {
                float src_samp = *(float *)src;
                samp_val = (int32_t)(wave->swgain*src_samp);
                src++;
            }
            for (i = 0; i < wave->samp_chan; i++) {
                dst[i][j] = (int32_t)samp_val;
            }
            cnt++;
            j++;
            if (j % 8 == 0) {
                i = 0;
                TRACE(1, "\t %d, %d, %d, %d, %d, %d, %d, %d,",
                dst[i][j-8], dst[i][j-7], dst[i][j-6], dst[i][j-5],
                dst[i][j-4], dst[i][j-3], dst[i][j-2], dst[i][j-1]);
                j = 0;
            }
            MDELAY(1);
        }
    } else {
        ASSERT(false, "%s: invalid wave samp_size=%d", __func__, wave->samp_size);
    }
}
#endif

void adda_tool_print_data(const char *title, enum ADDA_TOOL_WAVE_TYPE_T type)
{
    TRACE(1, "================ %s ================", title);
    switch (type) {
#ifdef ADDA_TOOL_PRINT_DAC_DATA
    case ADDA_TOOL_WAVE_OUT:
        adda_tool_print_dac_data(play_wave);
        break;
#endif
#ifdef ADDA_TOOL_PRINT_ADC_DATA
    case ADDA_TOOL_WAVE_IN:
        adda_tool_print_adc_data(&aud_wave[type]);
        break;
#endif
    default:
        TRACE(0, "%s: invalid type %d", __func__, type);
        break;
    }
    TRACE(1, "================ DONE ================");
}

static uint32_t adda_tool_play_wave_data(aud_wave_t *wave, uint8_t *buf, uint32_t len)
{
    uint32_t i;

    float *src_start = (float *)&(wave->buf[0]);
    float *src       = (float *)&(wave->buf[wave->rpos]);
    float *src_end   = (float *)&(wave->buf[wave->samp_count]);
    bool int_data    = wave->ctrl.int_data;

    if (wave->samp_size == 2) {
        int16_t *dst     = (int16_t *)buf;
        int16_t *dst_end = (int16_t *)(buf+len);
        int32_t samp_val;

        while (dst < dst_end) {
            if (src == src_end) {
                src = src_start;
            }
            if (int_data) {
                int32_t src_samp = *(int32_t *)src;
                samp_val = (int32_t)src_samp;
                src++;
            } else {
                float src_samp = *(float *)src;
                samp_val = (int32_t)(wave->swgain*src_samp);
                src++;
            }
            for (i = 0; i < wave->samp_chan; i++) {
                *dst++ = (int16_t)samp_val;
            }
        }
        wave->rpos += (len / wave->samp_chan / wave->samp_size);
        if (wave->rpos >= wave->samp_count) {
            wave->rpos -= wave->samp_count;
        }
    } else if (wave->samp_size == 4) {
        int32_t *dst     = (int32_t *)buf;
        int32_t *dst_end = (int32_t *)(buf+len);
        int32_t samp_val;

        while (dst < dst_end) {
            if (src == src_end) {
                src = src_start;
            }
            if (int_data) {
                int32_t src_samp = *(int32_t *)src;
                samp_val = (int32_t)src_samp;
                src++;
            } else {
                float src_samp = *(float *)src;
                samp_val = (int32_t)(wave->swgain*src_samp);
                src++;
            }
            for (i = 0; i < wave->samp_chan; i++) {
                *dst++ = (int32_t)samp_val;
            }
        }
        wave->rpos += (len / wave->samp_chan / wave->samp_size);
        if (wave->rpos >= wave->samp_count) {
            wave->rpos -= wave->samp_count;
        }
    } else {
        ASSERT(false, "%s: invalid wave samp_size=%d", __func__, wave->samp_size);
    }
    return 0;
}

static uint32_t adda_tool_cap_wave_data(aud_wave_t *wave, uint8_t *buf, uint32_t len)
{
    bool do_recv = false;
    aud_ctrl_t *ctrl = &wave->ctrl;

    if (!ctrl->start) {
        return 0;
    }
    if (!ctrl->ready) {
        if (ctrl->skip_cnt > 0) {
            ctrl->skip_cnt--;
            TRACE(1, "CAP_WAVE: skip_cnt=%d", ctrl->skip_cnt);
            return 0;
        } else if (ctrl->skip_cnt == 0) {
            do_recv = true;
        }
    }
    if ((!ctrl->ready) && do_recv) {
        if (wave->wpos < wave->samp_count) {
            uint32_t i;
            int32_t *src     = (int32_t *)buf;
            int32_t *dst     = (int32_t *)&wave->buf[wave->wpos];
            int32_t *dst_end = (int32_t *)&wave->buf[wave->samp_count];
            for (i = 0; i < len / 4; i++) {
                if (dst == dst_end) {
                    break;
                }
                *dst++ = *src++;
            }
            wave->wpos += i;
            if (wave->wpos > wave->samp_count) {
                TRACE(1, "CAP_WAVE: reset wpos(%d) to samp_cnt(%d)", wave->wpos, wave->samp_count);
                wave->wpos = wave->samp_count;
            }
            TRACE(1, "CAP_WAVE: save data: wpos(%d) samp_cnt(%d)", wave->wpos, wave->samp_count);
        }
        if (wave->wpos >= wave->samp_count) {
            ctrl->ready = true;
            TRACE(1, "CAP_WAVE: data ready: wpos(%d) samp_cnt(%d)", wave->wpos, wave->samp_count);
        }
    }
    return 0;
}

uint32_t adda_tool_wave_data_handler(enum ADDA_TOOL_WAVE_TYPE_T type, uint8_t *buf, uint32_t len)
{
    switch (type) {
    case ADDA_TOOL_WAVE_OUT:
        adda_tool_play_wave_data(play_wave, buf, len);
        break;
    case ADDA_TOOL_WAVE_IN:
        adda_tool_cap_wave_data(&aud_wave[type], buf, len);
        break;
    default:
        ASSERT(0, "%s: invalid type %d", __func__, type);
        break;
    }
    return 0;
}

void adda_tool_get_codec_quality_value(float *snr, float *thd)
{
    if (snr) {
        *snr = adda_snr_db;
    }
    if (thd) {
        *thd = adda_thd_db;
    }
    TRACE(1, "====> ADDA: SNR=%d.%d", FLOAT_I(adda_snr_db), FLOAT_P(adda_snr_db));
    TRACE(1, "====> ADDA: THD=%d.%d", FLOAT_I(adda_thd_db), FLOAT_P(adda_thd_db));
}

POSSIBLY_UNUSED static void adda_tool_save_result_to_mem(void)
{
#define AUD_ADDA_SNR_ADDR (0x20000000)
#define AUD_ADDA_THD_ADDR (0x20000004)
    *(volatile int32_t *)AUD_ADDA_SNR_ADDR = *(int*)&adda_snr_db;
    *(volatile int32_t *)AUD_ADDA_THD_ADDR = *(int*)&adda_thd_db;
    TRACE(1, "SNR [%X]=%x", AUD_ADDA_SNR_ADDR, *(volatile int32_t *)AUD_ADDA_SNR_ADDR);
    TRACE(1, "THD [%X]=%x", AUD_ADDA_THD_ADDR, *(volatile int32_t *)AUD_ADDA_THD_ADDR);
}

POSSIBLY_UNUSED static void print_float(const char *name, float f)
{
    if (name) {
        TRACE(1, "====> %s: %d.%d", name, FLOAT_I(f), (f > 0)?(FLOAT_P(f)):(-(FLOAT_P(f))));
    } else {
        TRACE(1, "%d.%d", FLOAT_I(f), (f > 0)?(FLOAT_P(f)):(-(FLOAT_P(f))));
    }
}

POSSIBLY_UNUSED static void print_float2(const char *fn1, float f1, const char *fn2, float f2)
{
    TRACE(1, "====> %s=%4d.%d\t, %s=%d.%d\t",
        fn1, FLOAT_I(f1), (f1 > 0)?(FLOAT_P(f1)):(-(FLOAT_P(f1))),
        fn2, FLOAT_I(f2), (f2 > 0)?(FLOAT_P(f2)):(-(FLOAT_P(f2))));
}

POSSIBLY_UNUSED static void print_float3(const char *fn1, float f1,
    const char *fn2, float f2, const char *fn3, float f3)
{
    TRACE(1, "====> %s=%4d.%d\t, %s=%d.%d\t, %s=%d.%d\t",
        fn1, FLOAT_I(f1), (f1 > 0)?(FLOAT_P(f1)):(-(FLOAT_P(f1))),
        fn2, FLOAT_I(f2), (f2 > 0)?(FLOAT_P(f2)):(-(FLOAT_P(f2))),
        fn3, FLOAT_I(f3), (f3 > 0)?(FLOAT_P(f3)):(-(FLOAT_P(f3))));
}

POSSIBLY_UNUSED static void print_float4( const char *fn1, float f1, const char *fn2, float f2,
    const char *fn3, float f3, const char *fn4, float f4)
{
    TRACE(1, "====> %s=%4d.%d\t, %s=%d.%d\t, %s=%d.%d\t, %s=%d.%d\t",
        fn1, FLOAT_I(f1), (f1 > 0)?(FLOAT_P(f1)):(-(FLOAT_P(f1))),
        fn2, FLOAT_I(f2), (f2 > 0)?(FLOAT_P(f2)):(-(FLOAT_P(f2))),
        fn3, FLOAT_I(f3), (f3 > 0)?(FLOAT_P(f3)):(-(FLOAT_P(f3))),
        fn4, FLOAT_I(f4), (f4 > 0)?(FLOAT_P(f4)):(-(FLOAT_P(f4))));
}

POSSIBLY_UNUSED static void fft_init(fft_cfg_t *c, float *in, float *out, int N, int mode)
{
#define XPI (3.141592654)
    int32_t *src = (int32_t *)in;

    c->N = N;
    c->mode = mode;
    c->out  = out;

    for (int i = 0; i < N; i++) {
        int32_t samp_val = src[i];
        float samp_f = (float)samp_val/FFT_DIV;
#ifdef FFT_WIN
        float win_coef = 0.5 * (float)(1-cos(2*XPI*i/N));
        c->in[i] = samp_f*win_coef;
#else
        c->in[i] = samp_f;
#endif
        c->out[i] = 0;
    }
    if (!c->init) {
        arm_status r;
        r = arm_rfft_fast_init_f32(&(c->fft), N);
        ASSERT(r == ARM_MATH_SUCCESS, "%s: faield r=%d", __func__, r);
        c->init = true;
        TRACE(1, "fft init done");
    }
    TRACE(1, "%s: done, in=%x,out=%x,N=%d,mode=%d", __func__,
        (int)c->in, (int)c->out, N, mode);
}

POSSIBLY_UNUSED static void fft_run(fft_cfg_t *c)
{
    TRACE(1, "%s: fft: in=%x, out=%x", __func__, (int)c->in,(int)c->out);
    arm_rfft_fast_f32(&c->fft, c->in, c->out, 0);
}

POSSIBLY_UNUSED static void fft_data_dump(const char *title, float *buf, int n, int mode)
{
#ifdef ADDA_TOOL_DUMP_FFT_DATA
    int i;
    float x, y;

    if (mode == 0) {
        TRACE(1, "\n%s: FFT DATA 1: N=%d:", title, n);

        // first data
        x = buf[0];
#if (ADDA_TOOL_DUMP_FFT_DATA == 0)
        print_float2("i", 0, "x", x);
#elif (ADDA_TOOL_DUMP_FFT_DATA == 1)
        print_float(NULL, x);
#endif
        // middle data
        for (i = 1; i < n/2; i++) {
            x = buf[i*2-1];
            y = buf[i*2];
#if (ADDA_TOOL_DUMP_FFT_DATA == 0)
            print_float3("i", (float)i, "x", x, "y", y);
#elif (ADDA_TOOL_DUMP_FFT_DATA == 1)
            print_float(NULL, x);
            print_float(NULL, y);
#endif
            MDELAY(1);
        }
        // last data
        y = buf[n-1];
#if (ADDA_TOOL_DUMP_FFT_DATA == 0)
        print_float2("i", n/2, "y", y);
#elif (ADDA_TOOL_DUMP_FFT_DATA == 1)
        print_float(NULL, y);
#endif
        TRACE(1, " ");
    } else if (mode == 1) {
        TRACE(1, "\n%s: FFT DATA 3: N=%d", title, n);
        for (i = 0; i < n; i += 1) {
            float t = buf[i];
#if (ADDA_TOOL_DUMP_FFT_DATA == 0)
            print_float2("i", (float)i, "t", t);
#elif (ADDA_TOOL_DUMP_FFT_DATA == 1)
            print_float(NULL, t);
#endif
            MDELAY(1);
        }
        TRACE(1, " ");
    }
#endif
}

POSSIBLY_UNUSED static uint32_t fft_start(float *dst, float *src, uint32_t src_cnt)
{
    uint32_t dst_len;

    TRACE(1, "%s: dst=%x, src=%x, src_cnt=%d", __func__, (int)dst, (int)src, src_cnt);

    fft_init(&fft_cfg, src, dst, src_cnt, 0);
    fft_run(&fft_cfg);

    dst_len = fft_cfg.N;
    TRACE(1, "%s: dst_len=%d", __func__, dst_len);
    return dst_len;
}

POSSIBLY_UNUSED static float fft_calc_power(float *fft, float *ps_buf, uint32_t N)
{
    float sum = 0.0f;
    uint32_t i;

    ps_buf[0] = fft[0]*fft[0];
    for (i = 1; i < N / 2; i++) {
        float x,y,p;

        x = fft[2 * i - 1];
        y = fft[2 * i];
        p = (x * x) + (y * y);

        ps_buf[i] = p;
        sum += p;

#if defined(ADDA_TOOL_DUMP_FFT_DATA) && (ADDA_TOOL_DUMP_FFT_DATA == 0)
        print_float4("i", (float)i, "x", x, "y", y, "sum", sum);
#endif
        MDELAY(2);
    }
    ps_buf[N/2] = fft[N - 1]*fft[N - 1];
    return sum;
}

POSSIBLY_UNUSED static float fft_calc_signal(float *fft, uint32_t N, uint32_t *k, uint32_t range_a, uint32_t range_b)
{
    float Ps = 0.0f, Pmax = 0;
    uint32_t i,a = 0,b = 0,j = 0;

    Pmax = fft[0];
    for (i = 0; i < N; i++) {
        if (Pmax < fft[i]) {
            Pmax = fft[i];
            j = i;
        }
    }
    if ((j - range_a > 0) && (j - range_a < N)) {
        a = j - range_a;
    }
    if (j + range_b <= N) {
        b = j + range_b;
    }
    TRACE(1, "%s: a=%d, b=%d, j=%d", __func__, a, b, j);
    for (i = a; i <= b; i++) {
        Ps += fft[i];
    }
    if (k) {
        *k = j;
    }
    return Ps;
}

POSSIBLY_UNUSED static float fft_calc_harmonic(float *fft, uint32_t N, uint32_t k)
{
    float Ph = 0.0f;
    uint32_t i;

    TRACE(1, "%s: N=%d, k=%d", __func__, N, k);

    for (i = 2*k; i < N; i=i*2) {
        Ph += fft[i];
        print_float3("i", (float)i, "fft[i]", fft[i], "Ph", Ph);
    }
    return Ph;
}

POSSIBLY_UNUSED static int adda_tool_calc_SNR_THD(aud_wave_t *w)
{
    float snr = 0, thd = 0;
    float *samp_data = w->buf;
    uint32_t samp_count = w->samp_count;
    uint32_t fft_count = 0, fft2_count, k = 0;
    float *fft = fft_buffer;
    float *fft2 = fft2_buffer;

    float P_pwr = 0.0f, P_sig = 0.0f, P_dc = 0.0f, P_noise = 0.0f, P_harm = 0.0f;
    double db;

    if (samp_count != FFT_SAMP_COUNT) {
        samp_count = FFT_SAMP_COUNT;
    }

    // do fft transform
    fft_count = fft_start(fft, samp_data, samp_count);
    TRACE(1, "====> fft_count=%d, samp_count=%d",fft_count, samp_count);
    fft_data_dump("After FFT:", fft, fft_count, 0);

    // calc power
    P_pwr = fft_calc_power(fft, fft2, fft_count);
    fft2_count = fft_count / 2 + 1;
    TRACE(1, "====> fft_count=%d, fft2_count=%d", fft_count, fft2_count);
    fft_data_dump("fft2 buffer", fft2, fft2_count, 1);

    // calc signal
    P_dc    = fft2[0];
    P_sig   = fft_calc_signal(fft2, fft2_count, &k, 5, 6);
    P_noise = P_pwr - P_sig;
    if (P_noise > P_dc) {
        P_noise -= P_dc;
    }

    // calc harmonic
    P_harm  = fft_calc_harmonic(fft2, fft2_count, k);

    db = (double)10.0 * log10(P_sig/P_noise);
//    TRACE(1, "P_sig*1000000=%d", (int)(P_sig*1000));
//    TRACE(1, "P_noise*1000000=%d", (int)(P_noise*1000000));
//    TRACE(1, "snr*1000000=%d", (int)(snr*1000000));
    snr = (float)db;

    db = (double)10.0 * log10(P_sig/P_harm);
    thd = (float)db;

    print_float("P_pwr  ", P_pwr);
    print_float("P_dc   ", P_dc);
    print_float("P_sig  ", P_sig);
    print_float("P_noise", P_noise);
    print_float("P_harm ", P_harm);
    print_float("SNR    ", snr);
    print_float("THD    ", thd);

    adda_thd_db = thd;
    adda_snr_db = snr;
    return 0;
}

void adda_tool_process(void)
{
    aud_wave_t *iw = &aud_wave[ADDA_TOOL_WAVE_IN];

    if (!iw->ctrl.start || !iw->ctrl.ready) {
        return;
    }
    if (iw->ctrl.ready) {
        TRACE(1, "%s: process adc data ...", __func__);
        adda_tool_print_data("PRINT2 ADC DATA", ADDA_TOOL_WAVE_IN);
#ifdef ADDA_TOOL_PLAY_ADC_DATA
        adda_tool_set_play_wave_type(ADDA_TOOL_WAVE_IN);
        adda_tool_print_data("PRINT3 DAC DATA", ADDA_TOOL_WAVE_OUT);
#endif
        adda_tool_calc_SNR_THD(&aud_wave[ADDA_TOOL_WAVE_IN]);
        adda_tool_get_codec_quality_value(NULL, NULL);
        adda_tool_start(ADDA_TOOL_WAVE_IN, false);
        adda_tool_save_result_to_mem();
    }
}
#endif /* MTEST_AUD_ADDA_TOOL */

