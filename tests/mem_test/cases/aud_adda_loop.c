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
#ifdef MTEST_AUD_TEST
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_aud.h"
#include "hal_uart.h"
#include "tgt_hardware.h"
#include "string.h"
#include "audioflinger.h"
#include "hwtimer_list.h"
#include "psap_process.h"
#include "anc_process.h"
#include "audio_process.h"
#include "analog.h"
#include "aud_adda_loop.h"
#ifdef MTEST_AUD_ADDA_TOOL
#include "aud_adda_tool.h"
#endif

#ifndef CODEC_OUTPUT_DEV
#define CODEC_OUTPUT_DEV                    CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV
#endif

#define ADDA_SAMPLE_RATE                48000
#define ADDA_SAMPLE_SIZE                4

#ifdef MTEST_AUD_ADDA_TOOL
#define ADDA_PLAYBACK_CHAN              1
#else
#define ADDA_PLAYBACK_CHAN              2
#endif
#define ADDA_CAPTURE_CHAN               1

#define RATE_TO_SIZE(n)                 (((n) + (1000 - 1)) / 1000)

#define ADDA_PLAYBACK_FRAME_SIZE        (RATE_TO_SIZE(ADDA_SAMPLE_RATE) * ADDA_SAMPLE_SIZE * ADDA_PLAYBACK_CHAN)
#define ADDA_CAPTURE_FRAME_SIZE         (RATE_TO_SIZE(ADDA_SAMPLE_RATE) * ADDA_SAMPLE_SIZE * ADDA_CAPTURE_CHAN)

#ifdef MTEST_AUD_ADDA_TOOL
#define PLAYBACK_FRAME_NUM              20
#define CAPTURE_FRAME_NUM               40
#else
#define PLAYBACK_FRAME_NUM              4
#define CAPTURE_FRAME_NUM               8
#endif

#define ADDA_NON_EXP_ALIGN(val, exp)    (((val) + ((exp) - 1)) / (exp) * (exp))
#define BUFF_ALIGN                      (4 * 4)

#define PLAYBACK_SIZE                   ADDA_NON_EXP_ALIGN(ADDA_PLAYBACK_FRAME_SIZE * PLAYBACK_FRAME_NUM, BUFF_ALIGN)
#define CAPTURE_SIZE                    ADDA_NON_EXP_ALIGN(ADDA_CAPTURE_FRAME_SIZE * CAPTURE_FRAME_NUM, BUFF_ALIGN)

#define ALIGNED4                        ALIGNED(4)

#define EQ_BUF_SIZE (PLAYBACK_SIZE)
#define FIR_BUF_SIZE (PLAYBACK_SIZE*2)

/* EQ SWITCH TEST */
#define HW_DAC_IIR_EQ_SWITCH_TEST
//#define HW_DAC_IIR_EQ_SWITCH_TEST_CONTINOUS
#define EQ_SWITCH_PERIOD_MS  (100)
#define EQ_SWITCH_MAX_CNT    (EQ_SWITCH_PERIOD_MS / (PLAYBACK_FRAME_NUM / 2))

static uint8_t ALIGNED4 adda_playback_buf[PLAYBACK_SIZE];

#ifndef DA_MUTE_APP
static uint8_t ALIGNED4 adda_capture_buf[CAPTURE_SIZE];

static uint32_t cap_rpos;
static uint32_t cap_wpos;
#endif

static bool loop_started = false;
static bool loop_next_state = false;

static enum AUD_CHANNEL_MAP_T adda_chmap = AUD_CHANNEL_MAP_CH0;

static enum AUD_BITS_T sample_size_to_enum(uint32_t size);

POSSIBLY_UNUSED static uint8_t ALIGNED4 fir_buf[FIR_BUF_SIZE];
POSSIBLY_UNUSED static uint8_t ALIGNED4 fir_in_buf[FIR_BUF_SIZE];

POSSIBLY_UNUSED static uint32_t ALIGNED4 fir_result_data[] = {
99,   99,   99,   99,  101,  101,  101,  101,
102,  102,  102,  102,  103,  103,  103,  103,
104,  104,  104,  104,  105,  105,  105,  105,
106,  106,  106,  106,  107,  107,  107,  107,
108,  108,  108,  108,  109,  109,  109,  109,
110,  110,  110,  110,  111,  111,  111,  111,
112,  112,  112,  112,  113,  113,  113,  113,
114,  114,  114,  114,  115,  115,  115,  115,
116,  116,  116,  116,  117,  117,  117,  117,
118,  118,  118,  118,  119,  119,  119,  119,
120,  120,  120,  120,  121,  121,  121,  121,
122,  122,  122,  122,  123,  123,  123,  123,
124,  124,  124,  124,  125,  125,  125,  125,
126,  126,  126,  126,  127,  127,  127,  127,
128,  128,  128,  128,  129,  129,  129,  129,
130,  130,  130,  130,  131,  131,  131,  131,
132,  132,  132,  132,  133,  133,  133,  133,
134,  134,  134,  134,  135,  135,  135,  135,
136,  136,  136,  136,  137,  137,  137,  137,
138,  138,  138,  138,  139,  139,  139,  139,
140,  140,  140,  140,  141,  141,  141,  141,
142,  142,  142,  142,  143,  143,  143,  143,
144,  144,  144,  144,  145,  145,  145,  145,
146,  146,  146,  146,  147,  147,  147,  147,
148,  148,  148,  148,  149,  149,  149,  149,
150,  150,  150,  150,  151,  151,  151,  151,
152,  152,  152,  152,  153,  153,  153,  153,
154,  154,  154,  154,  155,  155,  155,  155,
156,  156,  156,  156,  157,  157,  157,  157,
158,  158,  158,  158,  159,  159,  159,  159,
160,  160,  160,  160,  161,  161,  161,  161,
162,  162,  162,  162,  163,  163,  163,  163,
164,  164,  164,  164,  165,  165,  165,  165,
166,  166,  166,  166,  167,  167,  167,  167,
168,  168,  168,  168,  169,  169,  169,  169,
170,  170,  170,  170,  171,  171,  171,  171,
172,  172,  172,  172,  173,  173,  173,  173,
174,  174,  174,  174,  175,  175,  175,  175,
176,  176,  176,  176,  177,  177,  177,  177,
178,  178,  178,  178,  179,  179,  179,  179,
180,  180,  180,  180,  181,  181,  181,  181,
182,  182,  182,  182,  183,  183,  183,  183,
184,  184,  184,  184,  185,  185,  185,  185,
186,  186,  186,  186,  187,  187,  187,  187,
188,  188,  188,  188,  189,  189,  189,  189,
190,  190,  190,  190,  191,  191,  191,  191,
192,  192,  192,  192,  193,  193,  193,  193,
194,  194,  194,  194,  195,  195,  195,  195,
};

POSSIBLY_UNUSED static bool anc_on_off_state = false;

POSSIBLY_UNUSED static bool eq_run = false;
POSSIBLY_UNUSED static uint8_t iir_coef_idx = 0;
POSSIBLY_UNUSED static uint8_t fir_coef_idx = 1;
POSSIBLY_UNUSED static uint8_t ALIGNED4 eqbuf[EQ_BUF_SIZE];

extern const IIR_CFG_T * const audio_eq_hw_dac_iir_cfg_list[EQ_HW_DAC_IIR_LIST_NUM];
extern const FIR_CFG_T * const audio_eq_hw_fir_cfg_list[EQ_HW_FIR_LIST_NUM];

enum AUD_TEST_STATE_T {
    AUD_TEST_STATE_INIT_DONE,
    AUD_TEST_STATE_STREAM_OPEN,
    AUD_TEST_STATE_STREAM_START,
    AUD_TEST_STATE_ADC_STREAM_COME,
    AUD_TEST_STATE_DAC_STREAM_COME,
    AUD_TEST_STATE_LOOP_BUILD_DONE,
    AUD_TEST_STATE_STREAM_STOP,
    AUD_TEST_STATE_STREAM_CLOSE,

    AUD_TEST_STATE_QTY
};

#define AUD_TEST_TAG_SET(shift) hal_cmu_simu_tag(shift)
POSSIBLY_UNUSED static uint32_t play_hdlr_cnt = 0;
POSSIBLY_UNUSED static uint32_t cap_hdlr_cnt = 0;
static POSSIBLY_UNUSED void AUD_TEST_TAG_INIT(void)
{
    play_hdlr_cnt = 0;
    hal_cmu_simu_init();
}

static POSSIBLY_UNUSED void AUD_TEST_TAG_CLR(uint32_t shift)
{
    uint32_t val = hal_cmu_simu_get_val();
    val &= ~(1<<shift);
    hal_cmu_simu_set_val(val);
}

static POSSIBLY_UNUSED void AUD_TEST_CNT_INC(uint32_t *ptr_cnt)
{
#define BUILD_CNT 2
    uint32_t cnt = *ptr_cnt;

    if (cnt == 0) {
        if ((uint32_t)ptr_cnt == (uint32_t)&play_hdlr_cnt) {
            AUD_TEST_TAG_SET(AUD_TEST_STATE_DAC_STREAM_COME);
        } else {
            AUD_TEST_TAG_SET(AUD_TEST_STATE_ADC_STREAM_COME);
        }
    }
    *ptr_cnt = ++cnt;
    if (cnt >= BUILD_CNT) {
        if ((play_hdlr_cnt > BUILD_CNT) && (cap_hdlr_cnt > BUILD_CNT)) {
            AUD_TEST_TAG_SET(AUD_TEST_STATE_LOOP_BUILD_DONE);
        }
    }
}

#ifdef __HW_FIR_EQ_PROCESS__
int adda_fir_print_result(uint8_t *buf, uint32_t len)
{
    int32_t *p = (int32_t *)buf;
    int i;
    TRACE(1, "good data");
    for(i = 0;i < len; i += 8) {
        TRACE(1, "[%d]: %4d, %4d, %4d, %4d, %4d, %4d, %4d, %4d, ", i,
            p[i+0],
            p[i+1],
            p[i+2],
            p[i+3],
            p[i+4],
            p[i+5],
            p[i+6],
            p[i+7]
            );
    }
    return 0;
}

static int adda_fir_check_result(uint8_t *buf, uint32_t len)
{
    int32_t *res = (int32_t *)fir_result_data;
    int32_t *pd  = (int32_t *)buf;
    uint32_t i,n = ARRAY_SIZE(fir_result_data);
    int err = 0;

//    adda_fir_print_result(buf, len);
    if (len < n) {
        n = len;
    }
    TRACE(1, "%s: start, n=%d, len=%d", __func__, n, len);
    for (i = 0; i < n; i++) {
        if (res[i] != pd[i]) {
            TRACE(1, "data error at [%d] = %d, should be %d", i, pd[i], res[i]);
            err++;
        }
    }
    TRACE(1, "%s: done, err=%d", __func__, err);
    return err;
}

int aud_adda_fir_test(void)
{
    uint8_t *buf = fir_buf;
    uint32_t buf_size = FIR_BUF_SIZE,len,pcm_len;
    uint32_t samp_size = ADDA_SAMPLE_SIZE;
    uint32_t i,j;
    int32_t samp_val;
    int err = 0;
    enum AUD_BITS_T bits = sample_size_to_enum(samp_size);
    enum AUD_SAMPRATE_T sr = ADDA_SAMPLE_RATE;
#ifdef HW_FIR_MUTI_CHANNEL
    enum AUD_CHANNEL_NUM_T ch_num = 4;
#else
    enum AUD_CHANNEL_NUM_T ch_num = ADDA_PLAYBACK_CHAN;
#endif
    FIR_CFG_T *fir_cfg = (FIR_CFG_T *)audio_eq_hw_fir_cfg_list[fir_coef_idx];

    TRACE(1, "%s: sr=%d, bits=%d, ch_num=%d, buf=%x, buf_size=%d",
        __func__, sr, bits, ch_num, (int)buf, buf_size);
    TRACE(1, "fir_coef_idx=%d", fir_coef_idx);

    memset(buf, 0, sizeof(fir_buf));
    memset(fir_in_buf, 0, sizeof(fir_in_buf));
    fir_open(sr, bits , ch_num, (void*)fir_in_buf, buf_size);
    fir_set_cfg(fir_cfg);

    // fill test pattern
    len = buf_size;
    samp_val = 100;
    if (samp_size == 4) {
        int32_t *pd;
        pd = (int32_t *)buf;
        for (i = 0; i < len/samp_size/ch_num; i++) {
            for (j = 0; j < ch_num; j++) {
                pd[j] = samp_val;
            }
            pd += ch_num;
            samp_val++;
        }
        pd = (int32_t *)buf;
        TRACE(1, "before fir run, 32bit test pattern:");
        TRACE(1, "%d %d %d %d %d %d %d %d  %d %d %d %d %d %d %d %d",
                pd[0],pd[1],pd[2],pd[3],pd[4],pd[5],pd[6],pd[7],
                pd[8],pd[9],pd[10],pd[11],pd[12],pd[13],pd[14],pd[15]);
#if 0
        pd = (int32_t *)buf;
        for (i = 0; i < len/samp_size/ch_num; i++) {
            for (j = 0; j < ch_num; j++) {
                TRACE(1, "pd[%d](%x) = 0x%x", i, (uint32_t)(&pd[j]), pd[j]);
                hal_sys_timer_delay(US_TO_TICKS(500));
            }
            pd += ch_num;
            samp_val++;
        }
#endif
    } else if (samp_size == 2) {
        int16_t *pd;
        pd = (int16_t *)buf;
        for (i = 0; i < len/samp_size/ch_num; i++) {
            for (j = 0; j < ch_num; j++) {
                pd[j] = samp_val;
            }
            pd += ch_num;
            samp_val++;
        }
        pd = (int16_t *)buf;
        TRACE(1, "before fir run, 16bit test pattern:");
        TRACE(1, "%d %d %d %d %d %d %d %d  %d %d %d %d %d %d %d %d",
                pd[0],pd[1],pd[2],pd[3],pd[4],pd[5],pd[6],pd[7],
                pd[8],pd[9],pd[10],pd[11],pd[12],pd[13],pd[14],pd[15]);
    }

    pcm_len = len / samp_size / 2;
    // run fir twice
    fir_run(buf, pcm_len);
    fir_run(buf, pcm_len);

    // dump result data
    if (samp_size == 4) {
        int32_t *pd;
        pd = (int32_t *)buf;
        TRACE(1, "after fir run, 32bit test pattern:");
        TRACE(1, "%d %d %d %d %d %d %d %d  %d %d %d %d %d %d %d %d",
                pd[0],pd[1],pd[2],pd[3],pd[4],pd[5],pd[6],pd[7],
                pd[8],pd[9],pd[10],pd[11],pd[12],pd[13],pd[14],pd[15]);
    } else if (samp_size == 2) {
        int16_t *pd;
        pd = (int16_t *)buf;
        TRACE(1, "after fir run, 16bit test pattern:");
        TRACE(1, "%d %d %d %d %d %d %d %d  %d %d %d %d %d %d %d %d",
                pd[0],pd[1],pd[2],pd[3],pd[4],pd[5],pd[6],pd[7],
                pd[8],pd[9],pd[10],pd[11],pd[12],pd[13],pd[14],pd[15]);
    }
    err = adda_fir_check_result(buf, pcm_len);
    fir_close();

    TRACE(1, "%s: done, err=%d", __func__, err);
    return err;
}
#endif /* __HW_FIR_EQ_PROCESS__*/

#ifdef __HW_DAC_IIR_EQ_PROCESS__
static POSSIBLY_UNUSED uint32_t eq_run_cnt = 0;

#ifdef HW_DAC_IIR_EQ_SWITCH_TEST_CONTINOUS
void playback_eq_switch_process(void)
{
    static uint32_t eq_sw_cnt = 0;
    if (eq_run_cnt > EQ_SWITCH_MAX_CNT) {
        const IIR_CFG_T *iir_cfg = audio_eq_hw_dac_iir_cfg_list[iir_coef_idx];
        const FIR_CFG_T *fir_cfg = audio_eq_hw_fir_cfg_list[fir_coef_idx];

        TRACE(0, "======>[%8d] SWITCH EQ ...", TICKS_TO_MS(hal_sys_timer_get()));
        audio_eq_set_cfg(fir_cfg, iir_cfg, AUDIO_EQ_TYPE_HW_DAC_IIR);
        eq_run_cnt = 0;
        eq_sw_cnt++;
        TRACE(0, "======>[%8d] SWITCH DONE! cnt=%d", TICKS_TO_MS(hal_sys_timer_get()), eq_sw_cnt);
    }
}
#endif

static void aud_adda_playback_eq_start(bool run)
{
    if (run) {
        const IIR_CFG_T *iir_cfg = audio_eq_hw_dac_iir_cfg_list[iir_coef_idx];
        const FIR_CFG_T *fir_cfg = audio_eq_hw_fir_cfg_list[fir_coef_idx];
        uint32_t eq_buf_len = EQ_BUF_SIZE;
        uint8_t *eq_buf = eqbuf;

        TRACE(1, "EQ_HW_DAC_IIR_LIST_NUM=%d, EQ_HW_FIR_LIST_NUM=%d",
            EQ_HW_DAC_IIR_LIST_NUM, EQ_HW_FIR_LIST_NUM);
        TRACE(1, "%s: eq_run=%d, iir_coef_idx=%d, fir_coef_idx=%d",
            __func__, eq_run, iir_coef_idx, fir_coef_idx);

        audio_process_open(ADDA_SAMPLE_RATE, sample_size_to_enum(ADDA_SAMPLE_SIZE), ADDA_PLAYBACK_CHAN, ADDA_PLAYBACK_CHAN,
            eq_buf_len/ADDA_PLAYBACK_CHAN/2, eq_buf, eq_buf_len);

        audio_eq_set_cfg(fir_cfg, iir_cfg, AUDIO_EQ_TYPE_HW_DAC_IIR);

#ifdef HW_DAC_IIR_EQ_SWITCH_TEST
        hal_sys_timer_delay(MS_TO_TICKS(EQ_SWITCH_PERIOD_MS));
        audio_eq_set_cfg(fir_cfg, iir_cfg, AUDIO_EQ_TYPE_HW_DAC_IIR);
#endif

        TRACE(1, "%s: done", __func__);
    } else {
        audio_process_close();
    }
    eq_run = run;
}

static void adda_playback_eq_run(uint8_t *buf, uint32_t len)
{
    if (eq_run) {
        //audio_process_run(buf, len);
    }
}
#endif

void aud_adda_eq_start(bool on)
{
#ifdef __HW_DAC_IIR_EQ_PROCESS__
    if (eq_run == on) {
        TRACE(1, "%s: already on=%d", __func__, on);
        return;
    }
    TRACE(1, "%s: on=%d", __func__, on);
    if (!loop_started) {
        TRACE(1, "%s: start adda loop firstly", __func__);
        return;
    }
    if (on) {
        aud_adda_playback_eq_start(true);
    } else {
        aud_adda_playback_eq_start(false);
    }
#endif
}

#if defined(PSAP_APP)
void anc_stream_handler(enum AUD_STREAM_T stream, enum AUD_SAMPRATE_T rate,
    enum AUD_SAMPRATE_T *new_play, enum AUD_SAMPRATE_T *new_cap)
{
    TRACE(1, "%s: stream=%d, rate=%d", __func__, stream, rate);
}
static bool psap_started = false;
#endif

void aud_adda_psap_start(bool on)
{
#ifdef PSAP_APP
    TRACE(1, "%s: on=%d", __func__, on);
    if (psap_started == on) {
        TRACE(1, "%s: already on=%d", __func__, on);
        return;
    }
    if (on) {
        TRACE(1, "open PSAP_APP");
        af_anc_open(ANC_TALKTHRU, ADDA_SAMPLE_RATE, ADDA_SAMPLE_RATE, anc_stream_handler);
        psap_open(CODEC_OUTPUT_DEV);
        psap_select_coef(ADDA_SAMPLE_RATE, 0);
        psap_enable(CODEC_OUTPUT_DEV);
    } else {
        psap_disable(CODEC_OUTPUT_DEV);
        psap_close();
        af_anc_close(ANC_TALKTHRU);
    }
#endif
}

void aud_adda_anc_spkcalib_start(bool on)
{
#ifdef AUDIO_ANC_SPKCALIB_HW
    TRACE(1, "%s: on=%d", __func__, on);
    if (anc_on_off_state == on) {
        TRACE(1, "%s: already on=%d", __func__, on);
        return;
    }
    if (on) {
        TRACE(1, "open ANC_SPKCALIB");
        anc_open(ANC_SPKCALIB);
        spkcalib_select_coef(ADDA_SAMPLE_RATE, 0);
        anc_enable();
    } else {
        anc_disable();
        anc_close(ANC_SPKCALIB);
    }
    anc_on_off_state = on;
#endif
}

static enum AUD_BITS_T sample_size_to_enum(uint32_t size)
{
    if (size == 2) {
        return AUD_BITS_16;
    } else if (size == 4) {
        return AUD_BITS_24;
    } else {
        ASSERT(false, "%s: Invalid sample size: %u", __FUNCTION__, size);
    }

    return 0;
}

static enum AUD_CHANNEL_NUM_T chan_num_to_enum(uint32_t num)
{
    if (num == 2) {
        return AUD_CHANNEL_NUM_2;
    } else if (num == 1) {
        return AUD_CHANNEL_NUM_1;
    } else {
        ASSERT(false, "%s: Invalid channel num: %u", __FUNCTION__, num);
    }

    return 0;
}

static uint32_t aud_adda_play_data_handler(uint8_t *buf, uint32_t len)
{
#ifdef DA_MUTE_APP
    static uint32_t cnt;

    if (++cnt >= 2000) {
        TRACE(0, "[%X] playback: cnt=%u", hal_sys_timer_get(), cnt);
        cnt = 0;
    }
#else
    uint32_t cur_time;
    int32_t *src;
    int32_t *dst;
    int32_t *src_end;
    int32_t *dst_end;
    uint32_t avail;

#ifdef MTEST_AUD_ADDA_TOOL
    return adda_tool_wave_data_handler(ADDA_TOOL_WAVE_OUT, buf, len);
#endif /* MTEST_AUD_ADDA_TOOL */

    cur_time = hal_sys_timer_get();

    if (cap_wpos >= cap_rpos) {
        avail = cap_wpos - cap_rpos;
    } else {
        avail = sizeof(adda_capture_buf) + cap_wpos - cap_rpos;
    }

    if (avail * ADDA_PLAYBACK_CHAN / ADDA_CAPTURE_CHAN >= len) {
        src = (int32_t *)(adda_capture_buf + cap_rpos);
        src_end = (int32_t *)(adda_capture_buf + sizeof(adda_capture_buf));
        dst = (int32_t *)buf;
        dst_end = (int32_t *)(buf + len);

        while (dst < dst_end) {
            *dst++ = *src++;
            if (src == src_end) {
                src = (int32_t *)adda_capture_buf;
            }
#if (ADDA_PLAYBACK_CHAN == 2) && (ADDA_CAPTURE_CHAN == 1)
            *dst = *(dst - 1);
            dst++;
#endif
        }

        cap_rpos = (uint32_t)src - (uint32_t)adda_capture_buf;
    } else {
        memset(buf, 0, len);
    }

    (void)cur_time;
    //TRACE(5,"[%X] playback: len=%4u wpos=%4u rpos=%4u avail=%4u", cur_time, len, cap_wpos, cap_rpos, avail);
#endif

    // playback stream EQ process
#ifdef __HW_DAC_IIR_EQ_PROCESS__
    adda_playback_eq_run(buf, len);
    eq_run_cnt++;
#endif

    AUD_TEST_CNT_INC(&play_hdlr_cnt);

    return 0;
}

#ifndef DA_MUTE_APP
static uint32_t aud_adda_cap_data_handler(uint8_t *buf, uint32_t len)
{
    uint32_t cur_time;

#ifdef MTEST_AUD_ADDA_TOOL
    return adda_tool_wave_data_handler(ADDA_TOOL_WAVE_IN, buf, len);
#endif /* MTEST_AUD_ADDA_TOOL */

    cur_time = hal_sys_timer_get();

    cap_wpos += len;
    if (cap_wpos >= sizeof(adda_capture_buf)) {
        cap_wpos = 0;
    }
(void)cur_time;
//    TRACE(4,"[%X] capture : len=%4u wpos=%4u rpos=%4u", cur_time, len, cap_wpos, cap_rpos);

    AUD_TEST_CNT_INC(&cap_hdlr_cnt);
    return 0;
}
#endif /* DA_MUTE_APP */

static void aud_adda_loop_start(void)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_52M);

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = sample_size_to_enum(ADDA_SAMPLE_SIZE);
    stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    stream_cfg.channel_num = chan_num_to_enum(ADDA_PLAYBACK_CHAN);
    stream_cfg.sample_rate = ADDA_SAMPLE_RATE;
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.vol         = 16;
    stream_cfg.handler     = aud_adda_play_data_handler;
    stream_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
    stream_cfg.data_ptr    = adda_playback_buf;
    stream_cfg.data_size   = sizeof(adda_playback_buf);

    TRACE(3,"[%s] playback sample_rate: %d, bits = %d", __func__, stream_cfg.sample_rate, stream_cfg.bits);

#ifdef MTEST_AUD_ADDA_TOOL
    adda_tool_init_wave(ADDA_TOOL_WAVE_OUT, ADDA_TOOL_TEST_WAVE_HZ,
        stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num, PLAYBACK_FRAME_NUM);
    adda_tool_print_data("PRINT DAC DATA", ADDA_TOOL_WAVE_OUT);
#endif

    ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open playback failed: %d", ret);

#ifndef DA_MUTE_APP
    memset(&stream_cfg, 0, sizeof(stream_cfg));

    stream_cfg.bits        = sample_size_to_enum(ADDA_SAMPLE_SIZE);
    stream_cfg.channel_map = adda_chmap;
    stream_cfg.channel_num = chan_num_to_enum(ADDA_CAPTURE_CHAN);
    stream_cfg.sample_rate = ADDA_SAMPLE_RATE;
    stream_cfg.device      = AUD_STREAM_USE_INT_CODEC;
    stream_cfg.vol         = CODEC_SADC_VOL;
    stream_cfg.handler     = aud_adda_cap_data_handler;
    stream_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
    stream_cfg.data_ptr    = adda_capture_buf;
    stream_cfg.data_size   = sizeof(adda_capture_buf);

    TRACE(3,"[%s] capture sample_rate: %d, bits = %d", __func__, stream_cfg.sample_rate, stream_cfg.bits);

#ifdef MTEST_AUD_ADDA_TOOL
    adda_tool_init_wave(ADDA_TOOL_WAVE_IN, ADDA_TOOL_TEST_WAVE_HZ,
        stream_cfg.sample_rate, stream_cfg.bits, stream_cfg.channel_num, CAPTURE_FRAME_NUM*2);
#endif

    ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, &stream_cfg);
    ASSERT(ret == 0, "af_stream_open catpure failed: %d", ret);
#endif

    AUD_TEST_TAG_SET(AUD_TEST_STATE_STREAM_OPEN);
#if defined(AUDIO_ANC_SPKCALIB_HW)
    aud_adda_anc_spkcalib_start(true);
#endif

#if defined(PSAP_APP)
    aud_adda_psap_start(true);
#endif

#ifdef __HW_DAC_IIR_EQ_PROCESS__
    aud_adda_playback_eq_start(true);
#endif

    ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "af_stream_start playback failed: %d", ret);

#ifndef DA_MUTE_APP
    ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "af_stream_start catpure failed: %d", ret);
#endif

    AUD_TEST_TAG_SET(AUD_TEST_STATE_STREAM_START);
#ifdef MTEST_AUD_ADDA_TOOL
    adda_tool_start(ADDA_TOOL_WAVE_OUT, true);
    adda_tool_start(ADDA_TOOL_WAVE_IN, true);
#endif
}

static void aud_adda_loop_stop(void)
{
    af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
#ifndef DA_MUTE_APP
    af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
    af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE);
#endif
    AUD_TEST_TAG_SET(AUD_TEST_STATE_STREAM_STOP);
    AUD_TEST_TAG_SET(AUD_TEST_STATE_STREAM_CLOSE);

#ifdef __HW_DAC_IIR_EQ_PROCESS__
    aud_adda_playback_eq_start(false);
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
    aud_adda_anc_spkcalib_start(false);
#endif

#if defined(PSAP_APP)
    aud_adda_psap_start(false);
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_32K);
}

void aud_adda_loop_app(bool on)
{
    loop_next_state = on;
}

static void aud_adda_loop_control(bool on)
{
    loop_started = on;

    if (on) {
        aud_adda_loop_start();
    } else {
        aud_adda_loop_stop();
    }
}

void aud_adda_loop_app_loop(void)
{
    bool state;

    state = loop_next_state;
    if (loop_started != state) {
        aud_adda_loop_control(state);
    }

#ifndef RTOS
    extern void af_thread(void const *argument);
    af_thread(NULL);
#else
    osDelay(20);
#endif

#if defined(__HW_DAC_IIR_EQ_PROCESS__) && defined(HW_DAC_IIR_EQ_SWITCH_TEST_CONTINOUS)
    playback_eq_switch_process();
#endif

#ifdef MTEST_AUD_ADDA_TOOL
    adda_tool_process();
#endif
}

int aud_adda_loop_app_key(enum HAL_KEY_CODE_T code, enum HAL_KEY_EVENT_T event)
{
    if (code == HAL_KEY_CODE_PWR) {
        if (event == HAL_KEY_EVENT_CLICK) {
            aud_adda_loop_app(!loop_started);
            // The key event has been processed
            return 0;
        }
    }

    // Let other applications check the key event
    return 1;
}

void aud_adda_spk_tone(bool enable)
{
    uint32_t val = *(volatile uint32_t *)0x403000B0;

    if(enable) {
        val |= (1<<18);
    } else {
        val &= ~(1<<18);
    }
    *(volatile uint32_t *)0x403000B0 = val;
}

void aud_adda_setup_mic_ch(enum AUD_CHANNEL_MAP_T ch)
{
    adda_chmap = ch;
    TRACE(1, "%s: adda_chmap=%d", __func__,adda_chmap);
}

void aud_adda_loop_init(void)
{
    AUD_TEST_TAG_INIT();

#ifdef PSAP_APP
    TRACE(1, "%s: init PSAP app ", __func__);
    anc_load_cfg();
#endif
#ifdef __HW_DAC_IIR_EQ_PROCESS__
    TRACE(1, "%s: init HW IIR EQ ", __func__);
    audio_process_init();
#endif
    AUD_TEST_TAG_SET(AUD_TEST_STATE_INIT_DONE);
    TRACE(1, "%s: done", __func__);
}
#endif /* MTEST_AUD_TEST */

