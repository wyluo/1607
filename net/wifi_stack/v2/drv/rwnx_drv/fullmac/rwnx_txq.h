/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _RWNX_TXQ_H_
#define _RWNX_TXQ_H_

#if 0
#include <linux/types.h>
#include <linux/bitops.h>
#include <linux/ieee80211.h>
#endif

/**
 * Fullmac TXQ configuration:
 *  - STA: 1 TXQ per TID (limited to 8)
 *         1 TXQ for bufferable MGT frames
 *  - VIF: 1 TXQ for Multi/Broadcast +
 *         1 TXQ for MGT for unknown STAs or non-bufferable MGT frames
 *  - 1 TXQ for offchannel transmissions
 *
 *
 * Txq mapping looks like
 * for NX_REMOTE_STA_MAX=10 and NX_VIRT_DEV_MAX=4
 *
 * | TXQ | NDEV_ID | VIF |   STA |  TID | HWQ |
 * |-----+---------+-----+-------+------+-----|-
 * |   0 |       0 |     |     0 |    0 |   1 | 9 TXQ per STA
 * |   1 |       1 |     |     0 |    1 |   0 | (8 data + 1 mgmt)
 * |   2 |       2 |     |     0 |    2 |   0 |
 * |   3 |       3 |     |     0 |    3 |   1 |
 * |   4 |       4 |     |     0 |    4 |   2 |
 * |   5 |       5 |     |     0 |    5 |   2 |
 * |   6 |       6 |     |     0 |    6 |   3 |
 * |   7 |       7 |     |     0 |    7 |   3 |
 * |   8 |     N/A |     |     0 | MGMT |   3 |
 * |-----+---------+-----+-------+------+-----|-
 * | ... |         |     |       |      |     | Same for all STAs
 * |-----+---------+-----+-------+------+-----|-
 * |  90 |      80 |   0 | BC/MC |    0 | 1/4 | 1 TXQ for BC/MC per VIF
 * | ... |         |     |       |      |     |
 * |  93 |      80 |   3 | BC/MC |    0 | 1/4 |
 * |-----+---------+-----+-------+------+-----|-
 * |  94 |     N/A |   0 |   N/A | MGMT |   3 | 1 TXQ for unknown STA per VIF
 * | ... |         |     |       |      |     |
 * |  97 |     N/A |   3 |   N/A | MGMT |   3 |
 * |-----+---------+-----+-------+------+-----|-
 * |  98 |     N/A |     |   N/A | MGMT |   3 | 1 TXQ for offchannel frame
 */
#define NX_NB_TID_PER_STA 8
#define NX_NB_TXQ_PER_STA (NX_NB_TID_PER_STA + 1)
#if WIFI_NAN_SUPPORT
#define NX_NB_TXQ_PER_VIF 5
#else
#define NX_NB_TXQ_PER_VIF 2
#endif
#define NX_NB_TXQ ((NX_NB_TXQ_PER_STA * NX_REMOTE_STA_MAX) +    \
                   (NX_NB_TXQ_PER_VIF * NX_VIRT_DEV_MAX) + 1)

#define NX_FIRST_VIF_TXQ_IDX (NX_REMOTE_STA_MAX * NX_NB_TXQ_PER_STA)
#define NX_FIRST_BCMC_TXQ_IDX  NX_FIRST_VIF_TXQ_IDX
#define NX_FIRST_UNK_TXQ_IDX  (NX_FIRST_BCMC_TXQ_IDX + NX_VIRT_DEV_MAX)

#define NX_OFF_CHAN_TXQ_IDX (NX_FIRST_VIF_TXQ_IDX +                     \
                             (NX_VIRT_DEV_MAX * NX_NB_TXQ_PER_VIF))
#define NX_BCMC_TXQ_TYPE 0
#define NX_UNK_TXQ_TYPE  1
#if WIFI_NAN_SUPPORT
#define NX_NAN_SYNC_BEACON_TXQ_TYPE 2
#define NX_NAN_SYNC_BCAST_TXQ_TYPE  3
#define NX_NAN_ACTION_TXQ_TYPE      4
#endif

#define TXQ_INACTIVE 0xffff
#if (NX_NB_TXQ >= TXQ_INACTIVE)
#error("Need to increase struct rwnx_txq->idx size")
#endif


#define NX_TXQ_INITIAL_CREDITS 4

#define RWNX_TXQ_CLEANUP_INTERVAL (10 * NET_HZ) //10s in NET_TICKS
#define RWNX_TXQ_MAX_QUEUE_JIFFIES (20 * NET_HZ)

/**
 * TXQ tid sorted by decreasing priority
 */
extern const int nx_tid_prio[NX_NB_TID_PER_STA];

/**
 * struct rwnx_hwq - Structure used to save information relative to
 *                   an AC TX queue (aka HW queue)
 * @list: List of TXQ, that have buffers ready for this HWQ
 * @credits: available credit for the queue (i.e. nb of buffers that
 *           can be pushed to FW )
 * @id Id of the HWQ among RWNX_HWQ_....
 * @size size of the queue
 * @need_processing Indicate if hwq should be processed
 * @len number of packet ready to be pushed to fw for this HW queue
 * @len_stop threshold to stop mac80211(i.e. netdev) queues. Stop queue when
 *           driver has more than @len_stop packets ready.
 * @len_start threshold to wake mac8011 queues. Wake queue when driver has
 *            less than @len_start packets ready.
 */
struct rwnx_hwq {
    struct dlist list;
    #if !WIFI_EXPAND_CREDITS
    u8 credits[CONFIG_USER_MAX];
    u8 size;
    u8 id;
    #else
    u16 credits[CONFIG_USER_MAX];
    u16 size;
    u16 id;
    #endif
    bool need_processing;
};

/**
 * enum rwnx_push_flags - Flags of pushed buffer
 *
 * @RWNX_PUSH_RETRY Pushing a buffer for retry
 * @RWNX_PUSH_IMMEDIATE Pushing a buffer without queuing it first
 */
enum rwnx_push_flags {
    RWNX_PUSH_RETRY  = BIT(0),
    RWNX_PUSH_IMMEDIATE = BIT(1),
};

/**
 * enum rwnx_txq_flags - TXQ status flag
 *
 * @RWNX_TXQ_IN_HWQ_LIST: The queue is scheduled for transmission
 * @RWNX_TXQ_STOP_FULL: No more credits for the queue
 * @RWNX_TXQ_STOP_CSA: CSA is in progress
 * @RWNX_TXQ_STOP_STA_PS: Destiniation sta is currently in power save mode
 * @RWNX_TXQ_STOP_VIF_PS: Vif owning this queue is currently in power save mode
 * @RWNX_TXQ_STOP_CHAN: Channel of this queue is not the current active channel
 * @RWNX_TXQ_STOP_MU_POS: TXQ is stopped waiting for all the buffers pushed to
 *                       fw to be confirmed
 * @RWNX_TXQ_STOP: All possible reason to have a txq stopped
 * @RWNX_TXQ_NDEV_FLOW_CTRL: associated netdev queue is currently stopped.
 *                          Note: when a TXQ is flowctrl it is NOT stopped
 */
enum rwnx_txq_flags {
    RWNX_TXQ_IN_HWQ_LIST  = BIT(0),
    RWNX_TXQ_STOP_FULL    = BIT(1),
    RWNX_TXQ_STOP_CSA     = BIT(2),
    RWNX_TXQ_STOP_STA_PS  = BIT(3),
    RWNX_TXQ_STOP_VIF_PS  = BIT(4),
    RWNX_TXQ_STOP_CHAN    = BIT(5),
    RWNX_TXQ_STOP_MU_POS  = BIT(6),
    RWNX_TXQ_STOP_TWT     = BIT(7),
    RWNX_TXQ_NDEV_FLOW_CTRL = BIT(8),
    RWNX_TXQ_STOP_NDL     = BIT(9),
    RWNX_TXQ_STOP_NOA_ADV_PS = BIT(10),
    RWNX_TXQ_STOP         = (RWNX_TXQ_STOP_FULL | RWNX_TXQ_STOP_CSA |
                             RWNX_TXQ_STOP_STA_PS | RWNX_TXQ_STOP_VIF_PS |
                             RWNX_TXQ_STOP_CHAN | RWNX_TXQ_STOP_TWT |
                             RWNX_TXQ_STOP_NDL | RWNX_TXQ_STOP_NOA_ADV_PS),
};


/**
 * struct rwnx_txq - Structure used to save information relative to
 *                   a RA/TID TX queue
 *
 * @idx: Unique index. Set to TXQ_INACTIVE if txq is not used.
 * @status: bitfield of @ref rwnx_txq_flags.
 * @credits: Available credit for the queue (i.e. number of buffers that
 *           can be pushed to FW).
 * @pkt_sent: Number of consecutive pkt sent without leaving HW queue list
 * @pkt_pushed: Number of pkt currently pending for transmission confirmation
 * @sched_list: List node for HW queue schedule list (rwnx_hwq.list)
 * @ready: List of buffers ready to push
 * @last_retry_pkt: Pointer to the last packet that is a retry.
 *                  (retry packet is stored at the beginning of @ready list)
 *                  NULL if no retry packet is queued.
 * @nb_retry: Number of retry packet queued.
 * @hwq: Pointer to the associated HW queue.
 * @sta: Pointer to the associated sta.
 * @push_limit: Number of packet to push before removing the txq from hwq list.
 *              (we always have push_limit < list_queue_len(ready))
 * @tid: TID
 * @ps_id: Index to use for Power save mode (LEGACY or UAPSD)
 * @amsdu: Pointer to rwnx_sw_txhdr of the first subframe of the A-MSDU.
 *         NULL if no A-MSDU frame is in construction.
 * @amsdu_len: Maximum size allowed for an A-MSDU. 0 means A-MSDU not allowed.
 */
struct rwnx_txq {
    u16 idx;
    u16 status;
    #if !WIFI_EXPAND_CREDITS
    s8 credits;
    s8 max_credits;
    u8 pkt_sent;
    u8 pkt_pushed[CONFIG_USER_MAX];
    u8 push_limit;
    #else
    s16 credits;
    s16 max_credits;
    u16 pkt_sent;
    u16 pkt_pushed[CONFIG_USER_MAX];
    u16 push_limit;
    #endif
    struct dlist sched_list;
    struct qlist ready;
    net_buf_tx_t *last_retry_pkt;
    int nb_retry;
    struct rwnx_hwq *hwq;
    struct rwnx_sta *sta;
    u8 tid;
    u8 ps_id;
    u8 sw_retry_cnt;
#ifdef CONFIG_RWNX_AMSDUS_TX
    struct rwnx_sw_txhdr *amsdu;
    u16 amsdu_len;
#endif /* CONFIG_RWNX_AMSDUS_TX */
#ifdef CONFIG_RWNX_MUMIMO_TX
    u8 mumimo_info;
#endif
};

struct rwnx_sta;
struct rwnx_vif;
struct rwnx_hw;
struct rwnx_sw_txhdr;
struct rwnx_tx_ctrl;
struct rwnx_tx_desc;

#ifdef CONFIG_RWNX_MUMIMO_TX
#define RWNX_TXQ_GROUP_ID(txq) ((txq)->mumimo_info & 0x3f)
#define RWNX_TXQ_POS_ID(txq)   (((txq)->mumimo_info >> 6) & 0x3)
#else
#define RWNX_TXQ_GROUP_ID(txq) 0
#define RWNX_TXQ_POS_ID(txq)   0
#endif /* CONFIG_RWNX_MUMIMO_TX */

static inline bool rwnx_txq_is_stopped(struct rwnx_txq *txq)
{
    return (txq->status & RWNX_TXQ_STOP);
}

static inline bool rwnx_txq_is_full(struct rwnx_txq *txq)
{
    return (txq->status & RWNX_TXQ_STOP_FULL);
}

static inline bool rwnx_txq_is_ps(struct rwnx_txq *txq)
{
    return (txq->status & RWNX_TXQ_STOP_STA_PS);
}

static inline bool rwnx_txq_is_scheduled(struct rwnx_txq *txq)
{
    return (txq->status & RWNX_TXQ_IN_HWQ_LIST);
}

/**
 * rwnx_txq_is_ready_for_push - Check if a TXQ is ready for push
 *
 * @txq: Pointer to TXQ
 *
 * If
 * - TX queue is not stopped (or has a push limit)
 * - and HW queue has credits
 * - and there is no buffer queued
 * then a buffer can be immediately pushed without having to queue it first
 *
 * Note: TX queue push limit is incremented as soon as a PS buffer is pushed.
 *
 * @return: True if the 3 conditions are matched; false otherwise.
 */
static inline bool rwnx_txq_is_ready_for_push(struct rwnx_txq *txq)
{
    return ((!rwnx_txq_is_stopped(txq) || txq->push_limit) &&
            txq->hwq->credits[RWNX_TXQ_POS_ID(txq)] > 0 &&
            list_queue_empty(&txq->ready));
}

/**
 * foreach_sta_txq - Macro to iterate over all TXQ of a STA in increasing
 *                   TID order
 *
 * @sta: Pointer to rwnx_sta
 * @txq: Pointer to rwnx_txq updated to the next TXQ at each iteration
 * @tid: TID updated by integer at each iteration
 * @rwnx_hw: Driver main data
 */
#define foreach_sta_txq(sta, txq, tid, rwnx_hw)                          \
    for (tid = 0, txq = rwnx_txq_sta_get(sta, 0, rwnx_hw);               \
         tid < (is_multicast_sta(sta->sta_idx) ? 1 : NX_NB_TXQ_PER_STA); \
         tid++, txq++)


/**
 * foreach_sta_txq_prio - Macro to iterate over all TXQ of a STA in
 *                        decreasing priority order
 *
 * @sta: Pointer to rwnx_sta
 * @txq: Pointer to rwnx_txq updated to the next TXQ at each iteration
 * @tid: TID updated by integer at each iteration
 * @i: Ieration count updated by integer
 * @rwnx_hw: Driver main data
 *
 * Note: For fullmac, TXQ for mgmt frame is skipped.
 */
#define foreach_sta_txq_prio(sta, txq, tid, i, rwnx_hw)                          \
    for (i = 0, tid = nx_tid_prio[0], txq = rwnx_txq_sta_get(sta, tid, rwnx_hw); \
         i < NX_NB_TID_PER_STA;                                                  \
         i++, tid = nx_tid_prio[i % NX_NB_TID_PER_STA], txq = rwnx_txq_sta_get(sta, tid, rwnx_hw))


struct rwnx_txq *rwnx_txq_sta_get(struct rwnx_sta *sta, u8 tid,
                                  struct rwnx_hw *rwnx_hw);
struct rwnx_txq *rwnx_txq_vif_get(struct rwnx_vif *vif, u8 type);

/**
 * rwnx_txq_vif_get_status - Return status bits of the VIF
 *
 * @rwnx_vif: Pointer to vif structure
 */
static inline u8 rwnx_txq_vif_get_status(struct rwnx_vif *rwnx_vif)
{
    struct rwnx_txq *txq = rwnx_txq_vif_get(rwnx_vif, 0);
    return (txq->status & (RWNX_TXQ_STOP_CHAN | RWNX_TXQ_STOP_VIF_PS));
}

void rwnx_txq_vif_init(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                       u8 status);
void rwnx_txq_vif_deinit(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif);
void rwnx_txq_sta_init(struct rwnx_hw *rwnx_hw, struct rwnx_sta *rwnx_sta,
                       u8 status);
void rwnx_txq_sta_deinit(struct rwnx_hw *rwnx_hw, struct rwnx_sta *rwnx_sta);

void rwnx_txq_unk_vif_init(struct rwnx_vif *rwnx_vif);
void rwnx_txq_unk_vif_deinit(struct rwnx_vif *rwnx_vif);
void rwnx_txq_offchan_init(struct rwnx_vif *rwnx_vif);
void rwnx_txq_offchan_deinit(struct rwnx_vif *rwnx_vif);
void rwnx_txq_tdls_vif_init(struct rwnx_vif *rwnx_vif);
void rwnx_txq_tdls_vif_deinit(struct rwnx_vif *rwnx_vif);
void rwnx_txq_tdls_sta_start(struct rwnx_vif *rwnx_vif, u16 reason,
                             struct rwnx_hw *rwnx_hw);
void rwnx_txq_tdls_sta_stop(struct rwnx_vif *rwnx_vif, u16 reason,
                            struct rwnx_hw *rwnx_hw);
void rwnx_txq_prepare(struct rwnx_hw *rwnx_hw);

void rwnx_txq_add_to_hw_list(struct rwnx_txq *txq);
void rwnx_txq_del_from_hw_list(struct rwnx_txq *txq);
void rwnx_txq_stop(struct rwnx_txq *txq, u16 reason);
void rwnx_txq_start(struct rwnx_txq *txq, u16 reason);
void rwnx_txq_vif_start(struct rwnx_vif *rwnx_vif, u16 reason,
                        struct rwnx_hw *rwnx_hw);
void rwnx_txq_vif_stop(struct rwnx_vif *rwnx_vif, u16 reason,
                       struct rwnx_hw *rwnx_hw);

void rwnx_txq_sta_start(struct rwnx_sta *rwnx_sta, u16 reason,
                        struct rwnx_hw *rwnx_hw);
void rwnx_txq_sta_stop(struct rwnx_sta *rwnx_sta, u16 reason,
                       struct rwnx_hw *rwnx_hw);
void rwnx_txq_offchan_start(struct rwnx_hw *rwnx_hw);
void rwnx_txq_sta_switch_vif(struct rwnx_sta *rwnx_sta, struct rwnx_vif *old_vif,
                             struct rwnx_vif *new_vif);
int rwnx_txq_queue_buf(net_buf_tx_t *net_buf, struct rwnx_txq *txq,
                       struct rwnx_hw *rwnx_hw,  bool retry,
                       net_buf_tx_t *skb_prev);
void rwnx_txq_confirm_any(struct rwnx_hw *rwnx_hw, struct rwnx_txq *txq,
                          struct rwnx_hwq *hwq, struct rwnx_sw_txhdr *sw_txhdr);
void rwnx_txq_drop_buf(struct rwnx_txq *txq,  net_buf_tx_t *net_buf, struct rwnx_hw *rwnx_hw, bool retry_packet);
void rwnx_hwq_init(struct rwnx_hw *rwnx_hw);
void rwnx_hwq_process(struct rwnx_hw *rwnx_hw, struct rwnx_hwq *hwq);
void rwnx_hwq_process_all(struct rwnx_hw *rwnx_hw);

#endif /* _RWNX_TXQ_H_ */
