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

#ifndef _CFGRWNX_H_
#define _CFGRWNX_H_

#include "cfgrwnx_msg.h"

struct cfgrwnx_msg_hdr;

/// Bitfields to compose link status
#define CFGRWNX_LINK_MSG_PENDING_CNT_MSK     (0x7FFFFFFF)
#define CFGRWNX_LINK_CLOSE                   (1<<31)

/// Structure containing parameters to establish link with CFGRWNX
struct cfgrwnx_link
{
    /// Queue to get response from CFGRWNX task
    rtos_queue queue;
    /// Mutex to avoid preemption when get response
    rtos_mutex mutex;
    /// Semaphore to wait for pending messages done (including cmds and events)
    rtos_semaphore sem;
    /// Retry event list
    struct qlist retry_list;
    /// Socket for CFGRWNX to send events
    int sock_send;
    /// Socket to receive events from CFGRWNX
    int sock_recv;
    /// Link status, contain the pending message count
    u32 link_status;
};

#ifdef CONFIG_RWNX_IEEE80211R
/**
 * struct cfgrwnx_update_ft_ies_params - FT IE Information
 *
 * This structure provides information needed to update the fast transition IE
 *
 * @md: The Mobility Domain ID, 2 Octet value
 * @ie: Fast Transition IEs
 * @ie_len: Length of ft_ie in octets
 */
struct cfgrwnx_update_ft_ies_params {
    u16 md;
    const u8 *ie;
    size_t ie_len;
};
#endif /* CONFIG_RWNX_IEEE80211R */

/**
 ***************************************************************************************
 * Event callbacks
****************************************************************************************
*/

void cfgrwnx_send_scan_start(struct rwnx_vif *rwnx_vif);

void cfgrwnx_send_scan_done(struct rwnx_vif *rwnx_vif,
                            bool aborted, u8 status);

void cfgrwnx_inform_scan_result(struct rwnx_vif *rwnx_vif,
                                int freq, s8 rssi,
                                const u8 *frame, size_t length);

void cfgrwnx_connect_result(struct rwnx_vif *rwnx_vif,
                            const u8 *bssid, int freq,
                            const u8 *req_ie, size_t req_ie_len,
                            const u8 *resp_ie, size_t resp_ie_len,
                            u16 status);

void cfgrwnx_send_disconnected(struct rwnx_vif *rwnx_vif,
                               u16 reason, bool locally_generated);

void cfgrwnx_send_mic_failure(struct rwnx_vif *rwnx_vif,
                              struct mac_addr *addr,
                              bool ga, u8 key_idx);

void cfgrwnx_mgmt_tx_status(struct rwnx_vif *rwnx_vif,
                            const u8 *frame, size_t length,
                            bool acked, u8 user_id);

void cfgrwnx_rx_mgmt(struct rwnx_vif *rwnx_vif,
                     int freq, s8 sig_dbm,
                     const u8 *frame, size_t length);

void cfgrwnx_rx_unprot_mlme_mgmt(struct rwnx_vif *rwnx_vif,
                                 const u8 *frame, size_t length);

int cfgrwnx_external_auth_request(struct rwnx_vif *rwnx_vif,
                                  struct mac_addr *bssid,
                                  struct mac_ssid *ssid,
                                  u32 key_mgmt_suite);
#ifdef CONFIG_RWNX_CSA
int cfgrwnx_ch_switch_started_notify(struct rwnx_vif *rwnx_vif,
                                     struct mac_chan_op *chan, u8 count);
int cfgrwnx_ch_switch_notify(struct rwnx_vif *rwnx_vif, struct mac_chan_op *chan);
#endif // CONFIG_RWNX_CSA

int cfgrwnx_send_remain_on_channel(struct rwnx_vif *rwnx_vif, int freq, int duration);
int cfgrwnx_send_remain_on_channel_exp(struct rwnx_vif *rwnx_vif, int freq, int duration);

int cfgrwnx_send_probe_status(struct rwnx_vif *rwnx_vif, struct mac_addr *addr, bool client_present);
int cfgrwnx_send_pktloss_notify(struct rwnx_vif *rwnx_vif, const uint8 *peer,
                                uint32 tx_pktloss);

#ifdef CONFIG_RWNX_RADAR
int cfgrwnx_send_cac_event(struct rwnx_vif *rwnx_vif, struct mac_chan_op *chanop,
                           enum cfgrwnx_radar_event_type event_type);
int cfgrwnx_send_radar_detected_event(struct rwnx_vif *rwnx_vif, struct mac_chan_op *chanop);
#endif /* CONFIG_RWNX_RADAR */

#ifdef WIFI_NAN_SUPPORT
void cfgrwnx_nan_dw_event(struct rwnx_vif *rwnx_vif, uint8_t dw_status);
#endif /* WIFI_NAN_SUPPORT */

/**
 ****************************************************************************************
 * @brief Convert the response status to a valid error code.
 *
 * @param[in]     status
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_get_err(u32 status);

/**
 ****************************************************************************************
 * @brief Send a command to the CFGRWNX task and get the response.
 *
 * @param[in]     cmd    Pointer to the command header (followed by the parameters)
 * @param[in,out] resp   Pointer to the response header (followed by the space for the
 *                       response parameters). This parameter can be set to NULL if no
 *                       response is expected.
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_cmd_send(struct cfgrwnx_msg_hdr *cmd,
                     struct cfgrwnx_msg_hdr *resp);

/**
 ****************************************************************************************
 * @brief Send a CFGRWNX event to the specified socket
 *
 * Event will be entirely copied to the socket so memory pointed by msg can be re-used
 * after calling this function.
 *
 * @param[in] msg_hdr  Pointer on the header of the event to send.
 * @param[in] sock     Socket to send CFGRWNX events
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_event_send(struct cfgrwnx_msg_hdr *msg_hdr, int sock);

/**
 ****************************************************************************************
 * @brief Wait until new event is available.
 *
 * This function is blocking until a new event is sent by the CNTRL task on the
 * specified link.
 * This function is used to get the event ID and length without consuming it and
 * then @ref cfgrwnx_event_get can be called with a buffer big enough to retrieve
 * the complete event or @ref cfgrwnx_event_discard to discard it.
 *
 * @param[in]  link     Link with CNTRL task to use
 * @param[out] msg_hdr  Event header
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_event_peek_header(struct cfgrwnx_link *link,
                              struct cfgrwnx_msg_hdr *msg_hdr);

/**
 ****************************************************************************************
 * @brief Read oldest event available
 *
 * This function doesn't wait and it is meant to be called after @ref
 * cfgrwnx_event_peek_header once the event ID and length are known.
 *
 * @param[in]  link   Link with CNTRL task to use
 * @param[out] event  Event buffer
 * @param[in]  len    Length, in bytes, of the @p event buffer
 *
 * @return Number of bytes written on success and < 0 if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_event_get(struct cfgrwnx_link *link, void *event, size_t len);

/**
 ****************************************************************************************
 * @brief Discard oldest event available.
 *
 * This function doesn't wait and it is meant to be called after @ref
 * cfgrwnx_event_peek_header once the event ID is known.
 *
 * @param[in] link     Link with CNTRL task to use
 * @param[in] msg_hdr  Event header from @ref rwnx_cntrl_cfgrwnx_event_peek_header
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_event_discard(struct cfgrwnx_link *link,
                          struct cfgrwnx_msg_hdr *msg_hdr);

/**
 ****************************************************************************************
 * @brief Create the message task and queue for CFGRWNX messages.
 *
 * @return 0 on success and negative if error occurred.
 ****************************************************************************************
 */
int cfgrwnx_init(void);

/**
 ****************************************************************************************
 * @brief Open a link to communicate with CFGRWNX task.
 *
 * Supplicant or Application can send cmd messages to CFGRWNX task, wait response
 * and asynchronous events.
 *
 * @return Pointer to an initialized cfgrwnx_link struct, and NULL if error occurred.
 ****************************************************************************************
 */
struct cfgrwnx_link *cfgrwnx_link_open(void);

/**
 ****************************************************************************************
 * @brief Close a link to communicate with CFGRWNX task.
 *
 * @return void
 ****************************************************************************************
 */
void cfgrwnx_link_close(struct cfgrwnx_link *close_link);

/**
 ****************************************************************************************
 * @brief Flush CFGRWNX messages on the message queue.
 *
 * @return void
 ****************************************************************************************
 */
void cfgrwnx_msg_drain(void);

/**
 ****************************************************************************************
 * @brief Close the existed link and delete the message task and message queue.
 *
 * @return void
 ****************************************************************************************
 */
void cfgrwnx_deinit(void);

#endif /* _CFGRWNX_H_ */
