/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
// Standard C Included Files
#include "cmsis.h"
#include "plat_types.h"
#include <string.h>
#include "heap_api.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "a2dp_decoder_internal.h"
#include "app_bt_stream.h"
#include "app_tws_ibrt_audio_analysis.h"
#if defined(A2DP_LHDC_PLC_ENABLED)
#include "sbcplc.h"
static float *cos_buf = NULL;
#define LHDC_SMOOTH_FRAME 1
static struct PLC_State * lhdc_plc_state0;
static struct PLC_State * lhdc_plc_state1;
#endif
typedef struct
{
    A2DP_COMMON_MEDIA_FRAME_HEADER_T header;
} a2dp_audio_lhdc_decoder_frame_t;

//LHDC V4 Ext function
#define LHDC_EXT_FLAGS_LLAC   0x04
#define LHDC_EXT_FLAGS_V4     0x40

#define LHDC_EXT_FLAGS_JAS    0x01
#define LHDC_EXT_FLAGS_AR     0x02
#define LHDC_EXT_FLAGS_MQA    0x08
#define LHDC_EXT_FLAGS_MBR    0x10
#define LHDC_EXT_FLAGS_LARC   0x20
extern "C" bool a2dp_lhdc_get_ext_flags(uint32_t flags);

#ifdef A2DP_DECODER_CROSS_CORE
#define LHDC_MTU_LIMITER (210)
#else
#define LHDC_MTU_LIMITER (100)
#endif
//#define BES_MEASURE_DECODE_TIME

#if defined(A2DP_LHDC_V3)
#ifndef A2DP_DECODER_CROSS_CORE
#define A2DP_LHDC_OUTPUT_FRAME_SAMPLES (lhdcGetSampleSize())
#else
#define A2DP_LHDC_OUTPUT_FRAME_SAMPLES (lhdcGetSampleSize_mcu())
#endif//A2DP_DECODER_CROSS_CORE
#else
#define A2DP_LHDC_OUTPUT_FRAME_SAMPLES (512)
#endif

#define A2DP_LHDC_DEFAULT_LATENCY (1)
#if defined(A2DP_LHDC_V3)
#define PACKET_BUFFER_LENGTH             (2 * 1024)
#else
#define PACKET_BUFFER_LENGTH             (4 * 1024)
#endif

#define LHDC_READBUF_SIZE (512)

#define A2DP_LHDC_HDR_F_MSK 0x80
#define A2DP_LHDC_HDR_S_MSK 0x40
#define A2DP_LHDC_HDR_L_MSK 0x20
#define A2DP_LHDC_HDR_FLAG_MSK (A2DP_LHDC_HDR_F_MSK | A2DP_LHDC_HDR_S_MSK | A2DP_LHDC_HDR_L_MSK)

#define A2DP_LHDC_HDR_LATENCY_LOW   0x00
#define A2DP_LHDC_HDR_LATENCY_MID   0x01
#define A2DP_LHDC_HDR_LATENCY_HIGH  0x02
#define A2DP_LHDC_HDR_LATENCY_MASK  (A2DP_LHDC_HDR_LATENCY_MID | A2DP_LHDC_HDR_LATENCY_HIGH)

#if defined(A2DP_LHDC_V3)
#define A2DP_LHDC_HDR_FRAME_NO_MASK 0xfc
#else
#define A2DP_LHDC_HDR_FRAME_NO_MASK 0x1c
#endif

#define A2DP_LHDC_GET_BYTES_PER_SAMPLE()  ((g_sv_bits_per_sample != 16 ? 4 : 2) * g_sv_channel_number)

typedef enum
{
    ASM_PKT_WAT_STR,
    ASM_PKT_WAT_LST,
} ASM_PKT_STATUS;

typedef enum
{
    VERSION_2 = 200,
    VERSION_3 = 300,
    VERSION_4 = 400,
    VERSION_LLAC = 500    //LLAC
} lhdc_ver_t;

typedef enum {
    LHDC_OUTPUT_STEREO = 0,
    LHDC_OUTPUT_LEFT_CAHNNEL,
    LHDC_OUTPUT_RIGHT_CAHNNEL,
} lhdc_channel_t;

/**
 * get lhdc frame header
 */

/**
    LHDC frame
*/
typedef struct _lhdc_frame_Info
{
    uint32_t frame_len;
    uint32_t isSplit;
    uint32_t isLeft;

} lhdc_frame_Info_t;

#ifdef A2DP_CP_ACCEL
struct A2DP_CP_LHDC_IN_FRM_INFO_T
{
    uint16_t sequenceNumber;
    uint32_t timestamp;
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
};

struct A2DP_CP_LHDC_OUT_FRM_INFO_T
{
    struct A2DP_CP_LHDC_IN_FRM_INFO_T in_info;
    uint16_t frame_samples;
    uint16_t decoded_frames;
    uint16_t frame_idx;
    uint16_t pcm_len;
};
#endif

extern "C"
{
    typedef struct bes_bt_local_info_t
    {
        uint8_t bt_addr[BTIF_BD_ADDR_SIZE];
        const char *bt_name;
        uint8_t bt_len;
        uint8_t ble_addr[BTIF_BD_ADDR_SIZE];
        const char *ble_name;
        uint8_t ble_len;
    } bes_bt_local_info;

    typedef void (*print_log_fp)(char*  msg);
    typedef int (*LHDC_GET_BT_INFO)(bes_bt_local_info *bt_info);
#ifndef A2DP_DECODER_CROSS_CORE
    void lhdcInit(uint32_t bitPerSample, uint32_t sampleRate, uint32_t scaleTo16Bits, lhdc_ver_t version);
    //void lhdcInit(uint32_t bitPerSample, uint32_t sampleRate, uint32_t scaleTo16Bits);
#if defined(A2DP_LHDC_V3)
    uint32_t lhdcPutData(uint8_t *pIn, uint32_t len);
#else
    int32_t lhdcPutFrame(uint8_t *pIn, int32_t len);
#endif
    uint32_t lhdcDecodeProcess(uint8_t * pOutBuf, uint8_t * pInput, uint32_t len);
    void lhdcDestroy();
    const char *getVersionCode();
    bool larcIsEnabled();

    void lhdc_register_log_cb(print_log_fp cb);
    uint32_t lhdcGetSampleSize( void);
    bool lhdcFetchFrameInfo(uint8_t * frameData, lhdc_frame_Info_t * frameInfo);
    uint32_t lhdcChannelSelsect(lhdc_channel_t channel_type);
#else
    void lhdcInit_mcu(uint32_t bitPerSample, uint32_t sampleRate, uint32_t scaleTo16Bits, lhdc_ver_t version);
    const char *getVersionCode();
    uint32_t lhdcGetSampleSize_mcu( void);
    bool lhdcFetchFrameInfo_mcu(uint8_t * frameData, lhdc_frame_Info_t * frameInfo);
    bool lhdcSetLicenseKeyTable(uint8_t *licTable, LHDC_GET_BT_INFO pFunc);
#endif
}


static A2DP_AUDIO_CONTEXT_T *a2dp_audio_context_p = NULL;
static A2DP_AUDIO_DECODER_LASTFRAME_INFO_T a2dp_audio_lhdc_lastframe_info;
static A2DP_AUDIO_OUTPUT_CONFIG_T a2dp_audio_lhdc_output_config;
static uint16_t lhdc_mtu_limiter = LHDC_MTU_LIMITER;

static uint8_t serial_no;
#ifndef A2DP_DECODER_CROSS_CORE
static uint8_t g_sv_channel_number;
static uint32_t g_sv_sample_rate;
static uint32_t g_sv_bits_per_sample;
static uint8_t packet_buffer[PACKET_BUFFER_LENGTH];
#endif

#if defined(A2DP_LHDC_V3)
static uint32_t lhdc_total_frame_nb = 0;
#else
static ASM_PKT_STATUS asm_pkt_st;
static uint32_t packet_buf_len = 0;
static bool is_synced;
static uint32_t total_frame_nb = 0;
#endif


static btif_media_header_t lhdc_decoder_last_valid_frame = {0,};
static bool lhdc_decoder_last_valid_frame_ready = false;

extern const char testkey_bin[];
extern int bes_bt_local_info_get(bes_bt_local_info *local_info);

//Local API declare
//void sav_lhdc_log_bytes_len(uint32_t bytes_len);
int a2dp_audio_lhdc_channel_select(A2DP_AUDIO_CHANNEL_SELECT_E chnl_sel);

#define STATISTICS_UPDATE_INTERVAL   1000 // in ms
#define INTERVAL_TIMEBASE            1000 //in ms
typedef struct
{
    uint32_t sum_bytes;
    float last_times;        //in ms
    float last_avg_val;
    int32_t update_interval;    //in ms
} LHDC_TRACFIC_STATISTICS;

LHDC_TRACFIC_STATISTICS statistic = {0, 0, 0, STATISTICS_UPDATE_INTERVAL};

//static void print_log_cb(char*  msg){
//    TRACE_A2DP_DECODER_I("%s", msg);
//}

#if 0
void sav_lhdcv5_log_bytes_len(uint32_t bytes_len)
{
    uint32_t ticks = hal_fast_sys_timer_get();
    float time_current = ((float) FAST_TICKS_TO_US(ticks)) / 1000;
    float time_diff = time_current - statistic.last_times;
    statistic.sum_bytes += bytes_len;
    if (time_diff >= statistic.update_interval)
    {

        statistic.last_avg_val = ((float)(statistic.sum_bytes * 8) / 1000) / (time_diff / INTERVAL_TIMEBASE);
        TRACE_A2DP_DECODER_I("Avarage rate about %d kbps", (int)statistic.last_avg_val);

        statistic.sum_bytes = 0;
        statistic.last_times = time_current;
    }
}
#endif
static void *a2dp_audio_lhdc_frame_malloc(uint32_t packet_len)
{
    a2dp_audio_lhdc_decoder_frame_t *decoder_frame_p = NULL;
    uint8_t *buffer = NULL;

    buffer = (uint8_t *)a2dp_audio_heap_malloc(packet_len);
    decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_heap_malloc(sizeof(a2dp_audio_lhdc_decoder_frame_t));
    decoder_frame_p->header.ptrData = buffer;
    decoder_frame_p->header.dataLen = packet_len;
    return (void *)decoder_frame_p;
}
#if defined(A2DP_LHDC_V3)
static void reset_lhdc_assmeble_packet(void){

}
#else
static void reset_lhdc_assmeble_packet(void)
{
    is_synced = false;
    asm_pkt_st = ASM_PKT_WAT_STR;
    packet_buf_len = 0;
}
#endif
#ifndef A2DP_DECODER_CROSS_CORE
static void initial_lhdc_assemble_packet(bool splitFlg)
{
    memset(packet_buffer, 0, PACKET_BUFFER_LENGTH);
    reset_lhdc_assmeble_packet();
    serial_no = 0xff;
}
#endif
/**
 * A2DP packet
 */
#if defined(A2DP_LHDC_V3)
int assemble_lhdc_packet(uint8_t *input, uint32_t input_len, uint8_t **pLout, uint32_t *pLlen)
{
    uint8_t hdr = 0, seqno = 0xff;
    int ret = -1;
    uint32_t status = 0;

    hdr = (*input);
    input++;
    seqno = (*input);
    input++;
    input_len -= 2;

    //Check latency and update value when changed.
    status = hdr & A2DP_LHDC_HDR_LATENCY_MASK;

    //Get number of frame in packet.
    status = (hdr & A2DP_LHDC_HDR_FRAME_NO_MASK) >> 2;
    if (status <= 0)
    {
        TRACE_A2DP_DECODER_I("No any frame in packet.");
        return 0;
    }
    lhdc_total_frame_nb = status;
    if (seqno != serial_no)
    {
        TRACE_A2DP_DECODER_I("Packet lost! now(%d), expect(%d)", seqno, serial_no);
    }
    serial_no = seqno + 1;

    //sav_lhdc_log_bytes_len(input_len);

    if (pLlen && pLout)
    {
        *pLlen = input_len;
        *pLout = input;
    }
    ret = lhdc_total_frame_nb;

    return ret;
}
#else
int assemble_lhdc_packet(uint8_t *input, uint32_t input_len, uint8_t **pLout, uint32_t *pLlen)
{
    uint8_t hdr = 0, seqno = 0xff;
    int ret = -1;
    //uint32_t status = 0;

    hdr = (*input);
    input++;
    seqno = (*input);
    input++;
    input_len -= 2;

    if (is_synced)
    {
        if (seqno != serial_no)
        {
            reset_lhdc_assmeble_packet();
            if ((hdr & A2DP_LHDC_HDR_FLAG_MSK) == 0 ||
                (hdr & A2DP_LHDC_HDR_S_MSK) != 0)
            {
                goto lhdc_start;
            }
            else
                TRACE_A2DP_DECODER_I("drop packet No. %u", seqno);
            return 0;
        }
        serial_no = seqno + 1;
    }

lhdc_start:
    switch (asm_pkt_st)
    {
    case ASM_PKT_WAT_STR:
    {
        if ((hdr & A2DP_LHDC_HDR_FLAG_MSK) == 0)
        {
            memcpy(&packet_buffer[0], input, input_len);
            if (pLlen && pLout)
            {
                *pLlen = input_len;
                *pLout = packet_buffer;
            }
            //TRACE_A2DP_DECODER_I("Single payload size = %d", *pLlen);
            asm_pkt_st = ASM_PKT_WAT_STR;
            packet_buf_len = 0; //= packet_buf_left_len = packet_buf_right_len = 0;
            lhdc_total_frame_nb = (hdr & A2DP_LHDC_HDR_FRAME_NO_MASK) >> 2;
            ;
            //TRACE_A2DP_DECODER_I("Single packet. total %d frames", lhdc_total_frame_nb);
            ret = lhdc_total_frame_nb;
        }
        else if (hdr & A2DP_LHDC_HDR_S_MSK)
        {
            ret = 0;
            if (packet_buf_len + input_len >= PACKET_BUFFER_LENGTH)
            {
                packet_buf_len = 0;
                asm_pkt_st = ASM_PKT_WAT_STR;
                TRACE_A2DP_DECODER_I("ASM_PKT_WAT_STR:Frame buffer overflow!(%d)", packet_buf_len);
                break;
            }
            memcpy(&packet_buffer, input, input_len);
            packet_buf_len = input_len;
            asm_pkt_st = ASM_PKT_WAT_LST;
            lhdc_total_frame_nb = (hdr & A2DP_LHDC_HDR_FRAME_NO_MASK) >> 2;
            //TRACE_A2DP_DECODER_I("start of multi packet.");
        }
        else
            ret = -1;

        if (ret >= 0)
        {
            if (!is_synced)
            {
                is_synced = true;
                serial_no = seqno + 1;
            }
        }
        break;
    }
    case ASM_PKT_WAT_LST:
    {
        if (packet_buf_len + input_len >= PACKET_BUFFER_LENGTH)
        {
            packet_buf_len = 0;
            asm_pkt_st = ASM_PKT_WAT_STR;
            TRACE_A2DP_DECODER_I("ASM_PKT_WAT_LST:Frame buffer overflow(%d)", packet_buf_len);
            break;
        }
        memcpy(&packet_buffer[packet_buf_len], input, input_len);
        //TRACE_A2DP_DECODER_I("multi:payload size = %d", input_len);
        packet_buf_len += input_len;
        ret = 0;

        if (hdr & A2DP_LHDC_HDR_L_MSK)
        {

            if (pLlen && pLout)
            {
                *pLlen = packet_buf_len;
                *pLout = packet_buffer;
            }
            //TRACE_A2DP_DECODER_I("end of multi packet. total %d frames.", lhdc_total_frame_nb);
            packet_buf_len = 0; //packet_buf_left_len = packet_buf_right_len = 0;
            ret = lhdc_total_frame_nb;
            asm_pkt_st = ASM_PKT_WAT_STR;
        }
        break;
    }
    default:
        ret = 0;
        break;
    }
    return ret;
}
#endif


#ifdef A2DP_CP_ACCEL

extern "C" uint32_t get_in_cp_frame_cnt(void);
extern "C" unsigned int set_cp_reset_flag(uint8_t evt);
extern uint32_t app_bt_stream_get_dma_buffer_samples(void);

int a2dp_cp_lhdc_cp_decode(void);

TEXT_LHDC_LOC
static int a2dp_cp_lhdc_after_cache_underflow(void)
{
    TRACE(1,"%s", __func__);
    return 0;
}

//uint32_t demoTimer = 0;
static int a2dp_cp_lhdc_mcu_decode(uint8_t *buffer, uint32_t buffer_bytes)
{
    a2dp_audio_lhdc_decoder_frame_t *lhdc_decoder_frame_p = NULL;
    audio_node_t *node = NULL;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int ret, dec_ret;
    struct A2DP_CP_LHDC_IN_FRM_INFO_T in_info;
    struct A2DP_CP_LHDC_OUT_FRM_INFO_T *p_out_info = NULL;
    uint8_t *out = NULL;
    uint32_t out_len;
    uint32_t out_frame_len;
    uint32_t cp_buffer_frames_max = 0;

    cp_buffer_frames_max = app_bt_stream_get_dma_buffer_samples() / 2;

    if (cp_buffer_frames_max % (a2dp_audio_lhdc_lastframe_info.frame_samples))
    {
        cp_buffer_frames_max = cp_buffer_frames_max / (a2dp_audio_lhdc_lastframe_info.frame_samples) + 1;
    }else{
        cp_buffer_frames_max = cp_buffer_frames_max / (a2dp_audio_lhdc_lastframe_info.frame_samples);
    }

    out_frame_len = sizeof(*p_out_info) + buffer_bytes;

    ret = a2dp_cp_decoder_init(out_frame_len, cp_buffer_frames_max * 8);
    if (ret)
    {
        TRACE_A2DP_DECODER_I("%s: a2dp_cp_decoder_init() failed: ret=%d", __func__, ret);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }

    int8_t refill_subframes = app_tws_ibrt_audio_analysis_get_refill_frames();
    if(refill_subframes < 0){
        // leave at leaset one entry in the audio list
        uint8_t delayCount = 0;
        while (1)
        {
            if (a2dp_audio_list_length(list)>1)
            {
                a2dp_audio_list_remove(list, a2dp_audio_list_node(a2dp_audio_list_begin(list)));
                refill_subframes = app_tws_ibrt_audio_analysis_update_refill_frames(1);
                if (refill_subframes >=0)
                {
                    break;
                }
            }
            else if (delayCount<3)
            {
                delayCount++;
                osDelay(2);
            }
            else
            {
                break;
            }
        }
    }
    else if(refill_subframes > 0){
        if (((node = a2dp_audio_list_begin(list)) != NULL)) {
            lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
            if(lhdc_decoder_frame_p){
                in_info.sequenceNumber = lhdc_decoder_frame_p->header.sequenceNumber;
                in_info.timestamp = UINT32_MAX;
                in_info.curSubSequenceNumber = lhdc_decoder_frame_p->header.curSubSequenceNumber;
                in_info.totalSubSequenceNumber = lhdc_decoder_frame_p->header.totalSubSequenceNumber;

                TRACE(0, "seq %d current seq %d seq cnt %d", in_info.sequenceNumber,
                        in_info.curSubSequenceNumber, in_info.totalSubSequenceNumber);

                while (1)
                {
                    if (in_info.curSubSequenceNumber > 0)
                    {
                        in_info.curSubSequenceNumber--;
                    }
                    else
                    {
                        if (in_info.sequenceNumber > 0)
                        {
                            in_info.sequenceNumber--;
                        }
                        else
                        {
                            in_info.sequenceNumber = 0xFFFF;
                        }

                        in_info.curSubSequenceNumber = in_info.totalSubSequenceNumber-1;
                    }

                    ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), lhdc_decoder_frame_p->header.ptrData, lhdc_decoder_frame_p->header.dataLen);
                    if (ret) {
                        TRACE_A2DP_DECODER_D("[MCU][LHDC] piff !!!!!!ret: %d ", ret);
                        break;
                    }

                    refill_subframes = app_tws_ibrt_audio_analysis_update_refill_frames(-1);
                    if (refill_subframes <= 0)
                    {
                        break;
                    }
                }
            }
        }
    }

    while ((node = a2dp_audio_list_begin(list)) != NULL)
    {
        lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
        in_info.sequenceNumber = lhdc_decoder_frame_p->header.sequenceNumber;
        in_info.timestamp = lhdc_decoder_frame_p->header.timestamp;
        in_info.curSubSequenceNumber = lhdc_decoder_frame_p->header.curSubSequenceNumber;
        in_info.totalSubSequenceNumber = lhdc_decoder_frame_p->header.totalSubSequenceNumber;

        ret = a2dp_cp_put_in_frame(&in_info, sizeof(in_info), lhdc_decoder_frame_p->header.ptrData, lhdc_decoder_frame_p->header.dataLen);
        if (ret)
        {
            //TRACE_A2DP_DECODER_I("%s  piff  !!!!!!ret: %d ",__func__, ret);
            break;
        }

        a2dp_audio_list_remove(list, lhdc_decoder_frame_p);
        node = a2dp_audio_list_begin(list);
    }

    ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);

    if (ret)
    {
        if (!get_in_cp_frame_cnt()){
            TRACE_A2DP_DECODER_I("[MCU][LHDC] cp cache underflow list:%d in_cp:%d",a2dp_audio_list_length(list), get_in_cp_frame_cnt());
            return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
        }
        if (!a2dp_audio_sysfreq_boost_running()){
            a2dp_audio_sysfreq_boost_start(1);
        }

        uint8_t delayCount = 0;
        do
        {
            osDelay(2);
            ret = a2dp_cp_get_full_out_frame((void **)&out, &out_len);
            if (ret) {
                if (delayCount >= 3)
                {
                    TRACE(2,"aud_list_len:%d. cp_get_in_frame:%d", a2dp_audio_list_length(list), get_in_cp_frame_cnt());
                    a2dp_cp_lhdc_after_cache_underflow();
                    return A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
                }
            }
            else
            {
                break;
            }

            delayCount++;
        } while (1);
    }


    if (out_len == 0)
    {
        memset(buffer, 0, buffer_bytes);
        a2dp_cp_consume_full_out_frame();
        TRACE_A2DP_DECODER_I("%s  olz!!!%d ", __func__, __LINE__);
        return A2DP_DECODER_NO_ERROR;
    }
    if (out_len != out_frame_len)
    {
        TRACE_A2DP_DECODER_I("%s: Bad out len %u (should be %u)", __func__, out_len, out_frame_len);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
    p_out_info = (struct A2DP_CP_LHDC_OUT_FRM_INFO_T *)out;
    if (p_out_info->pcm_len)
    {
        a2dp_audio_lhdc_lastframe_info.sequenceNumber = p_out_info->in_info.sequenceNumber;
        a2dp_audio_lhdc_lastframe_info.timestamp = p_out_info->in_info.timestamp;
        a2dp_audio_lhdc_lastframe_info.curSubSequenceNumber = p_out_info->in_info.curSubSequenceNumber;
        a2dp_audio_lhdc_lastframe_info.totalSubSequenceNumber = p_out_info->in_info.totalSubSequenceNumber;
        a2dp_audio_lhdc_lastframe_info.frame_samples = p_out_info->frame_samples;
        a2dp_audio_lhdc_lastframe_info.decoded_frames += p_out_info->decoded_frames;
        a2dp_audio_lhdc_lastframe_info.undecode_frames =
            a2dp_audio_list_length(list) + a2dp_cp_get_in_frame_cnt_by_index(p_out_info->frame_idx) - 1;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_lhdc_lastframe_info);

        // TRACE_A2DP_DECODER_I("lhdc_decoder seq:%d cursub:%d ttlsub:%d decoded:%d/%d",
        //                             a2dp_audio_lhdc_lastframe_info.sequenceNumber,
        //                             a2dp_audio_lhdc_lastframe_info.curSubSequenceNumber,
        //                             a2dp_audio_lhdc_lastframe_info.totalSubSequenceNumber,
        //                             a2dp_audio_lhdc_lastframe_info.decoded_frames,
        //                             a2dp_audio_lhdc_lastframe_info.undecode_frames);
    }

    if (p_out_info->pcm_len == buffer_bytes)
    {
        memcpy(buffer, p_out_info + 1, p_out_info->pcm_len);
        dec_ret = A2DP_DECODER_NO_ERROR;
    }
    else
    {
        TRACE_A2DP_DECODER_I("%s  %d cp decoder error  !!!!!!", __func__, __LINE__);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }

    ret = a2dp_cp_consume_full_out_frame();
    if (ret)
    {

        TRACE_A2DP_DECODER_I("%s: a2dp_cp_consume_full_out_frame() failed: ret=%d", __func__, ret);
        set_cp_reset_flag(true);
        return A2DP_DECODER_DECODE_ERROR;
    }
    return dec_ret;
}

#ifdef __CP_EXCEPTION_TEST__
static bool _cp_assert = false;
int cp_assert(void)
{
    _cp_assert = true;
    return 0;
}
#endif

#define LHDC_DECODED_FRAME_SIZE (lhdcGetSampleSize())

TEXT_LHDC_LOC
int a2dp_cp_lhdc_cp_decode(void)
{
    int ret = 0;
    enum CP_EMPTY_OUT_FRM_T out_frm_st;
    uint8_t *out = NULL;
    uint32_t out_len = 0;
    uint8_t *dec_start = NULL;
    uint32_t dec_len = 0;
    struct A2DP_CP_LHDC_IN_FRM_INFO_T *p_in_info = NULL;
    struct A2DP_CP_LHDC_OUT_FRM_INFO_T *p_out_info = NULL;
    uint8_t *in_buf = NULL;
    uint32_t in_len = 0;

    int32_t dec_sum;
    static uint32_t lhdc_out_len = 1920;

    uint32_t sample_bytes = a2dp_audio_lhdc_output_config.bits_depth <= 16 ? 2 : 4;
    uint32_t pcm_size = LHDC_DECODED_FRAME_SIZE * a2dp_audio_lhdc_output_config.num_channels * sample_bytes;

#ifdef __CP_EXCEPTION_TEST__
    if (_cp_assert)
    {
        _cp_assert = false;
        *(int *)0 = 1;
        //ASSERT(0, "ASSERT  %s %d", __func__, __LINE__);
    }
#endif

//    TRACE_A2DP_DECODER_I("Run %s", __func__);
    out_frm_st = a2dp_cp_get_emtpy_out_frame((void **)&out, &out_len);

    if (out_frm_st != CP_EMPTY_OUT_FRM_OK && out_frm_st != CP_EMPTY_OUT_FRM_WORKING)
    {
        return out_frm_st;
    }
    ASSERT(out_len > sizeof(*p_out_info), "%s: Bad out_len %u (should > %u)", __func__, out_len, sizeof(*p_out_info));

    p_out_info = (struct A2DP_CP_LHDC_OUT_FRM_INFO_T *)out;
    if (out_frm_st == CP_EMPTY_OUT_FRM_OK)
    {
        p_out_info->pcm_len = 0;
        p_out_info->decoded_frames = 0;
    }

    ASSERT(out_len > sizeof(*p_out_info) + p_out_info->pcm_len, "%s: Bad out_len %u (should > %u + %u)", __func__, out_len, sizeof(*p_out_info), p_out_info->pcm_len);

    dec_start = (uint8_t *)(p_out_info + 1) + p_out_info->pcm_len;
    dec_len = out_len - (dec_start - (uint8_t *)out);

    dec_sum = 0;

#if defined(A2DP_LHDC_PLC_ENABLED)
    int chnl_sel = a2dp_audio_context_p->chnl_sel;
    int bits_depth = a2dp_audio_context_p->audio_decoder.stream_info.bits_depth;
#endif

    while (dec_sum < (int32_t)dec_len)
    {
        // uint32_t lhdc_decode_temp = 0;

        ret = a2dp_cp_get_in_frame((void **)&in_buf, &in_len);


        if (ret==0)
        {
            ASSERT(in_len > sizeof(*p_in_info), "%s: Bad in_len %u (should > %u)", __func__, in_len, sizeof(*p_in_info));

            p_in_info = (struct A2DP_CP_LHDC_IN_FRM_INFO_T *)in_buf;
            in_buf += sizeof(*p_in_info);
            in_len -= sizeof(*p_in_info);

#if defined(A2DP_LHDC_V3)
            //TRACE_A2DP_DECODER_I("IN");
            //DUMP8("%02x ", in_buf, 16);
            // lhdcPutData(in_buf, in_len);
            // TRACE_A2DP_DECODER_I("%s:put length=%d, dec_len=%d", __func__, in_len, dec_len);
#else
            lhdcPutFrame(in_buf, in_len);
#endif
            //lhdc_out_len = lhdcDecodeProcess(dec_start + dec_sum);
#ifdef BES_MEASURE_DECODE_TIME
            uint32_t start_time = hal_sys_timer_get();
#endif
#if defined(A2DP_LHDC_PLC_ENABLED)
            int16_t *decoded_buf = (int16_t *)(dec_start+dec_sum);
            int smooth_len = A2DP_LHDC_OUTPUT_FRAME_SAMPLES * LHDC_SMOOTH_FRAME;
#endif
            int32_t ret = 0;
#if defined(A2DP_LHDC_PLC_ENABLED)
            if (p_in_info->timestamp != UINT32_MAX)
#else
            if (1)
#endif
            {
                lhdc_out_len = lhdcDecodeProcess(dec_start + dec_sum, in_buf, in_len);
#ifdef BES_MEASURE_DECODE_TIME
                uint32_t end_time = hal_sys_timer_get();
                uint32_t deltaMs = TICKS_TO_US(end_time - start_time);
                TRACE_A2DP_DECODER_I("%s: LHDC Decode time %d uS", __func__, deltaMs);
#endif
                //lhdc_decode_temp = dec_len;
                //memset(dec_start, 0, lhdc_decode_temp);

                //TRACE_A2DP_DECODER_I("%s:decode loop run times=%d, lhdc_decode_temp=%d", __func__, loop_cnt, lhdc_decode_temp);
                // TRACE_A2DP_DECODER_I("OUT");
                dec_sum += lhdc_out_len;

#if 0
                TRACE_A2DP_DECODER_I("lhdc_cp_decode seq:%d len:%d:%d err:%d", p_in_info->sequenceNumber,
                                                              dec_sum, dec_len,
                                                              lhdc_out_len);
#endif

                if (lhdc_out_len != pcm_size)
                {
                    TRACE_A2DP_DECODER_I("error!!! dec_sum:%d lhdc_out_len:%d pcm_size:%d", dec_sum, lhdc_out_len, pcm_size);
                    a2dp_cp_consume_in_frame();
                    return -1;
                }
#if defined(A2DP_LHDC_PLC_ENABLED)
                if(chnl_sel == 0 || chnl_sel == 1)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_good_frame(lhdc_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_good_frame(lhdc_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_good_frame_24bit(lhdc_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_good_frame_24bit(lhdc_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                }
                else if (chnl_sel == 2)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_good_frame(lhdc_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_good_frame_24bit(lhdc_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
                else if (chnl_sel == 3)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_good_frame(lhdc_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_good_frame_24bit(lhdc_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
#endif
            }
#if defined(A2DP_LHDC_PLC_ENABLED)
            else
            {
                if(chnl_sel == 0 || chnl_sel == 1)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_bad_frame(lhdc_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_bad_frame(lhdc_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_bad_frame_24bit(lhdc_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 0);
                        a2dp_plc_bad_frame_24bit(lhdc_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, 1);
                    }
                }
                else if (chnl_sel == 2)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_bad_frame(lhdc_plc_state0, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_bad_frame_24bit(lhdc_plc_state0, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
                else if (chnl_sel == 3)
                {
                    if(bits_depth == 16)
                    {
                        a2dp_plc_bad_frame(lhdc_plc_state1, (short *)decoded_buf, (short *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                    else if(bits_depth == 24)
                    {
                        a2dp_plc_bad_frame_24bit(lhdc_plc_state1, (int32_t *)decoded_buf, (int32_t *)decoded_buf, cos_buf, smooth_len, 2, chnl_sel - 2);
                    }
                }
                TRACE_A2DP_DECODER_I("[LHDC] PLC bad frame %d %d %d len %d", p_in_info->sequenceNumber, 
                p_in_info->curSubSequenceNumber, p_in_info->totalSubSequenceNumber, lhdc_out_len);
                dec_sum += lhdc_out_len;
            }
#endif
            ret = a2dp_cp_consume_in_frame();

            if (ret != 0)
            {
                TRACE_A2DP_DECODER_I("%s: a2dp_cp_consume_in_frame() failed: ret=%d", __func__, ret);
            }
            ASSERT(ret == 0, "%s: a2dp_cp_consume_in_frame() failed: ret=%d", __func__, ret);

            memcpy(&p_out_info->in_info, p_in_info, sizeof(*p_in_info));
            p_out_info->decoded_frames++;
            p_out_info->frame_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
            p_out_info->frame_idx = a2dp_cp_get_in_frame_index();
        }
        else
        {
            p_out_info->pcm_len += dec_sum;
            TRACE_A2DP_DECODER_I("cp_get_int_frame fail, ret=%d", ret);
            return 4;
        }
    }

    if ((dec_sum % LHDC_DECODED_FRAME_SIZE))
    {
        TRACE_A2DP_DECODER_I("error!!! dec_sum:%d  != dec_len:%d", dec_sum, dec_len);
        ASSERT(0, "%s", __func__);
    }

    p_out_info->pcm_len += dec_sum;

    if (out_len <= sizeof(*p_out_info) + p_out_info->pcm_len)
    {
        ret = a2dp_cp_consume_emtpy_out_frame();
        ASSERT(ret == 0, "%s: a2dp_cp_consume_emtpy_out_frame() failed: ret=%d", __func__, ret);
    }

    return 0;
}
#endif

#ifndef A2DP_DECODER_CROSS_CORE
static int a2dp_audio_lhdc_list_checker(void)
{
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_lhdc_decoder_frame_t *lhdc_decoder_frame_p = NULL;
    int cnt = 0;

    do
    {
        lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_lhdc_frame_malloc(LHDC_READBUF_SIZE);
        if (lhdc_decoder_frame_p)
        {
            a2dp_audio_list_append(list, lhdc_decoder_frame_p);
        }
        cnt++;
    } while (lhdc_decoder_frame_p && cnt < LHDC_MTU_LIMITER);

    do
    {
        node = a2dp_audio_list_begin(list);
        if (node)
        {
            lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
            a2dp_audio_list_remove(list, lhdc_decoder_frame_p);
        }
    } while (node);

    TRACE_A2DP_DECODER_I("%s cnt:%d list:%d", __func__, cnt, a2dp_audio_list_length(list));

    return 0;
}
#endif

int a2dp_audio_lhdc_mcu_decode_frame(uint8_t *buffer, uint32_t buffer_bytes)
{
#ifndef A2DP_DECODER_CROSS_CORE
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_lhdc_decoder_frame_t *lhdc_decoder_frame_p = NULL;

    bool cache_underflow = false;
    int output_byte = 0;

    uint32_t lhdc_out_len = 0;

decode_again:
    node = a2dp_audio_list_begin(list);
    if (!node)
    {
        TRACE_A2DP_DECODER_I("lhdc_decode cache underflow");
        cache_underflow = true;
        goto exit;
    }
    else
    {
        lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
#if defined(A2DP_LHDC_V3)
        // lhdcPutData(lhdc_decoder_frame_p->header.ptrData, lhdc_decoder_frame_p->header.dataLen);
#else
        // lhdcPutFrame(lhdc_decoder_frame_p->header.ptrData, lhdc_decoder_frame_p->header.dataLen);
#endif
        #if 0
        do
        {
            //lhdc_out_len = lhdcDecodeProcess(buffer + output_byte);
            lhdc_out_len = lhdcDecodeProcess(buffer + output_byte,
                                             lhdc_decoder_frame_p->header.ptrData, lhdc_decoder_frame_p->header.dataLen);
            if (lhdc_out_len > 0)
            {
                output_byte += lhdc_out_len;
            }
            else
            {
                break;
            }
        } while (output_byte < (int)buffer_bytes && output_byte > 0);
        #else

#ifdef BES_MEASURE_DECODE_TIME
        uint32_t start_time = hal_sys_timer_get();
#endif
        lhdc_out_len = lhdcDecodeProcess(buffer + output_byte, lhdc_decoder_frame_p->header.ptrData, lhdc_decoder_frame_p->header.dataLen);

#ifdef BES_MEASURE_DECODE_TIME
        uint32_t end_time = hal_sys_timer_get();
        uint32_t deltaMs = TICKS_TO_US(end_time - start_time);
        sum_us += (float)deltaMs;
        sum_cnt++;
        if (TICKS_TO_US(end_time - det_time) >= 5000000){
            det_time = end_time;
            TRACE_A2DP_DECODER_I("%s: A LHDC Decode time %d.%d uS, avg %d", __func__, (uint32_t)(((uint32_t)sum_us/sum_cnt) / 1000), (uint32_t)(((uint32_t)sum_us/sum_cnt) % 1000), sum_cnt);
            sum_us = 0;
            sum_cnt = 0;
        }
#endif

        uint32_t extra_samples = (lhdc_out_len / A2DP_LHDC_GET_BYTES_PER_SAMPLE()) - lhdcGetSampleSize();
        if (g_sv_sample_rate >= 96000 && extra_samples >= 64 )
        {
            TRACE_A2DP_DECODER_I("buffer_bytes = %d, output_byte=%d, extra_samples=%d", buffer_bytes, output_byte, extra_samples);
            TRACE_A2DP_DECODER_I("lhdcGetSampleSize() = %d, lhdc_out_len=%d", lhdcGetSampleSize(), lhdc_out_len);
            uint32_t empty_chunk_bytes = extra_samples * A2DP_LHDC_GET_BYTES_PER_SAMPLE();
            lhdc_out_len = lhdc_out_len - empty_chunk_bytes;
            memmove(buffer + output_byte, buffer + (output_byte + empty_chunk_bytes), lhdc_out_len);
        }

        output_byte += lhdc_out_len;
        #endif
        if (output_byte < (int)buffer_bytes)
        {
            a2dp_audio_lhdc_lastframe_info.sequenceNumber = lhdc_decoder_frame_p->header.sequenceNumber;
            a2dp_audio_lhdc_lastframe_info.timestamp = lhdc_decoder_frame_p->header.timestamp;
            a2dp_audio_lhdc_lastframe_info.curSubSequenceNumber = lhdc_decoder_frame_p->header.curSubSequenceNumber;
            a2dp_audio_lhdc_lastframe_info.totalSubSequenceNumber = lhdc_decoder_frame_p->header.totalSubSequenceNumber;
            a2dp_audio_lhdc_lastframe_info.frame_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
            a2dp_audio_lhdc_lastframe_info.decoded_frames++;
            a2dp_audio_lhdc_lastframe_info.undecode_frames = a2dp_audio_list_length(list) - 1;
            a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_lhdc_lastframe_info);
            a2dp_audio_list_remove(list, lhdc_decoder_frame_p);
            goto decode_again;
        }

        if (output_byte != (int)buffer_bytes)
        {
            TRACE_A2DP_DECODER_I("[warning] lhdc_decode_frame output_byte:%d lhdc_out_len:%d buffer_bytes:%d", output_byte, lhdc_out_len, buffer_bytes);
            TRACE_A2DP_DECODER_I("[warning] lhdc_decode_frame frame_len:%d rtp seq:%d timestamp:%d decoder_frame:%d/%d ",
                      lhdc_decoder_frame_p->header.dataLen,
                      lhdc_decoder_frame_p->header.sequenceNumber,
                      lhdc_decoder_frame_p->header.timestamp,
                      lhdc_decoder_frame_p->header.curSubSequenceNumber,
                      lhdc_decoder_frame_p->header.totalSubSequenceNumber);
            output_byte = buffer_bytes;
            int32_t dump_byte = lhdc_decoder_frame_p->header.dataLen;
            int32_t dump_offset = 0;
            while (1)
            {
                uint32_t dump_byte_output = 0;
                dump_byte_output = dump_byte > 32 ? 32 : dump_byte;
                DUMP8("%02x ", lhdc_decoder_frame_p->header.ptrData + dump_offset, dump_byte_output);
                dump_offset += dump_byte_output;
                dump_byte -= dump_byte_output;
                if (dump_byte <= 0)
                {
                    break;
                }
            }
            ASSERT(0, "%s", __func__);
        }

        a2dp_audio_lhdc_lastframe_info.sequenceNumber = lhdc_decoder_frame_p->header.sequenceNumber;
        a2dp_audio_lhdc_lastframe_info.timestamp = lhdc_decoder_frame_p->header.timestamp;
        a2dp_audio_lhdc_lastframe_info.curSubSequenceNumber = lhdc_decoder_frame_p->header.curSubSequenceNumber;
        a2dp_audio_lhdc_lastframe_info.totalSubSequenceNumber = lhdc_decoder_frame_p->header.totalSubSequenceNumber;
        a2dp_audio_lhdc_lastframe_info.frame_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
        a2dp_audio_lhdc_lastframe_info.decoded_frames++;
        a2dp_audio_lhdc_lastframe_info.undecode_frames = a2dp_audio_list_length(list) - 1;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_lhdc_lastframe_info);
        a2dp_audio_list_remove(list, lhdc_decoder_frame_p);
    }
exit:
    if (cache_underflow)
    {
        reset_lhdc_assmeble_packet();
        a2dp_audio_lhdc_lastframe_info.undecode_frames = 0;
        a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_lhdc_lastframe_info);
        output_byte = A2DP_DECODER_CACHE_UNDERFLOW_ERROR;
    }
    return output_byte;
#else
    return 0;
#endif
}

int a2dp_audio_lhdc_decode_frame(uint8_t *buffer, uint32_t buffer_bytes)
{
#ifdef A2DP_CP_ACCEL
    return a2dp_cp_lhdc_mcu_decode(buffer, buffer_bytes);
#else
    return a2dp_audio_lhdc_mcu_decode_frame(buffer, buffer_bytes);
#endif
}

int a2dp_audio_lhdc_preparse_packet(btif_media_header_t *header, uint8_t *buffer, uint32_t buffer_bytes)
{
    uint8_t frame_mtu = (*buffer & A2DP_LHDC_HDR_FRAME_NO_MASK) >> 2;
    a2dp_audio_lhdc_lastframe_info.sequenceNumber = header->sequenceNumber;
    a2dp_audio_lhdc_lastframe_info.timestamp = header->timestamp;
    a2dp_audio_lhdc_lastframe_info.curSubSequenceNumber = 0;
    a2dp_audio_lhdc_lastframe_info.totalSubSequenceNumber = frame_mtu;
    a2dp_audio_lhdc_lastframe_info.frame_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
    a2dp_audio_lhdc_lastframe_info.list_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
    a2dp_audio_lhdc_lastframe_info.decoded_frames = 0;
    a2dp_audio_lhdc_lastframe_info.undecode_frames = 0;
    a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_lhdc_lastframe_info);

    TRACE_A2DP_DECODER_I("%s seq:%d timestamp:%08x", __func__, header->sequenceNumber, header->timestamp);

    return A2DP_DECODER_NO_ERROR;
}

void a2dp_audio_lhdc_free(void *packet)
{
    a2dp_audio_lhdc_decoder_frame_t *decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)packet;
    a2dp_audio_heap_free(decoder_frame_p->header.ptrData);
    a2dp_audio_heap_free(decoder_frame_p);
}

static int a2dp_audio_lhdc_header_parser_init(void)
{
    lhdc_decoder_last_valid_frame_ready = false;
    memset(&lhdc_decoder_last_valid_frame, 0, sizeof(lhdc_decoder_last_valid_frame));
    return 0;
}

static int a2dp_audio_lhdc_packet_recover_save_last(btif_media_header_t *lhdc_decoder_frame)
{
    lhdc_decoder_last_valid_frame = *lhdc_decoder_frame;
    lhdc_decoder_last_valid_frame_ready = true;
    return 0;
}

static int a2dp_audio_lhdc_packet_recover_find_missing(btif_media_header_t *lhdc_decoder_frame, uint8_t frame_cnt)
{
    uint16_t diff_seq = 0;
    uint32_t diff_timestamp = 0;
    uint32_t need_recover_pkt = 0;

    if (!lhdc_decoder_last_valid_frame_ready){
        return need_recover_pkt;
    }

    diff_seq = a2dp_audio_get_passed(lhdc_decoder_frame->sequenceNumber, lhdc_decoder_last_valid_frame.sequenceNumber, UINT16_MAX);
    diff_timestamp = a2dp_audio_get_passed(lhdc_decoder_frame->timestamp, lhdc_decoder_last_valid_frame.timestamp, UINT32_MAX);
    if (diff_seq > 1){
        if (diff_timestamp%A2DP_LHDC_OUTPUT_FRAME_SAMPLES == 0){
            need_recover_pkt = diff_timestamp/A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
            if (need_recover_pkt > frame_cnt){
                need_recover_pkt -= frame_cnt;
            }
        }else{
            diff_seq--;
            need_recover_pkt = diff_seq * frame_cnt;
        }

        TRACE_A2DP_DECODER_W("[LHDC][INPUT][PLC] seq:%d/%d stmp:%d/%d", lhdc_decoder_frame->sequenceNumber, lhdc_decoder_last_valid_frame.sequenceNumber,
                                                                                  lhdc_decoder_frame->timestamp, lhdc_decoder_last_valid_frame.timestamp);
        TRACE_A2DP_DECODER_W("[LHDC][INPUT][PLC] diff_seq:%d diff_stmp:%d missing:%d", diff_seq, diff_timestamp, need_recover_pkt);
    }

    return need_recover_pkt;
}

static int a2dp_audio_lhdc_packet_recover_proc(btif_media_header_t *lhdc_decoder_frame, a2dp_audio_lhdc_decoder_frame_t *lhdc_raw_frame, uint8_t frame_cnt)
{
    int nRet = A2DP_DECODER_NO_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int missing_pkt_cnt = 0;
    uint16_t diff_seq = 0;
    missing_pkt_cnt = a2dp_audio_lhdc_packet_recover_find_missing(lhdc_decoder_frame, frame_cnt);
    diff_seq = lhdc_decoder_frame->sequenceNumber - lhdc_decoder_last_valid_frame.sequenceNumber;
    if (missing_pkt_cnt && lhdc_raw_frame && (a2dp_audio_list_length(list)+diff_seq*lhdc_raw_frame->header.totalSubSequenceNumber) < lhdc_mtu_limiter){
        for (uint8_t i =0; i<(diff_seq-1); i++)
        {
            for (uint8_t j =0; j<lhdc_raw_frame->header.totalSubSequenceNumber; j++)
            {
                a2dp_audio_lhdc_decoder_frame_t *frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_lhdc_frame_malloc(lhdc_raw_frame->header.dataLen);
                if (!frame_p){
                    nRet = A2DP_DECODER_MEMORY_ERROR;
                    goto exit;
                }
                frame_p->header.sequenceNumber = lhdc_decoder_last_valid_frame.sequenceNumber + i + 1;
                frame_p->header.totalSubSequenceNumber = lhdc_raw_frame->header.totalSubSequenceNumber;
                frame_p->header.curSubSequenceNumber = j;
                frame_p->header.timestamp = UINT32_MAX;
                memcpy(frame_p->header.ptrData, lhdc_raw_frame->header.ptrData, lhdc_raw_frame->header.dataLen);
                frame_p->header.dataLen = lhdc_raw_frame->header.dataLen;
                a2dp_audio_list_append(list, frame_p);
            }
            TRACE(0, "lhdc insert seq %d totalsub %d", lhdc_decoder_last_valid_frame.sequenceNumber + i + 1, lhdc_raw_frame->header.totalSubSequenceNumber);
        }
    }
exit:
    return nRet;
}

#define FRAME_LIST_MAX (6)
int a2dp_audio_lhdc_store_packet(btif_media_header_t *header, uint8_t *buffer, uint32_t buffer_bytes)
{
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    int nRet = A2DP_DECODER_NO_ERROR;
    uint32_t frame_num = 0;
    uint32_t frame_cnt = 0;
    uint32_t lSize = 0;
    uint8_t *lPTR = NULL;
    lhdc_frame_Info_t lhdc_frame_Info;
    uint32_t ptr_offset = 0;
    a2dp_audio_lhdc_decoder_frame_t *frame_list[FRAME_LIST_MAX] = {0,};
    uint8_t frame_list_idx = 0;
    bool find_err = false;
    if ((frame_num = assemble_lhdc_packet(buffer, buffer_bytes, &lPTR, &lSize)) > 0)
    {
        if (lPTR != NULL && lSize != 0)
        {
            ptr_offset = 0;
            // TRACE_A2DP_DECODER_I("%s: There are %d frames in packet, packet size %d", __func__, frame_num, lSize);
            if ((a2dp_audio_list_length(list)+frame_num) < lhdc_mtu_limiter)
            {
#ifndef A2DP_DECODER_CROSS_CORE
                while(lhdcFetchFrameInfo(lPTR + ptr_offset, &lhdc_frame_Info) && ptr_offset < lSize && frame_cnt < frame_num)
#else
                while(lhdcFetchFrameInfo_mcu(lPTR + ptr_offset, &lhdc_frame_Info) && ptr_offset < lSize && frame_cnt < frame_num)
#endif
                {
                    // TRACE_A2DP_DECODER_I("%s: Save frame %d, frame len %d", __func__, frame_cnt, lhdc_frame_Info.frame_len);
                    a2dp_audio_lhdc_decoder_frame_t *decoder_frame_p = NULL;
                    if (!lhdc_frame_Info.frame_len)
                    {
                        DUMP8("%02x ", lPTR + ptr_offset, 32);
                        ASSERT(0, "lhdc_frame_Info error frame_len:%d offset:%d ptr:%08x/%08x", lhdc_frame_Info.frame_len, ptr_offset, (uint32_t)buffer, (uint32_t)lPTR);
                    }
                    ASSERT(lhdc_frame_Info.frame_len <= (lSize - ptr_offset), "%s frame_len:%d ptr_offset:%d buffer_bytes:%d",
                        __func__, lhdc_frame_Info.frame_len, ptr_offset, lSize);
  
                    decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_lhdc_frame_malloc(lhdc_frame_Info.frame_len);

                    decoder_frame_p->header.sequenceNumber = header->sequenceNumber;
                    decoder_frame_p->header.timestamp = header->timestamp;
                    decoder_frame_p->header.curSubSequenceNumber = frame_cnt;
                    decoder_frame_p->header.totalSubSequenceNumber = frame_num;
                    memcpy(decoder_frame_p->header.ptrData, lPTR + ptr_offset, lhdc_frame_Info.frame_len);
                    decoder_frame_p->header.dataLen = lhdc_frame_Info.frame_len;
                    frame_list[frame_list_idx++] = decoder_frame_p;
                    if (frame_list_idx >= FRAME_LIST_MAX){
                        find_err = true;
                        break;
                    }

                    ptr_offset += lhdc_frame_Info.frame_len;
                    frame_cnt++;
                }
                if (find_err){
                    TRACE_A2DP_DECODER_W("[LHDC][INPUT] FIND ERR !!!");
                    for (int i = 0; i<frame_list_idx; i++){
                        a2dp_audio_lhdc_free(frame_list[i]);
                    }
                    nRet = A2DP_DECODER_DECODE_ERROR;
                }else{
                    nRet = a2dp_audio_lhdc_packet_recover_proc(header, frame_list[0], frame_num);
                    a2dp_audio_lhdc_packet_recover_save_last(header);
                    for (int i = 0; i<frame_list_idx; i++){
                        // TRACE(5,"store seq:%d %d %d",frame_list[i]->sequenceNumber,frame_list[i]->curSubSequenceNumber,frame_list[i]->totalSubSequenceNumber);
                        a2dp_audio_list_append(list, frame_list[i]);
                    }
                }
            }
            else
            {
                TRACE(3,"%s list full current list_len:%d buff_len:%d", __func__, a2dp_audio_list_length(list), buffer_bytes);
                nRet = A2DP_DECODER_MTU_LIMTER_ERROR;
            }
        }
    }
    else
    {
        //        TRACE_A2DP_DECODER_I("lhdc_store_packet skip seq:%d timestamp:%d len:%d l:%d", header->sequenceNumber, header->timestamp,buffer_bytes, lSize);
    }

    return nRet;
}

int a2dp_audio_lhdc_discards_packet(uint32_t packets)
{
#ifdef A2DP_CP_ACCEL
    a2dp_cp_reset_frame();
#endif

    int nRet = a2dp_audio_context_p->audio_decoder.audio_decoder_synchronize_dest_packet_mut(a2dp_audio_context_p->dest_packet_mut);

    reset_lhdc_assmeble_packet();
    return nRet;
}

static int a2dp_audio_lhdc_headframe_info_get(A2DP_AUDIO_HEADFRAME_INFO_T *headframe_info)
{
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    a2dp_audio_lhdc_decoder_frame_t *decoder_frame_p = NULL;

    if (a2dp_audio_list_length(list))
    {
        node = a2dp_audio_list_begin(list);
        if(node)
        {
            decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
            headframe_info->sequenceNumber = decoder_frame_p->header.sequenceNumber;
            headframe_info->timestamp = decoder_frame_p->header.timestamp;
            headframe_info->curSubSequenceNumber = 0;
            headframe_info->totalSubSequenceNumber = 0;
        }
        else
        {
            TRACE(0, "%s list_len: %d", __func__, a2dp_audio_list_length(list));
            memset(headframe_info, 0, sizeof(A2DP_AUDIO_HEADFRAME_INFO_T));
        }
    }
    else
    {
        memset(headframe_info, 0, sizeof(A2DP_AUDIO_HEADFRAME_INFO_T));
        return A2DP_DECODER_AUDIO_LIST_ERROR;
    }

    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_lhdc_info_get(void *info)
{
    return A2DP_DECODER_NO_ERROR;
}
extern uint8_t __lhdc_license_start[];

uint32_t a2dp_lhdc_config_bitrate_get(void);
int a2dp_audio_lhdc_init(A2DP_AUDIO_OUTPUT_CONFIG_T *config, void *context)
{
    uint8_t* pLHDC_lic = (uint8_t*)__lhdc_license_start;
    pLHDC_lic = pLHDC_lic + 0x98;
    TRACE_A2DP_DECODER_I("%s: lic = 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X, 0x%02X", __func__, pLHDC_lic[0], pLHDC_lic[1], pLHDC_lic[2], pLHDC_lic[3], pLHDC_lic[4], pLHDC_lic[5]);
    TRACE_A2DP_DECODER_I("%s LHDC version: %s", __func__, getVersionCode());
    TRACE_A2DP_DECODER_I("%s ch:%d freq:%d bits:%d bitrate:%d", __func__, \
          config->num_channels,
          config->sample_rate,
          config->bits_depth,
          a2dp_lhdc_config_bitrate_get());


#if defined(A2DP_LHDC_V3)
    lhdc_ver_t version = VERSION_3;
//    lhdc_register_log_cb(&print_log_cb);
    if(a2dp_lhdc_get_ext_flags(LHDC_EXT_FLAGS_LLAC | LHDC_EXT_FLAGS_V4)){
        //LHDCV4 + LLAC
        if (config->sample_rate <= 48000) {
            version = VERSION_LLAC;
        }else{
            version = VERSION_4;
        }
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M33]%s: LLAC & LHDCV4 ", __func__);
    }else if (a2dp_lhdc_get_ext_flags(LHDC_EXT_FLAGS_LLAC)) {
        //LLAC only
        if (config->sample_rate == 96000) {
            version = VERSION_4;
            TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M33]%s: LHDC V4 only", __func__);
        } else {
            version = VERSION_LLAC;
            TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M33]%s: LLAC only", __func__);
        }
    }else if (a2dp_lhdc_get_ext_flags(LHDC_EXT_FLAGS_V4)) {
        //LHDCV4 only
        version = VERSION_4;
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M33]%s: LHDC V4 only", __func__);
    }else if (!a2dp_lhdc_get_ext_flags(LHDC_EXT_FLAGS_V4 | LHDC_EXT_FLAGS_LLAC)) {
        //LHDCV3 only
        TRACE_A2DP_DECODER_I("[BRUCE DEBUG][M33]%s: LHDC V3 only", __func__);
    }
#ifndef A2DP_DECODER_CROSS_CORE
    lhdcInit(config->bits_depth, config->sample_rate, a2dp_lhdc_config_bitrate_get(), version);
#else
    TRACE_A2DP_DECODER_D("[BRUCE DEBUG][M33]%s: init param version:%d", __func__,version);
    lhdcInit_mcu(config->bits_depth, config->sample_rate, a2dp_lhdc_config_bitrate_get(), version); 
#endif//A2DP_DECODER_CROSS_CORE
#else
    lhdcInit(config->bits_depth, config->sample_rate, 0, VERSION_2);
#endif

    a2dp_audio_context_p = (A2DP_AUDIO_CONTEXT_T *)context;
    a2dp_audio_lhdc_header_parser_init();
    memset(&a2dp_audio_lhdc_lastframe_info, 0, sizeof(A2DP_AUDIO_DECODER_LASTFRAME_INFO_T));
    memcpy(&a2dp_audio_lhdc_output_config, config, sizeof(A2DP_AUDIO_OUTPUT_CONFIG_T));
    a2dp_audio_lhdc_lastframe_info.stream_info = a2dp_audio_lhdc_output_config;
    a2dp_audio_lhdc_lastframe_info.frame_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
    a2dp_audio_lhdc_lastframe_info.list_samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
    a2dp_audio_decoder_internal_lastframe_info_set(&a2dp_audio_lhdc_lastframe_info);
#ifndef A2DP_DECODER_CROSS_CORE
    initial_lhdc_assemble_packet(false);
    g_sv_sample_rate = config->sample_rate;
    g_sv_bits_per_sample = config->bits_depth;

#if defined(A2DP_LHDC_PLC_ENABLED)
    int smooth_len = A2DP_LHDC_OUTPUT_FRAME_SAMPLES * LHDC_SMOOTH_FRAME;
    cos_buf = (float *)a2dp_audio_heap_malloc((smooth_len*4)*sizeof(float));
    cos_generate(cos_buf, smooth_len*4, smooth_len);
    lhdc_plc_state0 = (struct PLC_State*)a2dp_audio_heap_malloc(sizeof(struct PLC_State));
    a2dp_plc_init_with_samples(lhdc_plc_state0, A2DP_LHDC_OUTPUT_FRAME_SAMPLES);
    lhdc_plc_state1 = (struct PLC_State*)a2dp_audio_heap_malloc(sizeof(struct PLC_State));
    a2dp_plc_init_with_samples(lhdc_plc_state1, A2DP_LHDC_OUTPUT_FRAME_SAMPLES);
#endif
#ifdef A2DP_CP_ACCEL
    int ret;
    ret = a2dp_cp_init(a2dp_cp_lhdc_cp_decode, CP_PROC_DELAY_2_FRAMES);
    ASSERT(ret == 0, "%s: a2dp_cp_init() failed: ret=%d", __func__, ret);
#endif
    a2dp_audio_lhdc_list_checker();
#if defined(A2DP_LHDC_V3)
    a2dp_audio_lhdc_channel_select(a2dp_audio_context_p->chnl_sel);
    if(version != VERSION_LLAC){
        g_sv_channel_number = 2;
    }
#endif
#endif
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_lhdc_deinit(void)
{
#ifndef A2DP_DECODER_CROSS_CORE
#if defined(A2DP_LHDC_PLC_ENABLED)
    a2dp_audio_heap_free(cos_buf);
    a2dp_audio_heap_free(lhdc_plc_state0);
    a2dp_audio_heap_free(lhdc_plc_state1);
#endif
#ifdef A2DP_CP_ACCEL
    a2dp_cp_deinit();
#endif
    lhdcDestroy();
#endif
    serial_no = 0;
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_lhdc_synchronize_packet(A2DP_AUDIO_SYNCFRAME_INFO_T *sync_info, uint32_t mask)
{
    int nRet = A2DP_DECODER_SYNC_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    audio_node_t *node = NULL;
    int list_len;
    a2dp_audio_lhdc_decoder_frame_t *lhdc_decoder_frame = NULL;

#ifdef A2DP_CP_ACCEL
    a2dp_cp_reset_frame();
#endif

    list_len = a2dp_audio_list_length(list);

    for (uint16_t i = 0; i < list_len; i++)
    {
        node = a2dp_audio_list_begin(list);
        lhdc_decoder_frame = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
        if (A2DP_AUDIO_SYNCFRAME_CHK(lhdc_decoder_frame->header.sequenceNumber == sync_info->sequenceNumber, A2DP_AUDIO_SYNCFRAME_MASK_SEQ, mask) &&
            A2DP_AUDIO_SYNCFRAME_CHK(lhdc_decoder_frame->header.curSubSequenceNumber == sync_info->curSubSequenceNumber, A2DP_AUDIO_SYNCFRAME_MASK_CURRSUBSEQ, mask) &&
            A2DP_AUDIO_SYNCFRAME_CHK(lhdc_decoder_frame->header.totalSubSequenceNumber == sync_info->totalSubSequenceNumber, A2DP_AUDIO_SYNCFRAME_MASK_TOTALSUBSEQ, mask))
        {
            nRet = A2DP_DECODER_NO_ERROR;
            break;
        }
        a2dp_audio_list_remove(list, lhdc_decoder_frame);
    }

    node = a2dp_audio_list_begin(list);
    if (node)
    {
        lhdc_decoder_frame = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
        TRACE_A2DP_DECODER_I("%s nRet:%d SEQ:%d timestamp:%d %d/%d", __func__, nRet, lhdc_decoder_frame->header.sequenceNumber, lhdc_decoder_frame->header.timestamp,
              lhdc_decoder_frame->header.curSubSequenceNumber, lhdc_decoder_frame->header.totalSubSequenceNumber);
    }
    else
    {
        TRACE_A2DP_DECODER_I("%s nRet:%d", __func__, nRet);
    }

    return nRet;
}

int a2dp_audio_lhdc_synchronize_dest_packet_mut(uint16_t packet_mut)
{
    audio_node_t *node = NULL;
    uint32_t list_len = 0;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_lhdc_decoder_frame_t *lhdc_decoder_frame_p = NULL;

    list_len = a2dp_audio_list_length(list);
    if (list_len > packet_mut)
    {
        do
        {
            node = a2dp_audio_list_begin(list);
            if(node == NULL) {
                TRACE(0, "%s packet_mut: %d, list_len: %d", __func__, packet_mut, list_len);
                break;
            }
            lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
            a2dp_audio_list_remove(list, lhdc_decoder_frame_p);
        } while (a2dp_audio_list_length(list) > packet_mut);
    }

    TRACE_A2DP_DECODER_I("%s list:%d", __func__, a2dp_audio_list_length(list));
    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_lhdc_convert_list_to_samples(uint32_t *samples)
{
    uint32_t list_len = 0;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;

    list_len = a2dp_audio_list_length(list);

    *samples = A2DP_LHDC_OUTPUT_FRAME_SAMPLES * list_len;

    TRACE_A2DP_DECODER_I("%s list:%d samples:%d", __func__, list_len, *samples);

    return A2DP_DECODER_NO_ERROR;
}

int a2dp_audio_lhdc_discards_samples(uint32_t samples)
{
    int nRet = A2DP_DECODER_SYNC_ERROR;
    audio_list_t *list = a2dp_audio_context_p->audio_datapath.input_raw_packet_list;
    a2dp_audio_lhdc_decoder_frame_t *lhdc_decoder_frame_p = NULL;
    audio_node_t *node = NULL;
    int need_remove_list = 0;
    uint32_t list_samples = 0;

    ASSERT(!(samples % A2DP_LHDC_OUTPUT_FRAME_SAMPLES), "%s samples err:%d", __func__, samples);

    a2dp_audio_lhdc_convert_list_to_samples(&list_samples);
    if (list_samples >= samples)
    {
        need_remove_list = samples / A2DP_LHDC_OUTPUT_FRAME_SAMPLES;
        for (int i = 0; i < need_remove_list; i++)
        {
            node = a2dp_audio_list_begin(list);
            if(node == NULL) {
                TRACE(0, "list_samples: %d, samples: %d, %d", list_samples, samples, A2DP_LHDC_OUTPUT_FRAME_SAMPLES);
                return nRet;
            }
            lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
            a2dp_audio_list_remove(list, lhdc_decoder_frame_p);
        }
        nRet = A2DP_DECODER_NO_ERROR;

        node = a2dp_audio_list_begin(list);
        if(node == NULL) {
            return nRet;
        }
        lhdc_decoder_frame_p = (a2dp_audio_lhdc_decoder_frame_t *)a2dp_audio_list_node(node);
        TRACE_A2DP_DECODER_I("%s discard %d sample cur seq:%d", __func__, samples, lhdc_decoder_frame_p->header.sequenceNumber);
    }

    return nRet;
}
int a2dp_audio_lhdc_channel_select(A2DP_AUDIO_CHANNEL_SELECT_E chnl_sel){
#ifndef A2DP_DECODER_CROSS_CORE
    lhdc_channel_t channel_type;
    
    switch(chnl_sel){
        case A2DP_AUDIO_CHANNEL_SELECT_STEREO:
        channel_type = LHDC_OUTPUT_STEREO;
        g_sv_channel_number = 2;
        TRACE_A2DP_DECODER_I("channel select stereo.");
        break;
        case A2DP_AUDIO_CHANNEL_SELECT_LCHNL:
        channel_type = LHDC_OUTPUT_LEFT_CAHNNEL;
        g_sv_channel_number = 1;
        TRACE_A2DP_DECODER_I("channel select L channel.");
        break;
        case A2DP_AUDIO_CHANNEL_SELECT_RCHNL:
        channel_type = LHDC_OUTPUT_RIGHT_CAHNNEL;
        g_sv_channel_number = 1;
        TRACE_A2DP_DECODER_I("channel select R channel.");
        break;

        default:
        case A2DP_AUDIO_CHANNEL_SELECT_LRMERGE:
        TRACE_A2DP_DECODER_I("Unsupported channel config(%d).", chnl_sel);
        return A2DP_DECODER_NOT_SUPPORT;
    }
    lhdcChannelSelsect(channel_type);
#endif
    return A2DP_DECODER_NO_ERROR;
}

A2DP_AUDIO_DECODER_T a2dp_audio_lhdc_decoder_config = {
                                                        {96000, 2, 24},
                                                        1,{0},
                                                        a2dp_audio_lhdc_init,
                                                        a2dp_audio_lhdc_deinit,
                                                        a2dp_audio_lhdc_decode_frame,
                                                        a2dp_audio_lhdc_preparse_packet,
                                                        a2dp_audio_lhdc_store_packet,
                                                        a2dp_audio_lhdc_discards_packet,
                                                        a2dp_audio_lhdc_synchronize_packet,
                                                        a2dp_audio_lhdc_synchronize_dest_packet_mut,
                                                        a2dp_audio_lhdc_convert_list_to_samples,
                                                        a2dp_audio_lhdc_discards_samples,
                                                        a2dp_audio_lhdc_headframe_info_get,
                                                        a2dp_audio_lhdc_info_get,
                                                        a2dp_audio_lhdc_free,
                                                        a2dp_audio_lhdc_channel_select,
                                                     } ;
