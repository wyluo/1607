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
 * @brief ULL Transport shared definitions.
 *
 * This header defines the wire protocol between the Host chip
 * (ULL_TRANSPORT_HOST) and the Data Transport chip (ULL_TRANSPORT_DEVICE).
 * Both sides include this file to keep the protocol constants in sync.
 *
 ****************************************************************************/
#ifndef APP_ULL_TRANS_H_
#define APP_ULL_TRANS_H_

#include "audioflinger.h"
#include "app_gaf_define.h"
#include "app_utils.h"
#include "bes_gap_api.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "bta_bt_api.h"
#include "co_hci.h"
#include "cqueue.h"
#include "hal_dma.h"
#include "heap_api.h"
#include "list.h"
#include "gaf_media_common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief UART command protocol format:
 *
 *   [type:1][subcmd:1][payload_len:2][payload:var]
 *
 * - type:     Transport type (see ULL_TRANS_TYPE_xxx)
 * - subcmd:   Sub-command (see ULL_TRANS_CMD_xxx)
 * - payload_len: Length of payload in bytes, big-endian.
 *   Note: The header's payload_len field is big-endian, but the payload
 *   structures (ull_trans_bis_cfg_t etc.) use native (little-endian) byte
 *   order. The payload_len field is the only big-endian field in the protocol.
 * - payload:  Command-specific parameters (native byte order)
 */
#define ULL_TRANS_CMD_HEADER_SIZE           (4)

#define ULL_TRANS_CMD_TYPE_OFFSET           (0)
#define ULL_TRANS_CMD_SUBCMD_OFFSET         (1)
#define ULL_TRANS_CMD_PAYLOAD_LEN_OFFSET    (2)
#define ULL_TRANS_CMD_PAYLOAD_OFFSET        (4)

/** Maximum payload size */
#define ULL_TRANS_CMD_MAX_PAYLOAD_SIZE      (512)

/**
 * @brief Transport types.
 */
#define ULL_TRANS_TYPE_BIS                  (0)
#define ULL_TRANS_TYPE_ACL                  (1)
#define ULL_TRANS_TYPE_CIS                  (2)
#define ULL_TRANS_TYPE_MAX                  (3)

/**
 * @brief Sub-commands (shared by all transport types).
 */
#define ULL_TRANS_CMD_OPEN                  (0x00)
#define ULL_TRANS_CMD_CLOSE                 (0x01)

#define AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((uintptr_t)(addr) & ~((uintptr_t)0x04000000)))

#define ULL_TRANS_MAX_32_BIT_DIFF_TIME                (0xFFFFFFFF)

/**
 * @brief BIS stream configuration (used both in UART protocol and BIS API).
 *
 * This single structure serves two purposes:
 * 1. UART wire format: packed in the payload of an OPEN command sent from
 *    the host chip to the data transport chip.
 * 2. BIS module API: passed directly to ull_bis_open() without conversion.
 *
 * All multi-byte fields in the payload structures are little-endian
 * (native host byte order). Only the protocol header's payload_len
 * field is big-endian.
 *
 * Notes on defaults (applied only by the BIS module, not by the protocol):
 * - frame_us  = 0  -> use compile-time default (e.g. 750 us)
 * - mic_chn_num = 0  -> use compile-time default (e.g. 2 channels)
 * - irc       = 0  -> use compile-time default (e.g. 3)
 * - hb_en     = 0  -> use compile-time default (1 = enabled, HDT-E always on)
 * - role      = 0  -> SOURCE (only used for dispatch, no default fallback needed)
 *
 * For UART transport the payload always carries explicit values; no default
 * fallback is applied on the wire.
 */
typedef struct {
    uint32_t frame_us;          ///< Frame duration in microseconds (e.g. 750, 1000)
    uint32_t mic_chn_num;       ///< Number of microphone channels (1..8, 0 = default)
    uint32_t irc;               ///< BIG retransmission count (1..7, 0 = default)
    uint32_t hb_en;             ///< BIG higher band enable (0 = disable, 1 = enable, 0 = default)
    uint32_t rate;              ///< PHY base rate number: 2/3/4/6/7 (0 = default)
    uint32_t hdt_e;             ///< HDT-E enable: 0 = off, 1 = on (doubled rate)
    uint32_t role;              ///< 0 = SOURCE, 1 = SINK
} __attribute__((packed)) ull_trans_bis_cfg_t;

/**
 * @brief ACL parameter structure.
 */
typedef struct {
    uint8_t  peer_addr[6];      ///< Peer Bluetooth address
    uint8_t  addr_type;         ///< Address type
    uint16_t conn_interval;     ///< Connection interval in 1.25ms units
    uint16_t latency;           ///< Connection latency
    uint16_t supervision_timeout; ///< Supervision timeout in 10ms units
    uint8_t  role;              ///< 0 = CENTRAL, 1 = PERIPHERAL
} __attribute__((packed)) ull_trans_acl_cfg_t;

/**
 * @brief CIS parameter structure.
 */
typedef struct {
    uint8_t  peer_addr[6];      ///< Peer Bluetooth address
    uint8_t  addr_type;         ///< Address type
    uint32_t sdu_interval;      ///< SDU interval in microseconds
    uint16_t max_sdu_size;      ///< Maximum SDU size
    uint8_t  role;              ///< 0 = CENTRAL, 1 = PERIPHERAL
} __attribute__((packed)) ull_trans_cis_cfg_t;

typedef struct
{
    int32_t  diff_time0;
    int32_t  diff_time1;
    int32_t  diff_time2;
    float    kp;
    float    ki;
    float    kd;
    float    result;
    bool     triggered;
    uint32_t dma_time;
    uint32_t dma_cnt;
} ull_trans_pid_t;

typedef struct
{
    uint32_t        time_stamp;
    uint16_t        data_len;
    uint8_t         *data;
    bool            is_plc;
} ull_trans_data_t;

typedef struct
{
    osMutexId_t   mutex_id;
    list_t      *list;
    list_node_t *node;
} ull_trans_buff_list_t;

static inline uint64_t ull_trans_clk_32_bit_sub(uint32_t clock_a, uint32_t clock_b)
{
    return (uint64_t)((clock_a - clock_b) & ULL_TRANS_MAX_32_BIT_DIFF_TIME);
}

static inline int32_t ull_trans_clk_32_bit_diff(uint32_t clock_a, uint32_t clock_b)
{
    const uint64_t half_range = ((uint64_t)ULL_TRANS_MAX_32_BIT_DIFF_TIME + 1) >> 1;
    // Max magnitude that fits in int32_t (INT32_MAX); used to clamp the negative
    // direction so the result never becomes INT32_MIN.
    const uint64_t max_pos = half_range - 1;   // 0x7FFFFFFF
    const uint64_t forward = ull_trans_clk_32_bit_sub(clock_b, clock_a);

    if (forward >= half_range)
    {
        uint64_t back = ull_trans_clk_32_bit_sub(clock_a, clock_b);
        if (back > max_pos)
        {
            back = max_pos;
        }
        return -(int32_t)back;
    }
    return (int32_t)forward;
}

/**
 * @brief Fill a buffer with sine-wave sample data for test/bring-up.
 *
 * Copies pre-computed 16-bit sine samples (one of ULL_TRANS_SINWAVE_NUM
 * built-in tables, selected by @p index) into @p buf, wrapping around the
 * table boundary as needed. Each table corresponds to a different frequency
 * (100/200/500/1000/2000/3000/4000 Hz). A per-index cursor is kept
 * internally so successive calls produce a continuous waveform.
 *
 * @param index  Sine table index (0..ULL_TRANS_SINWAVE_NUM-1).
 * @param buf    Output sample buffer (16-bit PCM samples).
 * @param len    Number of bytes to fill.
 * @return       @p len (always fills the full buffer).
 */
uint32_t pcm_sin_more_data(uint32_t index, uint8_t *buf, uint32_t len);

/**
 * @brief Fill a buffer with interleaved stereo sine-wave sample data for
 *        test/bring-up.
 *
 * Copies pre-computed 16-bit sine samples into @p buf in interleaved stereo
 * format (L, R, L, R, ...). The left and right channels are independently
 * selected by @p index_l and @p index_r, each pointing to one of
 * ULL_TRANS_SINWAVE_NUM built-in tables (100/200/500/1000/2000/3000/4000 Hz).
 * A per-index, per-channel cursor is kept internally so successive calls
 * produce a continuous waveform on each channel.
 *
 * @param index_l  Sine table index for the left channel (0..ULL_TRANS_SINWAVE_NUM-1).
 * @param index_r  Sine table index for the right channel (0..ULL_TRANS_SINWAVE_NUM-1).
 * @param buf      Output sample buffer (interleaved 16-bit PCM samples).
 * @param len      Number of bytes to fill (should be a multiple of 4).
 * @return         @p len (always fills the full buffer).
 */
uint32_t pcm_sin_more_data_stereo(uint32_t index_l, uint32_t index_r, uint8_t *buf, uint32_t len);

/**
 * @brief Run one PID iteration and return the cumulative tune ratio.
 *
 * @param pid_env    PID state pointer (internal history is updated in place).
 * @param diff_time  Current error signal (target - measured).
 * @return Cumulative tune ratio, clamped to +/- MAX_TOTAL_TUNE_RATIO.
 */
float ull_trans_pid_cal(ull_trans_pid_t *pid_env, int32_t diff_time);


/**
 * @brief Enable DMA transfer-complete IRQ capture for timestamping.
 *
 * Enables the DMA TC IRQ on the given stream and registers the DMA
 * channel with the BT driver so that transfer-complete timestamps can
 * be captured for clock synchronization.
 *
 * @param id      Audio stream ID.
 * @param stream  Audio stream direction (PLAYBACK or CAPTURE).
 */
void ull_trans_dma_tc_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

/**
 * @brief Disable DMA transfer-complete IRQ capture.
 *
 * Unregisters the DMA channel from the BT driver and disables the DMA
 * TC IRQ on the given stream. Counterpart to ull_trans_dma_tc_enable().
 *
 * @param id      Audio stream ID.
 * @param stream  Audio stream direction (PLAYBACK or CAPTURE).
 */
void ull_trans_dma_tc_disable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

/**
 * @brief Initialize a PID state with default Kp/Ki/Kd coefficients.
 */
void ull_trans_pid_init(ull_trans_pid_t *pid);

/**
 * @brief Build standard BLE advertising data: flags + service UUID + local name.
 *
 * @param adv_data    Output buffer (at least 31 bytes, max 256 bytes).
 * @param adv_data_buf_size  Size of the adv_data buffer in bytes.
 * @param service_uuid 16-bit service UUID to include in the adv data.
 * @return Length of the advertising data written.
 */
uint8_t ull_trans_build_adv_data(uint8_t *adv_data, uint16_t adv_data_buf_size, uint16_t service_uuid);

/**
 * @brief Set a DMA trigger aligned to a BT clock anchor point.
 *
 * Computes the trigger time as (expect_time - frame_us) and advances it
 * by iso_intvl_us until it is at least 10 ms ahead of current_time, then
 * programs the BT trigger. If the iteration count is exhausted without
 * finding a valid trigger time, the trigger is skipped.
 *
 * @param current_time   Current BT clock time in us.
 * @param expect_time    Expected trigger time in us.
 * @param trigger_route  DMA trigger route.
 * @param frame_us       Frame duration in us (dma interval).
 * @param iso_intvl_us   ISO interval in us (added to advance trigger_time).
 */
void ull_trans_set_dma_trigger(uint32_t current_time, uint32_t expect_time,
                               uint8_t trigger_route,
                               uint32_t frame_us, uint32_t iso_intvl_us);

list_node_t *ull_trans_list_begin(ull_trans_buff_list_t *list_info);

void *ull_trans_list_node(ull_trans_buff_list_t *list_info);

bool ull_trans_list_append(ull_trans_buff_list_t *list_info, void *data);

bool ull_trans_list_remove(ull_trans_buff_list_t *list_info, void *data);

ull_trans_data_t *ull_trans_data_malloc(uint32_t data_len);

void ull_trans_data_free(void *data);

void ull_trans_list_init(ull_trans_buff_list_t *list_info);

void ull_trans_list_deinit(ull_trans_buff_list_t *list_info);

#ifdef __cplusplus
}
#endif

#endif /* APP_ULL_TRANS_H_ */
