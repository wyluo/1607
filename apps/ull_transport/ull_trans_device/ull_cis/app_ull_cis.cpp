/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 * @brief ULL CIS transport module.
 *
 ****************************************************************************/
#ifdef ULL_CIS_SUPPORT
#include "app_ull_cis.h"
#include "bap_service.h"
#include "app_bap_data_path_itf.h"
#include "hal_location.h"
#include "audio_resample_ex.h"
#include "resample_coef.h"
#include "audio_resample_ex_32bit.h"

#ifdef ULL_CODEC_SUPPORT
#include "app_ull_codec.h"
#endif

#define ULL_CIS_DEBUG           (1)

#define PCM_RESAMPLE_ENABLED    (0)

#define LC3_CODEC_ENABLED       (0)

#if LC3_CODEC_ENABLED && !defined(ULL_CODEC_SUPPORT)
#error "LC3_CODEC_ENABLED requires ULL_CODEC_SUPPORT to be defined"
#endif

STATIC_ASSERT(!(PCM_RESAMPLE_ENABLED && LC3_CODEC_ENABLED),
    "PCM_RESAMPLE_ENABLED and LC3_CODEC_ENABLED cannot be enabled at the same time");

#define ULL_CIS_SERVICE_UUID    (0xFF89)

#define FRAME_MS                (10)
#define SAMPLE_RATE             (AUD_SAMPRATE_48000)
#define BIT_DEPTH               (AUD_BITS_16)
STATIC_ASSERT(AUD_BITS_16 == 16,
    "BIT_DEPTH is used directly as bit width in byte-size calculations; "
    "this assumes AUD_BITS_16 == 16");

/*
 * Data source: I2S capture runs at 2 channels (stereo). The central
 * deinterleaves this into left (local playback) and right (CIS to peripheral).
 */
#define I2S_CHN_NUM             (AUD_CHANNEL_NUM_2)

/*
 * Local playback: DAC runs at 1 channel. One frame of DAC data is
 * half the size of one I2S frame (1 ch vs 2 ch).
 */
#define DAC_CHN_NUM             (AUD_CHANNEL_NUM_1)

#define FRAME_LEN               (DAC_CHN_NUM*SAMPLE_RATE*BIT_DEPTH*FRAME_MS/8/1000)

#define HEAP_SIZE               (70*1024)

#define DAC_STREAM_ID           (AUD_STREAM_ID_0)

#define I2S_STREAM_ID           (AUD_STREAM_ID_1)

#define ISO_SEND_TO_ANCHOR_OFFSET_US    (8000)

#define RCV_DATA_TO_ANCHOR_OFFSET_US    (9000)

#define DAC_TRIGGER_CH          (0)

#define ULL_CIS_ISO_INTVL_US    (10000)

#define DOWNLINK_DATA_CACHE_NUM      (5)

#if LC3_CODEC_ENABLED
#define ULL_CIS_LC3_FRAME_SIZE       (120)   /* LC3 encoded frame size in bytes */
#endif

typedef struct {
    bool opened;
    enum ULL_CIS_ROLE_T role;
    uint8_t  adv_handle;      /* peripheral only: adv handle, GAP_INVALID_ADV_HANDLE if none */
    bool cig_created;         /* true after BAP_EVENT_CIG_OPENED */
    uint8_t cig_id;           /* active CIG ID, BAP_INVALID_CIG_ID if none */
    bool cis_established;     /* true after BAP_EVENT_CIS_OPENED success */
    ull_trans_cis_cfg_t cfg;  /* cached configuration from ull_cis_open() */
    uint16_t cis_handle;      /* active CIS ISO handle, HCI_INVALID_CONN_HANDLE if none */
    uint16_t acl_handle;      /* active ACL connection handle, HCI_INVALID_CONN_HANDLE if none */
    uint32_t cig_sync_delay_us;
    uint32_t pres_delay;
    bool scan_target_found;   /* central only: target PERIPHERAL found, scan stop is expected */
    bool dac_stream_started;  /* true after dac_stream_start() succeeds */
    bool i2s_stream_started;  /* true after i2s_stream_start() succeeds */
    uint8_t *input_data_cache;
    ull_trans_buff_list_t play_pcm_list;
    ull_trans_buff_list_t play_lc3_list;
#if LC3_CODEC_ENABLED
    void    *codec_enc;    /* LC3 encoder */
    void    *codec_dec;    /* LC3 decoder */
    uint8_t *codec_enc_buf;   /* scratch buffer for encoded data (central) */
    uint8_t *codec_dec_buf;   /* scratch buffer for decoded PCM (peripheral) */
#endif
} ull_cis_env_t;

enum ULL_CIS_STREAM_TYPE_T {
    DAC_STREAM  = 0,
    I2S_STREAM  = 1,
#if PCM_RESAMPLE_ENABLED
    INPUT_PCM_STREAM = 2,
#endif
    STREAM_TYPE_MAX
};

static ull_cis_env_t ull_cis_env = {
    .cig_id = BAP_INVALID_CIG_ID,
};

static ull_trans_pid_t pid_env[STREAM_TYPE_MAX];

static int ull_cis_scan_callback(uintptr_t connhdl, gap_init_event_t event,
                                 gap_init_callback_param_t param);

/*
 * CIS Transport Design Overview
 * ==============================
 *
 * Two roles:
 *   ULL_CIS_CENTRAL    - The data source side. Captures 2-channel I2S audio,
 *                        deinterleaves it, plays the left channel locally via
 *                        DAC, and sends the right channel to the peripheral
 *                        over a CIS link.
 *   ULL_CIS_PERIPHERAL - The data sink side. Receives the right-channel audio
 *                        over CIS and plays it back locally via DAC.
 *
 * Downlink data flow (CENTRAL):
 *   I2S capture (2ch) -> input_data_cache -> pcm16_deinterleave()
 *     -> left channel  -> downlink_data_queue -> DAC playback (local)
 *     -> right channel -> app_bap_dp_itf_send_data() -> CIS TX
 *
 * Downlink data flow (PERIPHERAL):
 *   CIS RX -> cis_receive_data() -> downlink_data_queue
 *          -> dac_playback_handler() -> DAC playback
 *
 * The downlink_data_queue is used differently by each role:
 *   CENTRAL:    stores (dma_time + left_ch_frame) pairs. The DMA time is used
 *               to synchronize playback with the CIG anchor.
 *   PERIPHERAL: stores (timestamp + sdu_len + sdu_data) tuples received from
 *               the CIS link. The timestamp is used to synchronize playback.
 */
/***************************** function implementation ************************/

#if PCM_RESAMPLE_ENABLED
#define PCM_CACHE_NUM       2
#define PCM_STREAM_NUM      1

typedef int (*PCM_RESAMPLE_ITER_CALLBACK)(uint8_t index, uint8_t *buf, uint32_t len);

struct PCM_RESAMPLE_T {
    void *id;
    PCM_RESAMPLE_ITER_CALLBACK cb;
    uint8_t *iter_buf;
    uint32_t iter_len;
    uint32_t offset;
    float ratio_step;
    int32_t threshold;
    uint8_t index;
    bool is_24bit;
};

static CQueue pcm_resample_queue[PCM_STREAM_NUM];
static uint8_t *pcm_resample_queue_buff[PCM_STREAM_NUM] = {NULL};

static struct PCM_RESAMPLE_T *pcm_resample[PCM_STREAM_NUM] = {NULL};

POSSIBLY_UNUSED static void pcm_resample_sync(uint8_t index)
{
    uint32_t len = LengthOfCQueue(&pcm_resample_queue[index]);
    int diff_len = len - pcm_resample[index]->threshold;
    float ratio = ull_trans_pid_cal(&pid_env[INPUT_PCM_STREAM], diff_len/100);

    float new_step = pcm_resample[index]->ratio_step +  pcm_resample[index]->ratio_step * ratio;

    if (pcm_resample[index]->is_24bit)
    {
        audio_resample_ex_set_ratio_step_32bit((RESAMPLE_ID *)pcm_resample[index]->id, new_step);
    }
    else
    {
        audio_resample_ex_set_ratio_step((RESAMPLE_ID *)pcm_resample[index]->id, new_step);
    }
    TRACE(0, "resample radio %08d", (int32_t)(new_step * 1000000));
}

POSSIBLY_UNUSED int pcm_resample_get_data(uint8_t index, uint8_t *buf, uint32_t len)
{
    int ret = -1;
    uint32_t l = LengthOfCQueue(&pcm_resample_queue[index]);

    if (l < len) {
        TRACE(2,"pcm_resample_queue %d underflow, len %d, get %d", index, l, len);
    }
    else {
        // TRACE(2,"pcm_resample_get_data %d, len %d", index, l);
        ret = DeCQueue(&pcm_resample_queue[index], buf, len);
        ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
    }
    return ret;
}

static void pcm_resample_reset(struct PCM_RESAMPLE_T *resamp)
{
    if (resamp->is_24bit)
    {
        audio_resample_ex_flush_32bit((RESAMPLE_ID *)resamp->id);
    }
    else
    {
        audio_resample_ex_flush((RESAMPLE_ID *)resamp->id);
    }
    resamp->offset = resamp->iter_len;
}

POSSIBLY_UNUSED static int pcm_resample_run(struct PCM_RESAMPLE_T *resamp,
                                            uint8_t *buf, uint32_t len)
{
    uint32_t in_size = 0;
    uint32_t out_size = 0;
    struct RESAMPLE_IO_BUF_T io;
    enum RESAMPLE_STATUS_T status;
    int ret = 0;

    if (resamp == NULL)
    {
        TRACE(1, "%s invalid param.", __func__);
        goto _err_exit;
    }

    io.out_cyclic_start = NULL;
    io.out_cyclic_end = NULL;

    if (resamp->offset < resamp->iter_len)
    {
        io.in = buf;
        io.in_size = len;
        io.out = resamp->iter_buf + resamp->offset;
        io.out_size = resamp->iter_len - resamp->offset;

        if (resamp->is_24bit)
        {
            status = audio_resample_ex_run_32bit((RESAMPLE_ID *)resamp->id,
                                                    &io, &in_size, &out_size);
        }
        else
        {
            status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        }

        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            TRACE(1, "resample run err:%d", status);
            goto _err_exit;
        }

        buf += in_size;
        len -= in_size;
        resamp->offset += out_size;

        ASSERT(len == 0 || resamp->offset == resamp->iter_len,
            "%s: Bad resample offset: len=%d offset=%u iter_len=%u",
            __func__, len, resamp->offset, resamp->iter_len);

        if (resamp->offset == resamp->iter_len)
        {
            if (resamp->cb)
            {
                ret = resamp->cb(resamp->index, resamp->iter_buf, resamp->iter_len);
                if (ret)
                {
                    goto _err_exit;
                }
            }
        }
    }

    while (len)
    {
        io.in = buf;
        io.in_size = len;
        io.out = resamp->iter_buf;
        io.out_size = resamp->iter_len;

        if (resamp->is_24bit)
        {
            status = audio_resample_ex_run_32bit((RESAMPLE_ID *)resamp->id,
                                                    &io, &in_size, &out_size);
        }
        else
        {
            status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        }

        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            TRACE(1, "resample run err:%d", status);
            goto _err_exit;
        }

        ASSERT(in_size <= len,
            "%s: Bad resample in_size: in_size=%u len=%u", __func__, in_size, len);
        ASSERT(out_size <= resamp->iter_len,
            "%s: Bad resample out_size: out_size=%u iter_len=%u",
            __func__, out_size, resamp->iter_len);

        buf += in_size;
        len -= in_size;
        if (out_size == resamp->iter_len)
        {
            if (resamp->cb)
            {
                ret = resamp->cb(resamp->index, resamp->iter_buf, resamp->iter_len);
                if (ret)
                {
                    goto _err_exit;
                }
            }
        }
        else
        {
            resamp->offset = out_size;
            ASSERT(len == 0, "%s: Bad resample len: len=%u in_size=%u", __func__, len, in_size);
        }
    }

    return 0;

_err_exit:
    if (resamp)
    {
        pcm_resample_reset(resamp);
    }

    memset(buf, 0, len);

    return 1;
}

static int pcm_resample_store_data(uint8_t index, uint8_t *buf, uint32_t len)
{
    int ret = CQ_ERR;

    while (AvailableOfCQueue(&pcm_resample_queue[index]) < (int)len &&
        LengthOfCQueue(&pcm_resample_queue[index]) >= (int)len)
    {
        ret = DeCQueue(&pcm_resample_queue[index], NULL, len);
        ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
        TRACE(2,"pcm_resample_queue %d overflow, discard", index);
    }

    ret = EnCQueue(&pcm_resample_queue[index], buf, len);
    ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);

    return ret;
}

static int pcm_resample_cb(uint8_t index, uint8_t *buf, uint32_t len)
{
    int ret = pcm_resample_store_data(index, buf, len);

    return ret;
}

struct PCM_RESAMPLE_T *pcm_resample_open(uint8_t index,
        const struct RESAMPLE_COEF_T *coef, enum AUD_CHANNEL_NUM_T chans,
        uint8_t bits, PCM_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    TRACE(0,"pcm resample is opened.");
    struct PCM_RESAMPLE_T *resamp;
    struct RESAMPLE_CFG_T cfg;
    enum RESAMPLE_STATUS_T status;
    uint32_t size = 0;
    uint32_t resamp_size = 0;
    uint8_t *buf = NULL;

    if (bits > 16)
    {
        resamp_size = audio_resample_ex_get_buffer_size_32bit(chans,
                                                AUD_BITS_32, coef->phase_coef_num);
    }
    else
    {
        resamp_size = audio_resample_ex_get_buffer_size(chans, AUD_BITS_16, coef->phase_coef_num);
    }

    size = sizeof(struct PCM_RESAMPLE_T);
    size += ALIGN(iter_len, 4);
    size += resamp_size;

    syspool_get_buff(&buf, size);
    ASSERT(buf != NULL, "%s, buf is NULL!!!", __func__);

    resamp = (struct PCM_RESAMPLE_T *)buf;
    buf += sizeof(*resamp);
    resamp->cb = cb;
    resamp->iter_buf = buf;
    buf += ALIGN(iter_len, 4);
    resamp->iter_len = iter_len;
    resamp->offset = iter_len;
    resamp->ratio_step = ratio_step;
    resamp->threshold = PCM_CACHE_NUM*iter_len;
    resamp->index = index;
    resamp->is_24bit = bits > 16 ? true : false;

    memset(&cfg, 0, sizeof(cfg));
    cfg.chans = chans;
    if (resamp->is_24bit)
    {
        cfg.bits = AUD_BITS_32;
    }
    else
    {
        cfg.bits = AUD_BITS_16;
    }
    cfg.ratio_step = ratio_step;
    cfg.coef = coef;
    cfg.buf = buf;
    cfg.size = resamp_size;

    if (resamp->is_24bit)
    {
        status = audio_resample_ex_open_32bit(&cfg, (RESAMPLE_ID *)&resamp->id);
    }
    else
    {
        status = audio_resample_ex_open(&cfg, (RESAMPLE_ID *)&resamp->id);
    }
    ASSERT(status == RESAMPLE_STATUS_OK, "%s: Failed to open resample: %d", __func__, status);

    return resamp;
}

void ull_trans_pcm_resample_open(uint8_t index,
                            int sample_rate_src,
                            int sample_rate_dst,
                            uint8_t channel_num,
                            uint8_t bits,
                            int frame_len)
{
    TRACE(2,"[%s] sample_rate_src = %d", __func__, sample_rate_src);
    TRACE(2,"[%s] sample_rate_dst = %d", __func__, sample_rate_dst);
    TRACE(2,"[%s] channel_num = %d", __func__, channel_num);
    TRACE(2,"[%s] bits = %d", __func__, bits);
    TRACE(2,"[%s] size = %d", __func__, frame_len);

    enum AUD_CHANNEL_NUM_T chans = (enum AUD_CHANNEL_NUM_T)channel_num;

    int cqueue_len = channel_num * frame_len * (PCM_CACHE_NUM + 1);
    syspool_get_buff(&pcm_resample_queue_buff[index], cqueue_len);
    ASSERT(pcm_resample_queue_buff[index] != NULL,
        "[%s] pcm_resample_queue_buff index %d, size=%u", __func__, index, cqueue_len);
    InitCQueue(&pcm_resample_queue[index], cqueue_len, pcm_resample_queue_buff[index]);

    const struct RESAMPLE_COEF_T *coef = &resample_coef_any_up256;

    pcm_resample[index] = pcm_resample_open(index,
                                            coef,
                                            chans,
                                            bits,
                                            pcm_resample_cb,
                                            channel_num * frame_len,
                                             (float)sample_rate_src / sample_rate_dst);
}

static void ull_trans_pcm_resample_close(uint8_t index)
{
    if (pcm_resample[index]->is_24bit)
    {
        audio_resample_ex_close_32bit((RESAMPLE_ID *)pcm_resample[index]->id);
    }
    else
    {
        audio_resample_ex_close((RESAMPLE_ID *)pcm_resample[index]->id);
    }
}
#endif

static uint32_t ull_cis_get_anchor_point(void)
{
    if (ull_cis_env.cis_handle == HCI_INVALID_CONN_HANDLE)
    {
        return 0;
    }

    return btdrv_reg_op_cig_anchor_timestamp(BLE_CISHDL_TO_ACTID(ull_cis_env.cis_handle));
}

static void ull_cis_pid_init(enum ULL_CIS_STREAM_TYPE_T type)
{
    ull_trans_pid_init(&pid_env[type]);
}

SRAM_TEXT_LOC
static void ull_cis_pid_adjust(enum ULL_CIS_STREAM_TYPE_T type, int32_t diff_time)
{
    float result = 0.0;
    result = ull_trans_pid_cal(&pid_env[type], diff_time);

    if (type == DAC_STREAM)
    {
        af_stream_tune(DAC_STREAM_ID, AUD_STREAM_PLAYBACK, result);
    }
    else if (type == I2S_STREAM)
    {
#if !PCM_RESAMPLE_ENABLED
        bt_drv_reg_op_turning_cig_anchor(diff_time);
#endif
    }
}

/*
 * Retrieve the BT-clock timestamp (in us) of the last DMA transfer-complete
 * for the given stream. Returns 0 if the DMA channel is not active.
 * Shared by dac_playback_handler and i2s_capture_handler to avoid
 * duplicating the bt time conversion boilerplate.
 */
SRAM_TEXT_LOC
static uint32_t ull_cis_get_dma_time(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t dmaIrqHappeningTimeUs = 0;
    uint32_t btclk;
    uint16_t btcnt;
    uint8_t adma_ch = HAL_DMA_CHAN_NONE;
    adma_ch = af_stream_get_dma_chan(id, stream);
    uint32_t dma_base = af_stream_get_dma_base_addr(id, stream);

    if (adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt, adma_ch&0xFF, dma_base);
        dmaIrqHappeningTimeUs = bt_syn_ble_bt_time_to_bts(btclk, btcnt);
    }

    return dmaIrqHappeningTimeUs;
}

SRAM_TEXT_LOC
static void ull_cis_tuning(enum ULL_CIS_STREAM_TYPE_T type,
                            uint32_t dmaIrqHappeningTimeUs, int16_t anchor_offset)
{
    if (dmaIrqHappeningTimeUs != 0)
    {
        uint32_t anchor_time = ull_cis_get_anchor_point();
        int32_t dma_anchor_diff_time = 0;
        int32_t diff_time = 0;

        if (anchor_time)
        {
            dma_anchor_diff_time = ull_trans_clk_32_bit_diff(dmaIrqHappeningTimeUs, anchor_time);

            if (type == I2S_STREAM && dma_anchor_diff_time < ISO_SEND_TO_ANCHOR_OFFSET_US)
            {
                dma_anchor_diff_time += ULL_CIS_ISO_INTVL_US;
            }

            diff_time = anchor_offset - dma_anchor_diff_time;

            ull_cis_pid_adjust(type, diff_time);
        }

        if (ABS(diff_time) > 1)
        {
            TRACE(0, "type %d dma %u anchor %u anchor_gapus %d diff %d",
                type, dmaIrqHappeningTimeUs, anchor_time, dma_anchor_diff_time, diff_time);
        }
    }

    /*
     * Track DMA callback count and last DMA time, mirroring the BIS module.
     * dma_cnt can be used for tune-interval gating; dma_time is consumed by
     * the downlink combine logic in dac_playback_handler.
     */
    pid_env[type].dma_cnt++;
    pid_env[type].dma_time = dmaIrqHappeningTimeUs;
}

SRAM_TEXT_LOC
static void pcm16_deinterleave(const uint8_t *data, int len,
                       uint8_t *bufL, uint8_t *bufR)
{
    if (!data || (len & 3) || (!bufL && !bufR)) {
        return;
    }

    const uint8_t ch_num = 2;
    const int frames = len / ch_num / sizeof(int16_t);
    const uint16_t *p = (const uint16_t *)data;

    if (bufL && bufR) {
        uint16_t *L = (uint16_t *)bufL;
        uint16_t *R = (uint16_t *)bufR;
        for (int i = 0; i < frames; i++) {
            L[i] = p[2 * i];
            R[i] = p[2 * i + 1];
        }
    } else if (bufL) {
        uint16_t *L = (uint16_t *)bufL;
        for (int i = 0; i < frames; i++) {
            L[i] = p[2 * i];
        }
    } else {
        uint16_t *R = (uint16_t *)bufR;
        for (int i = 0; i < frames; i++) {
            R[i] = p[2 * i + 1];
        }
    }
}

static bool ull_trans_fetch_frame(ull_trans_buff_list_t *list,
                                    uint8_t *out,
                                    uint32_t out_len,
                                    uint32_t dmaIrqHappeningTimeUs,
                                    int32_t expect_diff_time)
{
    ull_trans_data_t *frame = NULL;
    do
    {
        list->node = ull_trans_list_begin(list);
        if (NULL == list->node)
        {
            TRACE(0, "WARNING: frame data empty");
            return false;
        }
        frame = (ull_trans_data_t *)ull_trans_list_node(list);
        uint32_t time_stamp = frame->time_stamp;
        int32_t dma_diff_time = ull_trans_clk_32_bit_diff(time_stamp,
                                                            dmaIrqHappeningTimeUs);
        int32_t diff_time = dma_diff_time - expect_diff_time;

#if ULL_CIS_DEBUG
        TRACE(3, "dac dma %u cache %u diff_time %d",
            dmaIrqHappeningTimeUs, time_stamp, diff_time);
#endif

        if (ABS(diff_time) < 5000)
        {
            bool is_plc = frame->is_plc;
            if (is_plc == false)
            {
                if (frame->data_len == out_len)
                {
                    memcpy(out, frame->data, frame->data_len);
                }
                else
                {
                    is_plc = true;
                    TRACE(2, "WARNING: frame data_len %u != out_len %u",
                          frame->data_len, out_len);
                }
            }
            ull_trans_list_remove(list, frame);
            return is_plc;
        }
        else if (diff_time > 0)
        {
            ull_trans_list_remove(list, frame);
            TRACE(0, "WARNING: early frame, discard");
        }
        else if (diff_time < 0)
        {
            TRACE(0, "WARNING: late frame, empty");
            return false;
        }
    } while (1);
}

static void ull_trans_store_frame(ull_trans_buff_list_t *list,
                                    uint8_t *in,
                                    uint16_t input_len,
                                    uint32_t time_stamp)
{
    ull_trans_data_t *frame = ull_trans_data_malloc(input_len);
    frame->time_stamp = time_stamp;
    if (input_len > 0 && frame->data)
    {
        memcpy(frame->data, in, input_len);
    }
    else
    {
        frame->is_plc = true;
    }
    ull_trans_list_append(list, frame);
}

/*
 * CENTRAL downlink: deinterleave the cached I2S frame, queue the left
 * channel for local playback (tagged with DMA time), and send the right
 * channel over CIS. Then search the queue for the frame whose DMA time
 * best matches the expected anchor offset and copy it into buf.
 */
SRAM_TEXT_LOC
static void dac_central_handler(uint8_t *buf, uint32_t len,
                                uint32_t dmaIrqHappeningTimeUs)
{
    uint16_t pcm_frame_len = len;
    uint8_t *bufL = (uint8_t*)gaf_stream_heap_cmalloc(1, pcm_frame_len);
    uint8_t *bufR = (uint8_t*)gaf_stream_heap_cmalloc(1, pcm_frame_len);

#if PCM_RESAMPLE_ENABLED
    int ret;
    if (pid_env[DAC_STREAM].triggered == false)
    {
        uint32_t l = LengthOfCQueue(&pcm_resample_queue[0]);
        uint32_t cache_len = pcm_frame_len*2*PCM_CACHE_NUM;
        if (l >= cache_len)
        {
            pid_env[DAC_STREAM].triggered = true;
            uint32_t drop_len = l - cache_len;
            if (drop_len > 0)
            {
                ret = DeCQueue(&pcm_resample_queue[0], NULL, drop_len);
                ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
            }
        }
    }

    if (pid_env[DAC_STREAM].triggered == true)
    {
        pcm_resample_sync(0);
        ret = pcm_resample_get_data(0, ull_cis_env.input_data_cache, pcm_frame_len*2);
        if (ret != CQ_OK)
        {
            memset(ull_cis_env.input_data_cache, 0, pcm_frame_len*2);
            TRACE(0, "input data empty data!!!");
        }
    }
    else
    {
        memset(ull_cis_env.input_data_cache, 0, pcm_frame_len*2);
        TRACE(0, "warning, pcm cache not ready");
    }
#endif

    pcm16_deinterleave(ull_cis_env.input_data_cache, pcm_frame_len*2, bufL, bufR);

    int32_t expect_diff_time = ull_cis_env.cig_sync_delay_us +
                                ull_cis_env.pres_delay +
                                ISO_SEND_TO_ANCHOR_OFFSET_US;

#if LC3_CODEC_ENABLED
    ull_trans_buff_list_t *list = &ull_cis_env.play_lc3_list;
    uint32_t encode_lc3_len = 0;
    ull_codec_encode(ull_cis_env.codec_enc,
                        ull_cis_env.input_data_cache,
                        pcm_frame_len*2,
                        ull_cis_env.codec_enc_buf,
                        &encode_lc3_len);
    if (encode_lc3_len > 0)
    {
        TRACE(0, "encode_lc3_len %u", encode_lc3_len);
        uint8_t *lc3L = ull_cis_env.codec_enc_buf;
        uint8_t *lc3R = ull_cis_env.codec_enc_buf + ULL_CIS_LC3_FRAME_SIZE;

        ull_trans_store_frame(list, lc3L, ULL_CIS_LC3_FRAME_SIZE, dmaIrqHappeningTimeUs);
        app_bap_dp_itf_send_data(ull_cis_env.cis_handle, 0, lc3R, ULL_CIS_LC3_FRAME_SIZE, 0);
    }
    else
    {
        TRACE(0, "encoder err");
        memset(ull_cis_env.codec_enc_buf, 0, ULL_CIS_LC3_FRAME_SIZE*I2S_CHN_NUM);
    }

    uint32_t decode_pcm_len = 0;
    bool is_plc = ull_trans_fetch_frame(list, ull_cis_env.codec_dec_buf, ULL_CIS_LC3_FRAME_SIZE, dmaIrqHappeningTimeUs, expect_diff_time);
    if (is_plc)
    {
        TRACE(0, "central PLC frame");
        // TODO PLC
        memset(buf, 0, len);
    }
    else
    {
        ull_codec_decode(ull_cis_env.codec_dec, ull_cis_env.codec_dec_buf,
                            ULL_CIS_LC3_FRAME_SIZE, buf, &decode_pcm_len);
        if (decode_pcm_len > 0)
        {
            TRACE(0, "decode_pcm_len %u", decode_pcm_len);
        }
        else
        {
            TRACE(0, "decoder err");
            memset(buf, 0, len);
        }
    }
#else
    ull_trans_buff_list_t *list = &ull_cis_env.play_pcm_list;
    ull_trans_store_frame(list, bufL, pcm_frame_len, dmaIrqHappeningTimeUs);
    app_bap_dp_itf_send_data(ull_cis_env.cis_handle, 0, bufR, pcm_frame_len, 0);

    bool is_plc = ull_trans_fetch_frame(list, buf, len, dmaIrqHappeningTimeUs, expect_diff_time);
    if (is_plc)
    {
        // TODO PLC
        memset(buf, 0, len);
    }
#endif

    gaf_stream_heap_free(bufL);
    gaf_stream_heap_free(bufR);
}

/*
 * PERIPHERAL downlink: search the queue for the CIS SDU whose timestamp
 * best matches the presentation delay and copy it into buf.
 */
SRAM_TEXT_LOC
static void dac_peripheral_handler(uint8_t *buf, uint32_t len,
                                   uint32_t dmaIrqHappeningTimeUs)
{
    int32_t expect_diff_time = ull_cis_env.pres_delay;
#if LC3_CODEC_ENABLED
    ull_trans_buff_list_t *list = &ull_cis_env.play_lc3_list;
    uint32_t decode_pcm_len = 0;
    bool is_plc = ull_trans_fetch_frame(list,
                                        ull_cis_env.codec_dec_buf,
                                        ULL_CIS_LC3_FRAME_SIZE,
                                        dmaIrqHappeningTimeUs,
                                        expect_diff_time);
    if (is_plc)
    {
        // TODO PLC
        memset(buf, 0, len);
    }
    else
    {
        ull_codec_decode(ull_cis_env.codec_dec, ull_cis_env.codec_dec_buf,
                            ULL_CIS_LC3_FRAME_SIZE, buf, &decode_pcm_len);
        if (decode_pcm_len > 0)
        {
            TRACE(0, "decode_pcm_len %u", decode_pcm_len);
        }
        else
        {
            TRACE(0, "decoder err");
            memset(buf, 0, len);
        }
    }

#else
    ull_trans_buff_list_t *list = &ull_cis_env.play_pcm_list;
    bool is_plc = ull_trans_fetch_frame(list, buf, len, dmaIrqHappeningTimeUs, expect_diff_time);
    if (is_plc)
    {
        // TODO PLC
        memset(buf, 0, len);
    }
#endif
}

SRAM_TEXT_LOC
static uint32_t dac_playback_handler(uint8_t *buf, uint32_t len)
{
    uint32_t dmaIrqHappeningTimeUs = ull_cis_get_dma_time(DAC_STREAM_ID, AUD_STREAM_PLAYBACK);

    ull_cis_tuning(DAC_STREAM, dmaIrqHappeningTimeUs, ISO_SEND_TO_ANCHOR_OFFSET_US);

    if (ull_cis_env.role == ULL_CIS_CENTRAL)
    {
        dac_central_handler(buf, len, dmaIrqHappeningTimeUs);
    }
    else if (ull_cis_env.role == ULL_CIS_PERIPHERAL)
    {
        dac_peripheral_handler(buf, len, dmaIrqHappeningTimeUs);
    }

#if ULL_CIS_DEBUG
    DUMP16("%04x ", buf, 8);
#endif

    return len;
}

static void dac_stream_start(void)
{
    struct AF_STREAM_CONFIG_T dac_cfg;
    uint8_t channel_num = DAC_CHN_NUM;
    if (DAC_CHN_NUM > AUD_CHANNEL_NUM_2)
    {
        channel_num = AUD_CHANNEL_NUM_2;
    }

    uint8_t *dac_playback_buf = NULL;
    uint32_t dac_playback_data_size = (uint32_t)((uint64_t)channel_num * SAMPLE_RATE *
                                                 BIT_DEPTH * FRAME_MS / 8 / 1000);

    memset(&dac_cfg, 0, sizeof(dac_cfg));
    uint32_t chan_map = 0;

    for (uint32_t i = 0; i < channel_num; i++) {
        chan_map |= AUD_CHANNEL_MAP_CH0 << i;
    }

    dac_cfg.bits = (enum AUD_BITS_T)BIT_DEPTH;
    dac_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)channel_num;
    dac_cfg.channel_map = (AUD_CHANNEL_MAP_T)chan_map;
    dac_cfg.sample_rate = SAMPLE_RATE;

    dac_cfg.device = AUD_STREAM_USE_INT_CODEC;
    dac_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;

    dac_cfg.vol = TGT_VOLUME_LEVEL_7;
    dac_cfg.handler = dac_playback_handler;
    dac_cfg.data_size = dac_playback_data_size*2;
    syspool_get_buff(&dac_playback_buf, dac_cfg.data_size);
    ASSERT(dac_playback_buf != NULL,
        "[%s] dac_playback_buf alloc failed, size=%u", __func__, dac_cfg.data_size);
    dac_cfg.data_ptr = AUDIO_CACHE_2_UNCACHE(dac_playback_buf);

    TRACE(3,"[%s] dac playback sample_rate: %d, bits = %d",
        __func__, dac_cfg.sample_rate, dac_cfg.bits);

    hal_cmu_audio_resample_enable();

    af_stream_tune(DAC_STREAM_ID, AUD_STREAM_PLAYBACK, 0);
    af_stream_open(DAC_STREAM_ID, AUD_STREAM_PLAYBACK, &dac_cfg);

    ull_trans_dma_tc_enable(DAC_STREAM_ID, AUD_STREAM_PLAYBACK);

    btdrv_syn_clr_trigger(DAC_TRIGGER_CH);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC,
                                AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC,
                                AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
    af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC, AUD_STREAM_PLAYBACK, 0);

    af_stream_start(DAC_STREAM_ID, AUD_STREAM_PLAYBACK);
}

static void dac_stream_stop(void)
{
    ull_trans_dma_tc_disable(DAC_STREAM_ID, AUD_STREAM_PLAYBACK);

    af_stream_stop(DAC_STREAM_ID, AUD_STREAM_PLAYBACK);
    af_stream_close(DAC_STREAM_ID, AUD_STREAM_PLAYBACK);

    btdrv_syn_clr_trigger(DAC_TRIGGER_CH);
}

SRAM_TEXT_LOC
static uint32_t i2s_capture_handler(uint8_t *buf, uint32_t len)
{
    uint32_t dmaIrqHappeningTimeUs = ull_cis_get_dma_time(I2S_STREAM_ID, AUD_STREAM_CAPTURE);

    ull_cis_tuning(I2S_STREAM, dmaIrqHappeningTimeUs, RCV_DATA_TO_ANCHOR_OFFSET_US);

#if ULL_CIS_DEBUG
    // static uint32_t count = 0;
    // count++;
    // if (count % 100 != 0)
    //     pcm_sin_more_data_stereo(3, 3, buf, len);
    DUMP16("%04x ", buf, 16);
#endif

    /*
     * Cache the latest I2S (uplink) PCM frame. The central-side
     * dac_playback_handler deinterleaves this cache to extract left/right
     * channels: one channel is queued locally for downlink playback, the
     * other is sent over CIS to the peripheral.
     */
#if PCM_RESAMPLE_ENABLED
    pcm_resample_run(pcm_resample[0], buf, len);
#else
    memcpy(ull_cis_env.input_data_cache, buf, len);
#endif

    return len;
}

static void i2s_stream_start(void)
{
    struct AF_STREAM_CONFIG_T i2s_cfg;
    uint8_t channel_num = I2S_CHN_NUM;
    if (I2S_CHN_NUM > AUD_CHANNEL_NUM_2)
    {
        channel_num = AUD_CHANNEL_NUM_8;
    }

    uint8_t *i2s_capture_buf = NULL;
    uint32_t i2s_capture_data_size = (uint32_t)((uint64_t)channel_num * SAMPLE_RATE *
                                                 BIT_DEPTH * FRAME_MS / 8 / 1000);

    syspool_get_buff(&ull_cis_env.input_data_cache, i2s_capture_data_size);
    ASSERT(ull_cis_env.input_data_cache != NULL,
        "[%s] input_data_cache alloc failed, size=%u", __func__, i2s_capture_data_size);

    memset(&i2s_cfg, 0, sizeof(i2s_cfg));
    uint32_t chan_map = 0;

    for (uint32_t i = 0; i < channel_num; i++) {
        chan_map |= AUD_CHANNEL_MAP_CH0 << i;
    }

    i2s_cfg.bits = (enum AUD_BITS_T)BIT_DEPTH;
    i2s_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)channel_num;
    i2s_cfg.channel_map = (AUD_CHANNEL_MAP_T)chan_map;
    i2s_cfg.sample_rate = SAMPLE_RATE;

    i2s_cfg.device = AUD_STREAM_USE_I2S0_SLAVE;
    i2s_cfg.io_path = AUD_IO_PATH_NULL;
    i2s_cfg.slot_cycles =  i2s_cfg.bits;
    i2s_cfg.fs_cycles = i2s_cfg.bits;
    i2s_cfg.fs_edge = AUD_FS_FIRST_EDGE_POS;

    i2s_cfg.vol = TGT_VOLUME_LEVEL_7;
    i2s_cfg.handler = i2s_capture_handler;
    i2s_cfg.data_size = i2s_capture_data_size*2;
    syspool_get_buff(&i2s_capture_buf, i2s_cfg.data_size);
    ASSERT(i2s_capture_buf != NULL,
        "[%s] i2s_capture_buf alloc failed, size=%u", __func__, i2s_cfg.data_size);
    i2s_cfg.data_ptr = AUDIO_CACHE_2_UNCACHE(i2s_capture_buf);

    TRACE(3,"[%s] i2s capture sample_rate: %d, bits = %d",
        __func__, i2s_cfg.sample_rate, i2s_cfg.bits);

    hal_cmu_audio_resample_disable();

    af_stream_tune(I2S_STREAM_ID, AUD_STREAM_CAPTURE, 0);
    af_stream_open(I2S_STREAM_ID, AUD_STREAM_CAPTURE, &i2s_cfg);

    ull_trans_dma_tc_enable(I2S_STREAM_ID, AUD_STREAM_CAPTURE);

    af_stream_start(I2S_STREAM_ID, AUD_STREAM_CAPTURE);

    hal_cmu_audio_resample_enable();
}

static void i2s_stream_stop(void)
{
    ull_trans_dma_tc_disable(I2S_STREAM_ID, AUD_STREAM_CAPTURE);

    af_stream_stop(I2S_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_close(I2S_STREAM_ID, AUD_STREAM_CAPTURE);
}

static void cis_receive_data(uint16_t conhdl)
{
    gaf_media_data_t *p_sdu_buf = NULL;

    while ((p_sdu_buf = (gaf_media_data_t *)app_bap_dp_itf_get_rx_data(conhdl, NULL)))
    {
#if ULL_CIS_DEBUG
        TRACE(0,"timestamp %u seq 0x%x pkt_status:%d data_len:%d", p_sdu_buf->time_stamp,
            p_sdu_buf->pkt_seq_nb, p_sdu_buf->pkt_status, p_sdu_buf->data_len);
#endif

        if (ull_cis_env.role == ULL_CIS_PERIPHERAL)
        {
#if LC3_CODEC_ENABLED
            ull_trans_buff_list_t *list = &ull_cis_env.play_lc3_list;
#else
            ull_trans_buff_list_t *list = &ull_cis_env.play_pcm_list;
#endif
            ull_trans_store_frame(list,
                                 p_sdu_buf->sdu_data,
                                 p_sdu_buf->data_len,
                                 p_sdu_buf->time_stamp);
        }
        gaf_stream_data_free(p_sdu_buf);
    }
}


static void ull_cis_establish(uint16_t cis_handle)
{
    if (cis_handle == HCI_INVALID_CONN_HANDLE)
    {
        TRACE(0, "cis_handle invalid");
        return;
    }

    if (ull_cis_env.acl_handle == HCI_INVALID_CONN_HANDLE)
    {
        TRACE(0, "acl_handle invalid");
        return;
    }

    bap_create_cis(cis_handle, ull_cis_env.acl_handle);
}

static int cis_event_callback(uintptr_t group_id, bap_event_t event, bap_event_param_t param)
{
#if ULL_CIS_DEBUG
    TRACE(0,"cis_event_callback %d, evevt %d", group_id, event - BAP_EVENT_CIG_OPENED);
#endif

    switch (event)
    {
        case BAP_EVENT_CIG_OPENED:
        case BAP_EVENT_CIG_UPDATE:
        {
            TRACE(0,"cig created cig_id:%x cis_count:%x cis_id:%x cis_handle:%x",
                    param.cig_opened->cig_id,
                    param.cig_opened->cis_count,
                    param.cig_opened->cis_id[0],
                    param.cig_opened->cis_handle[0]);

            ull_cis_env.cig_created = true;
            ull_cis_env.cig_id = param.cig_opened->cig_id;
            ull_cis_establish(param.cig_opened->cis_handle[0]);
        }
        break;
        case BAP_EVENT_CIG_CLOSED:
        {
            TRACE(0,"cig removed cig_id:%x",param.cig_closed->cig_id);
            ull_cis_env.cig_created = false;

            if (ull_cis_env.cig_id != BAP_INVALID_CIG_ID)
            {
                bap_remove_cig(ull_cis_env.cig_id);
                ull_cis_env.cig_id = BAP_INVALID_CIG_ID;
            }

            ull_cis_close();
            ull_cis_open(ull_cis_env.role, NULL);
        }
        break;
        case BAP_EVENT_CIS_OPENED:
        {
            if (param.cis_opened->error_code == BES_ERROR_NO_ERROR)
            {
                ull_cis_env.cis_established = true;

                bap_iso_param_t iso_data_param = {0};
                iso_data_param.controller_delay_us = 0;
                iso_data_param.codec_cfg_len = 0;

                const struct data_path_itf *_rx_dp_itf = NULL;
                _rx_dp_itf = data_path_itf_get(ISO_DP_ISOOHCI, ISO_SEL_RX);
                if (_rx_dp_itf == NULL)
                {
                    TRACE(0, "get rx data path interface failed");
                    _rx_dp_itf = data_path_itf_get(ISO_DP_DISABLE, ISO_SEL_RX);
                }
                app_bap_set_rx_dp_itf((struct data_path_itf *)_rx_dp_itf);
                bap_setup_iso_rx_data_path(param.cis_opened->stream->iso_handle,
                                           (const bap_iso_param_t *)&iso_data_param);

                const struct data_path_itf *_tx_dp_itf = NULL;
                _tx_dp_itf = data_path_itf_get(ISO_DP_ISOOHCI, ISO_SEL_TX);
                if (_tx_dp_itf == NULL)
                {
                    TRACE(0, "get tx data path interface failed");
                    _tx_dp_itf = data_path_itf_get(ISO_DP_DISABLE, ISO_SEL_TX);
                }
                app_bap_set_tx_dp_itf((struct data_path_itf *)_tx_dp_itf);
                bap_setup_iso_tx_data_path(param.cis_opened->stream->iso_handle,
                                           (const bap_iso_param_t *)&iso_data_param);

                ull_cis_env.cis_handle = param.cis_opened->stream->iso_handle;
                ull_cis_env.cig_sync_delay_us = param.cis_opened->timing->cig_sync_delay_us;

                app_bap_dp_itf_data_come_callback_register((void *)cis_receive_data);

                int32_t pres_delay_us = -(int32_t)ull_cis_env.cig_sync_delay_us
                                        - ISO_SEND_TO_ANCHOR_OFFSET_US;
                while (pres_delay_us < 0)
                {
                    pres_delay_us += ULL_CIS_ISO_INTVL_US;
                }
                ull_cis_env.pres_delay = pres_delay_us;

                TRACE(0,"cis conn group_id:%x stream_id:%x iso_handle:%x",
                    param.cis_opened->stream->group_id,
                    param.cis_opened->stream->stream_id,
                    param.cis_opened->stream->iso_handle);

                TRACE(0, "cig_sync_delay_us %d, cis_sync_delay_us %d, "
                         "transport_latency %d %d pres_delay %d",
                    param.cis_opened->timing->cig_sync_delay_us,
                    param.cis_opened->timing->cis_sync_delay_us,
                    param.cis_opened->timing->transport_latency_c2p_us,
                    param.cis_opened->timing->transport_latency_p2c_us,
                    ull_cis_env.pres_delay);

                if (ull_cis_env.role == ULL_CIS_CENTRAL)
                {
                    i2s_stream_start();
                    ull_cis_env.i2s_stream_started = true;
                }
                dac_stream_start();
                ull_cis_env.dac_stream_started = true;
                uint32_t anchor_time = ull_cis_get_anchor_point();
                uint32_t current_time = btdrv_reg_op_syn_get_cis_curr_time();
                uint32_t expect_time = anchor_time - ISO_SEND_TO_ANCHOR_OFFSET_US;
                ull_trans_set_dma_trigger(current_time, expect_time, DAC_TRIGGER_CH,
                                          FRAME_MS * 1000, ULL_CIS_ISO_INTVL_US);
            }
            else
            {
                TRACE(0,"cis failed group_id:%x stream_id:%x error_code:%x",
                    param.cis_opened->stream->group_id,
                    param.cis_opened->stream->stream_id,
                    param.cis_opened->error_code);

                ull_cis_close();
                ull_cis_open(ull_cis_env.role, NULL);
            }
        }
        break;
        case BAP_EVENT_CIS_CLOSED:
        {
            TRACE(0,"cis discon group_id:%x stream_id:%x iso_handle:%x error_code:%x",
                        param.cis_closed->stream->group_id,
                        param.cis_closed->stream->stream_id,
                        param.cis_closed->stream->iso_handle,
                        param.cis_closed->error_code);
            ull_cis_env.cis_established = false;

            if (param.cis_closed->error_code == BES_ERROR_CON_TIMEOUT)
            {
                ull_cis_close();
                ull_cis_open(ull_cis_env.role, NULL);
            }
        }
        break;
        case BAP_EVENT_CIS_OPEN_REQ:
        {
            TRACE(0,"BAP_EVENT_CIS_OPEN_REQ ");
            bap_accept_cis_request(param.cis_open_req->stream->iso_handle, true);
        }
        break;
        case BAP_EVENT_CIS_REJECTED:
            break;
        case BAP_EVENT_ISO_PATH_SETUP:
        {
            TRACE(0,"ISO_PATH_SETUP group_id:%x iso_handle:%x tx_path_setup:%x rx_path_setup:%x",
                                             param.iso_path_setup->stream->group_id,
                                             param.iso_path_setup->stream->iso_handle,
                                             param.iso_path_setup->stream->iso_flag.tx_path_setup,
                                             param.iso_path_setup->stream->iso_flag.rx_path_setup);
        }
        break;
        case BAP_EVENT_ISO_PATH_REMOVED:
            break;
        default:
            break;
    }

    return BT_STS_SUCCESS;
}

static void ull_cis_set_cig_parameters(void)
{
    bap_cig_param_t test_cig = {0};
    bap_cis_param_t test_cis[1] = {0};
    bap_cis_config_t test_cis_cfg = {0};
    test_cis[0].cfg = &test_cis_cfg;

    /* Use configured values from ull_cis_open() if available, otherwise defaults */
    uint32_t sdu_interval = (ull_cis_env.cfg.sdu_interval != 0) ?
                            ull_cis_env.cfg.sdu_interval : ULL_CIS_ISO_INTVL_US;
#if LC3_CODEC_ENABLED
    uint16_t max_sdu = ULL_CIS_LC3_FRAME_SIZE;
#else
    uint16_t max_sdu = (ull_cis_env.cfg.max_sdu_size != 0) ?
                       ull_cis_env.cfg.max_sdu_size : FRAME_LEN;
#endif

    /* cig param */
    test_cig.sdu_interval_c2p_us = sdu_interval;
    test_cig.sdu_interval_p2c_us = sdu_interval;
    test_cig.test_ft_c2p = 0x01;
    test_cig.test_ft_p2c = 0x01;
    test_cig.test_iso_interval_1_25ms = 0x08;
    test_cig.worst_case_sca = 0X00;
    test_cig.packing = 0x00;
    test_cig.framing = 0x00;

    test_cis_cfg.cis_id = 0x00;
    test_cis_cfg.test_nse = 0x02;
    test_cis_cfg.max_sdu_c2p = max_sdu;
    test_cis_cfg.max_sdu_p2c = max_sdu;
    test_cis_cfg.test_max_pdu_c2p = max_sdu;
    test_cis_cfg.test_max_pdu_p2c = max_sdu;
    test_cis_cfg.test_bn_c2p = 0x01;
    test_cis_cfg.test_bn_p2c = 0x01;

#if LC3_CODEC_ENABLED
    test_cis_cfg.phy_bits_c2p = GAP_PHY_BIT_LE_2M;
    test_cis_cfg.phy_bits_p2c = GAP_PHY_BIT_LE_2M;
#else
    test_cis_cfg.phy_bits_c2p = GAP_PHY_BIT_LE_HDT;
    test_cis_cfg.phy_bits_p2c = GAP_PHY_BIT_LE_HDT;
    test_cis_cfg.hdt_rates_bf_c2p = GAP_PHY_RATES_BIT_LE_HDT_7_5;
    test_cis_cfg.hdt_rates_bf_p2c = GAP_PHY_RATES_BIT_LE_HDT_7_5;
    test_cis_cfg.hdt_mic_length = GAP_MIC_LEN_64BITS;
    test_cis_cfg.hdt_pkt_fmt = 0x00;
    test_cis_cfg.hdt_pld_window_size_c2p = 0x01;
    test_cis_cfg.hdt_pld_window_size_p2c = 0x01;
    memset(test_cis_cfg.bands, 0, BAP_BANDS_REQ_LEN);
#endif

    bap_set_cig_parameters(cis_event_callback,
                           (const bap_cig_param_t *)&test_cig,
                           (const bap_cis_param_t *)&test_cis, 1, true);
}

static void ull_cis_start_connect(bt_bdaddr_t addr)
{
    gap_init_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_INIT_FILTER_POLICY_NO_FILTER_NO_DECISIONS;
    params.peer_type = BT_ADDR_TYPE_PUBLIC;
    params.initiating_phys = GAP_PHY_BIT_LE_2M;
    params.peer_addr = addr;

    gap_start_initiating(&params, ull_cis_scan_callback);
}

/*
 * Common ACL-disconnected handling shared by the scan and adv callbacks.
 * Resets connection state and, if the disconnect was not locally initiated,
 * tears down and re-opens the CIS transport for automatic reconnection.
 */
static void ull_cis_on_acl_disconnected(uint16_t error_code)
{
    ull_cis_env.acl_handle = HCI_INVALID_CONN_HANDLE;
    ull_cis_env.cis_handle = HCI_INVALID_CONN_HANDLE;
    ull_cis_env.cig_created = false;
    ull_cis_env.cis_established = false;

    if (error_code != BT_LL_ERR_CON_TERM_BY_LOCAL_HOST)
    {
        TRACE(0, "[%s] peripheral ACL disconnected, reopen", __func__);
        ull_cis_close();
        ull_cis_open(ull_cis_env.role, NULL);
    }
}

static int ull_cis_scan_callback(uintptr_t connhdl, gap_init_event_t event,
                                 gap_init_callback_param_t param)
{
#if ULL_CIS_DEBUG
    TRACE(0, "hdl %x event: %d", connhdl, event);
#endif

    if (event == GAP_INIT_EVENT_SCAN_ADV_REPORT)
    {
        const gap_adv_report_t *adv_report = param.init_adv_report;
        if (adv_report->data_length)
        {
#if ULL_CIS_DEBUG
            TRACE(1, "adv_report->data_length: %d", adv_report->data_length);
            DUMP8("%02x ", adv_report->data, adv_report->data_length);
#endif

            BLE_ADV_DATA_T *particle;
            for (uint32_t offset = 0; offset + ADV_PARTICLE_HEADER_LEN <= adv_report->data_length;)
            {
                particle = (BLE_ADV_DATA_T *)(adv_report->data + offset);

                if (particle->length == 0)
                    break;

                uint16_t servicesUuid = ULL_CIS_SERVICE_UUID;
                if ((BLE_ADV_TYPE_SERVICE_16_BIT_DATA == particle->type) &&
                        (particle->length >= sizeof(servicesUuid)) &&
                        (!memcmp(particle->value, (void *)&servicesUuid, sizeof(servicesUuid))))
                {
                    TRACE(0, "found target device!");
                    ull_cis_env.scan_target_found = true;
                    gap_disable_scanning();
                    ull_cis_start_connect(adv_report->peer_addr);
                    break;
                }
                offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
            }
        }
    }
    else if (event == GAP_INIT_EVENT_SCAN_STOPPED)
    {
        /*
         * Scan stopped. If the target PERIPHERAL was found, this stop was
         * triggered by us on purpose (we proceed to connect), so ignore it.
         * Otherwise the scan window expired without finding the PERIPHERAL,
         * i.e. a scan timeout. Tear down so the user can restart via UART.
         */
        if (!ull_cis_env.scan_target_found &&
            param.init_scan_stopped->error_code == BT_STS_SCAN_TIMER_TIMEOUT)
        {
            TRACE(0, "[%s] scan timeout, no PERIPHERAL found, closing. 0x%04x",
                __func__, param.init_scan_stopped->error_code);
            ull_cis_close();
        }
        else
        {
            TRACE(0, "[%s] scan stopped", __func__);
        }
    }
    else if (event == GAP_CONN_EVENT_OPENED)
    {
        ull_cis_env.acl_handle = connhdl;
    }
    else if (event == GAP_CONN_EVENT_CLOSED)
    {
        ull_cis_on_acl_disconnected(param.conn_closed->error_code);
    }
    else if (event == GAP_CONN_EVENT_REMOTE_FEATURES)
    {
        gap_le_remote_features_t *feats = param.le_remote_features;
        TRACE(0, "remote features connhdl %04x feat0 %08x feat1 %08x",
                    feats->connhdl,
                    feats->feat_page_0->le_features[0],
                    feats->feat_page_0->le_features[1]);

        if (feats->feat_page_all_received)
        {
            ull_cis_set_cig_parameters();
        }
    }

    return 0;
}

static void ull_cis_start_scan(void)
{
    gap_scan_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED;
    params.active_scan = false;
    params.filter_duplicated = true;
    params.slow_scan = false;
    params.continue_scanning = false;
    params.has_custom_scan_timing = false;
    params.dont_auto_start = false;
    params.duration_10ms = 10000;

    ull_cis_env.scan_target_found = false;
    gap_start_scanning(&params, (gap_scan_callback_t)ull_cis_scan_callback);
}

static int ull_cis_adv_callback(uintptr_t connhdl, gap_init_event_t event,
                                gap_init_callback_param_t param)
{
#if ULL_CIS_DEBUG
    TRACE(0, "hdl %x event: %d", connhdl, event);
#endif

    if (event == GAP_CONN_EVENT_OPENED)
    {
        gap_disable_advertising(ull_cis_env.adv_handle, true, GAP_ADV_DISABLE_BY_APP_BLE);
        ull_cis_env.adv_handle = GAP_INVALID_ADV_HANDLE;

        ull_cis_env.acl_handle = connhdl;
        bap_register_cis_callback(ull_cis_env.acl_handle, cis_event_callback);
    }
    else if (event == GAP_CONN_EVENT_CLOSED)
    {
        ull_cis_on_acl_disconnected(param.conn_closed->error_code);
    }
    else if (event == GAP_ADV_EVENT_STOPPED)
    {
        TRACE(0, "[%s] adv stopped, adv_handle %d", __func__, ull_cis_env.adv_handle);
    }
    return 0;
}

static void ull_cis_start_adv(void)
{
    uint8_t adv_data[64] = {0};
    uint8_t adv_data_len = ull_trans_build_adv_data(adv_data, sizeof(adv_data), ULL_CIS_SERVICE_UUID);

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = false;
    adv.connectable = true;
    adv.scannable = true;
    adv.use_legacy_pdu = true;
    adv.include_tx_power_data = false;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = true;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;

    ull_cis_env.adv_handle = gap_create_advertising_set(&adv,
                        (gap_adv_callback_t)ull_cis_adv_callback);
    gap_set_adv_data(ull_cis_env.adv_handle, adv_data, adv_data_len);
    gap_enable_advertising(ull_cis_env.adv_handle, 0, 0);
}


void ull_cis_open(enum ULL_CIS_ROLE_T role, const ull_trans_cis_cfg_t *cfg)
{
    if (ull_cis_env.opened)
    {
        TRACE(1, "[%s] already opened, close first", __func__);
        return;
    }

    if (role != ULL_CIS_CENTRAL && role != ULL_CIS_PERIPHERAL)
    {
        TRACE(1, "[%s] invalid role %d, abort", __func__, role);
        return;
    }

    app_sysfreq_req(APP_SYSFREQ_USER_ULL_TRANS, APP_SYSFREQ_208M);
    bta_bt_write_sleep_enable(BTA_BT_SLEEP_ULL_TRANS, 0);

    /*
     * Reset the linear syspool before any allocation. The syspool is a bump
     * (only-grows) allocator with no per-block free, so every ull_cis_open()
     * would otherwise leak its buffers and eventually exhaust the pool after
     * repeated open/close cycles. syspool_init() resets the whole pool
     * (syspool_used=0), reclaiming all prior ULL CIS allocations at once.
     */
    syspool_init();

    if (ull_cis_env.cig_id != BAP_INVALID_CIG_ID)
    {
        TRACE(1, "[%s] stale cig_id %d found, removing", __func__, ull_cis_env.cig_id);
        bap_remove_cig(ull_cis_env.cig_id);
        ull_cis_env.cig_id = BAP_INVALID_CIG_ID;
    }

    ull_cis_env.opened = true;
    ull_cis_env.role = role;
    ull_cis_env.cig_created = false;
    ull_cis_env.cig_id = BAP_INVALID_CIG_ID;
    ull_cis_env.cis_established = false;
    ull_cis_env.cis_handle = HCI_INVALID_CONN_HANDLE;
    ull_cis_env.acl_handle = HCI_INVALID_CONN_HANDLE;
    ull_cis_env.adv_handle = GAP_INVALID_ADV_HANDLE;
    ull_cis_env.dac_stream_started = false;
    ull_cis_env.i2s_stream_started = false;
    ull_cis_env.input_data_cache = NULL;
#if LC3_CODEC_ENABLED
    ull_cis_env.codec_enc = NULL;
    ull_cis_env.codec_dec = NULL;
    ull_cis_env.codec_enc_buf = NULL;
    ull_cis_env.codec_dec_buf = NULL;
#endif

    /*
     * Cache configuration for later use in ull_cis_set_cig_parameters().
     * When cfg is NULL (the re-open paths inside this module pass NULL),
     * keep the previously cached config so that custom sdu_interval /
     * max_sdu_size values survive a close/re-open cycle instead of being
     * silently reset to defaults. On the very first open the static env is
     * already zero-initialized, so keeping the cached value is equivalent to
     * memset(0) and still yields defaults in ull_cis_set_cig_parameters().
     */
    if (cfg) {
        memcpy(&ull_cis_env.cfg, cfg, sizeof(ull_trans_cis_cfg_t));
    }

    TRACE(5, "[%s] role %d", __func__, role);

    uint8_t *heapBuf = NULL;
    syspool_get_buff(&heapBuf, HEAP_SIZE);
    ASSERT(heapBuf != NULL,
        "[%s] heapBuf alloc failed, size=%u", __func__, HEAP_SIZE);
    gaf_stream_heap_init(heapBuf, HEAP_SIZE);

    ull_trans_list_init(&ull_cis_env.play_pcm_list);
    ull_trans_list_init(&ull_cis_env.play_lc3_list);


    /*
     * Clear the whole PID state up front so both roles start from a clean
     * slate, mirroring the BIS module.
     */
    memset(pid_env, 0, sizeof(pid_env));
    ull_cis_pid_init(DAC_STREAM);

#if LC3_CODEC_ENABLED
    /* Create LC3 codec instance: encoder and decoder for central, decoder for peripheral. */

    if (role == ULL_CIS_CENTRAL)
    {
        ull_codec_param_t codec_param = {0};
        codec_param.bits_depth        = BIT_DEPTH;
        codec_param.channel           = I2S_CHN_NUM;
        codec_param.sample_rate       = SAMPLE_RATE;
        codec_param.frame_duration_ms = FRAME_MS;
        codec_param.frame_size        = ULL_CIS_LC3_FRAME_SIZE*I2S_CHN_NUM;
        codec_param.pcm_interlaced    = true;
        ull_cis_env.codec_enc = ull_codec_create(ULL_CODEC_ENCODER, &codec_param);
        ASSERT(ull_cis_env.codec_enc, "[%s] codec create failed", __func__);
        syspool_get_buff(&ull_cis_env.codec_enc_buf, ULL_CIS_LC3_FRAME_SIZE*I2S_CHN_NUM);
        ASSERT(ull_cis_env.codec_enc_buf, "[%s] codec_enc_buf alloc failed", __func__);
    }

    ull_codec_param_t codec_param = {0};
    codec_param.bits_depth        = BIT_DEPTH;
    codec_param.channel           = DAC_CHN_NUM;
    codec_param.sample_rate       = SAMPLE_RATE;
    codec_param.frame_duration_ms = FRAME_MS;
    codec_param.frame_size        = ULL_CIS_LC3_FRAME_SIZE*DAC_CHN_NUM;
    codec_param.pcm_interlaced    = true;
    ull_cis_env.codec_dec = ull_codec_create(ULL_CODEC_DECODER, &codec_param);
    ASSERT(ull_cis_env.codec_dec, "[%s] codec create failed", __func__);
    syspool_get_buff(&ull_cis_env.codec_dec_buf, FRAME_LEN);
    ASSERT(ull_cis_env.codec_dec_buf, "[%s] codec_dec_buf alloc failed", __func__);
#endif

    if (role == ULL_CIS_CENTRAL)
    {
        ull_cis_start_scan();
        ull_cis_pid_init(I2S_STREAM);
#if PCM_RESAMPLE_ENABLED
        ull_cis_pid_init(INPUT_PCM_STREAM);
        ull_trans_pcm_resample_open(0, SAMPLE_RATE, SAMPLE_RATE, I2S_CHN_NUM, BIT_DEPTH, FRAME_LEN);
#endif
    }
    else if (role == ULL_CIS_PERIPHERAL)
    {
        ull_cis_start_adv();
    }
}

void ull_cis_close(void)
{
    if (!ull_cis_env.opened)
    {
        return;
    }

    if (ull_cis_env.dac_stream_started)
    {
        dac_stream_stop();
        ull_cis_env.dac_stream_started = false;
    }

    /*
     * Disconnect ACL connection; this also triggers CIS/CIG teardown via
     * callbacks.
     */
    if (ull_cis_env.acl_handle != HCI_INVALID_CONN_HANDLE)
    {
        gap_terminate_connection(ull_cis_env.acl_handle, HCI_ERR_CONN_TERM_USER_REQ);
        ull_cis_env.acl_handle = HCI_INVALID_CONN_HANDLE;
    }

    ull_cis_env.cis_handle = HCI_INVALID_CONN_HANDLE;
    ull_cis_env.cig_created = false;
    ull_cis_env.cis_established = false;

    if (ull_cis_env.role == ULL_CIS_CENTRAL)
    {
        gap_disable_scanning();

        if (ull_cis_env.i2s_stream_started)
        {
            i2s_stream_stop();
            ull_cis_env.i2s_stream_started = false;
        }
#if PCM_RESAMPLE_ENABLED
        ull_trans_pcm_resample_close(0);
#endif
    }
    else if (ull_cis_env.role == ULL_CIS_PERIPHERAL)
    {
        if (ull_cis_env.adv_handle != GAP_INVALID_ADV_HANDLE)
        {
            gap_disable_advertising(ull_cis_env.adv_handle, true, GAP_ADV_DISABLE_BY_APP_BLE);
            ull_cis_env.adv_handle = GAP_INVALID_ADV_HANDLE;
        }
    }

    bta_bt_write_sleep_enable(BTA_BT_SLEEP_ULL_TRANS, 1);

    app_sysfreq_req(APP_SYSFREQ_USER_ULL_TRANS, APP_SYSFREQ_32K);

    ull_cis_env.opened = false;

#if LC3_CODEC_ENABLED
    if (ull_cis_env.codec_enc)
    {
        ull_codec_delete(ull_cis_env.codec_enc);
        ull_cis_env.codec_enc = NULL;
        ull_cis_env.codec_enc_buf = NULL;
    }
    if (ull_cis_env.codec_dec)
    {
        ull_codec_delete(ull_cis_env.codec_dec);
        ull_cis_env.codec_dec = NULL;
        ull_cis_env.codec_dec_buf = NULL;
    }
#endif

    /*
     * Reset runtime state so a subsequent ull_cis_open() starts clean.
     * Ownership note: all buffers (pcm_buf, input_data_cache, dac_playback_buf,
     * i2s_capture_buf) are allocated from the linear syspool bump allocator.
     * syspool_init() in ull_cis_open() resets the whole pool, reclaiming every
     * prior allocation at once, so individual buffers are not freed here.
     */
    ull_cis_env.input_data_cache = NULL;
    memset(pid_env, 0, sizeof(pid_env));

    ull_trans_list_deinit(&ull_cis_env.play_pcm_list);
    ull_trans_list_deinit(&ull_cis_env.play_lc3_list);

    gaf_stream_heap_deinit();

    TRACE(0, "[%s] closed", __func__);
}

#endif /* ULL_CIS_SUPPORT */
