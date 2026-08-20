/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#include "stdlib.h"
#include "hal_timer.h"
#include "bluetooth_bt_api.h"
#include "bthost_logger.h"
#include "app_ui_api.h"
#include "bluetooth_nv_mgr.h"
#include "bts_module_if.h"
#include "bts_ibrt_conn.h"
#include "bts_core_conn.h"
#include "bts_tws_conn.h"
#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#endif

#define APP_UI_SYNC_NV_NUM          (BT_DEVICE_NUM)
#define APP_UI_TWS_MAX_PACKET       (672)
#define APP_UI_PEER_BATCH_NUM       (1)
#define APP_UI_LOCAL_BATCH_NUM      (1)

typedef struct
{
    /* nv list */
    ibrt_ui_nv_info_rec     nv_list[APP_UI_SYNC_NV_NUM];
    /* ui box state */
    bud_box_state                             box_state;
    /* negotiate ui role */
    bt_ui_role_t                               ui_role;
    uint8_t                             multipoint_mode;
    bool                                    lea_support;
    /* pending conn req */
    bool                               pending_conn_req;
    bt_bdaddr_t                   pending_conn_req_addr;
    uint8_t                                    sirk[16];
    uint8_t                                     nv_role;
    uint8_t                                    connecting_dev_count;
} app_ui_share_info_t;

/* for the info may be large, so using global to avoid stack overflow */
static app_ui_share_info_t l_info;
static app_ui_share_info_t p_info;

extern bool _app_ui_change_support_max_links_ext(multipoint_mode_t mode, const bt_bdaddr_t reserved_addrs[], int reserved_count);

#if BLE_AUDIO_ENABLED
static void app_ui_generate_random_sequence(uint8_t *seq, uint8_t length)
{
    uint32_t cur_tick = hal_sys_timer_get();
    bool spare_flag = true;

    srand(cur_tick);

    for (uint8_t i = 0; i < length; i++)
    {
        seq[i] = rand() % 256;

        if (seq[i] != 0 && seq[i] != 0xff)
        {
            spare_flag = false;
        }
    }

    if (spare_flag)//all 0 or 0xff, then use the sapre plan
    {
        for (uint8_t i = 0; i < length; i++)
        {
            seq[i] = (cur_tick>>i) & 0xff;
            if (seq[i] == 0 || seq[i] == 0xff)
            {
                seq[i] = i;
            }
        }
    }

    LOG_D("TWS-SYNC:generate seq");
    DUMP8_D(seq, length);
}

static void app_ui_update_csip_sirk(uint8_t *sirk)
{
    bes_ble_aob_csip_if_refresh_sirk(sirk);
}
#endif

static bool app_ui_addr_is_exist_in_nv_list(bt_bdaddr_t *mobile_addr, ibrt_ui_nv_info_rec *nv_list)
{
    if (app_ui_is_addr_null(mobile_addr))
    {
        LOG_D("TWS-SYNC:input addr is all zero");
        return false;
    }
    for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
    {
        if (app_ui_is_addr_null(&nv_list[i].dev_record.record.bdAddr))
        {
            return false;
        }
        if (memcmp(mobile_addr, &nv_list[i].dev_record.record.bdAddr, sizeof(bt_bdaddr_t)) == 0)
        {
            LOG_D("TWS-SYNC:input addr is exist in nv_info_list");
            return true;
        }
    }
    return false;
}

static void app_ui_show_nv_record(void)
{
    nvrec_btdevicerecord *NvRecord;
    int record_num = 0;

    record_num = nv_record_get_paired_dev_list(&NvRecord);

    LOG_I("NV-MERGE:### show local record(%d) ###", record_num);

    for (int i = 0; i < record_num; i++)
    {
        ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(&NvRecord[i].record.bdAddr);

        if (link_type != MOBILE_LINK)
        {
            LOG_I("NV-MERGE:record(%d) is TWS Link", i);
            LOG_I("NV-MERGE:record addr %d: %02x:%02x:xx:xx:%02x:%02x", i, NvRecord[i].record.bdAddr.address[0],
                  NvRecord[i].record.bdAddr.address[1], NvRecord[i].record.bdAddr.address[4],
                  NvRecord[i].record.bdAddr.address[5]);
            continue;
        }

        LOG_I("NV-MERGE:record addr %d: %02x:%02x:xx:xx:%02x:%02x connected:%d", i, NvRecord[i].record.bdAddr.address[0],
              NvRecord[i].record.bdAddr.address[1], NvRecord[i].record.bdAddr.address[4],
              NvRecord[i].record.bdAddr.address[5], bts_bt_if_is_dev_link_connected(&NvRecord[i].record.bdAddr));
    }
}

static bool app_ui_get_local_nv_record(ibrt_ui_nv_info_rec *nv_list)
{
    nvrec_btdevicerecord *l_NvRecord;
    int record_num = 0;
    POSSIBLY_UNUSED uint8_t zero_addr[BD_ADDR_LEN] = {0};
    record_num = nv_record_get_paired_dev_list(&l_NvRecord);

    LOG_I("NV-MERGE:### get local record(%d) ###", record_num);

    if (record_num > 0)
    {
        uint8_t j = 0;
        for (int i = 0; i < record_num; i++)
        {
            ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(&l_NvRecord[i].record.bdAddr);
            if (!memcmp((uint8_t *)&l_NvRecord[i].record.bdAddr, zero_addr, BD_ADDR_LEN))
            {
                LOG_I("TWS-SYNC:paired dev list addr is invaild");
                continue;
            }
            if (link_type != MOBILE_LINK)
            {
                LOG_I("TWS-SYNC:paired dev list is peer tws");
                continue;
            }
            memcpy(&nv_list[j].dev_record, &l_NvRecord[i], sizeof(nvrec_btdevicerecord));
            nv_list[j].mobile_link_status = bts_bt_if_is_dev_link_connected(&l_NvRecord[i].record.bdAddr);

            LOG_I("NV-MERGE:get paired addr %d: %02x:%02x:xx:xx:%02x:%02x connected:%d", j, nv_list[j].dev_record.record.bdAddr.address[0],
                  nv_list[j].dev_record.record.bdAddr.address[1], nv_list[j].dev_record.record.bdAddr.address[4],
                  nv_list[j].dev_record.record.bdAddr.address[5], nv_list[j].mobile_link_status);

            j++;
            if (j >= APP_UI_SYNC_NV_NUM)
                break;
        }
    }
    else
    {
        return false;
    }
    return true;
}

void app_ui_nv_list_debug(ibrt_ui_nv_info_rec *nv_info)
{
    for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
    {
        LOG_D("NV-MERGE:record addr %d: %02x:%02x:xx:xx:%02x:%02x connected:%d", i, nv_info[i].dev_record.record.bdAddr.address[0],
              nv_info[i].dev_record.record.bdAddr.address[1], nv_info[i].dev_record.record.bdAddr.address[4],
              nv_info[i].dev_record.record.bdAddr.address[5], nv_info[i].mobile_link_status);
    }
}


/*
**Auxiliary function: Add the devices that meet the conditions to the result list (retain the original logic to ensure consistent filtering rules)
**Filtering rules: Empty address �� Do not add; connection status does not match �� Do not add; existing result list �� Do not add; full result list �� do not add
*/
static void app_ui_add_to_result_list(const ibrt_ui_nv_info_rec *src_list,
                          uint8_t src_index,
                          ibrt_ui_nv_info_rec *r_list,
                          uint8_t *ir,
                          bool connected_status)
{
    // 1. Index out-of-bounds check
    if (src_index >= APP_UI_SYNC_NV_NUM)
    {
        LOG_W("NV-MERGE: Source list index out of bounds (index=%d, max=%d)", src_index, APP_UI_SYNC_NV_NUM);
        return;
    }

    const ibrt_ui_nv_info_rec *curr_dev = &src_list[src_index];

    // 2. Filter out empty Bluetooth addresses
    if (app_ui_is_addr_null((bt_bdaddr_t *)&curr_dev->dev_record.record.bdAddr))
    {
        return;
    }

    // 3. Filter devices with mismatched connection statuses
    if (curr_dev->mobile_link_status != connected_status)
    {
        return;
    }

    // 4. Filter out duplicate devices in the result list
    if (app_ui_addr_is_exist_in_nv_list((bt_bdaddr_t *)&curr_dev->dev_record.record.bdAddr, r_list))
    {
        return;
    }

    // 5. Add devices when the result list is not full
    if (*ir < APP_UI_SYNC_NV_NUM)
    {
        memcpy(&r_list[*ir], curr_dev, sizeof(ibrt_ui_nv_info_rec));
        LOG_D("NV-MERGE: Device added successfully (Result index =%d, source list index =%d)", *ir, src_index);
        (*ir)++;
    }
    else
    {
        LOG_W("NV-MERGE: The result list is full (maximum capacity =%d), stop adding", APP_UI_SYNC_NV_NUM);
    }
}

/*
Batch process the devices and add them to the result list
* @param src_list Source device list
* @param curr_idx Source list Current processing index (pointer)
* @param batch_size the maximum processing quantity of this batch
* @param is_connected whether it handles connected devices
* @param result_list Result list
* @param result_idx result list Current index (pointer)
* @return Whether all eligible devices in the source list have been processed
*/
static bool process_batch(ibrt_ui_nv_info_rec *src_list,
                         uint8_t *curr_idx,
                         uint8_t batch_size,
                         bool is_connected,
                         ibrt_ui_nv_info_rec *result_list,
                         uint8_t *result_idx)
{
    if (src_list == NULL || curr_idx == NULL || result_idx == NULL)
    {
        return true;
    }

    uint8_t processed = 0;
    // Process this batch of equipment until the batch size is reached or the source list ends or the result list is full
    while (*curr_idx < APP_UI_SYNC_NV_NUM &&
           processed < batch_size &&
           *result_idx < APP_UI_SYNC_NV_NUM)
    {
        app_ui_add_to_result_list(src_list, *curr_idx, result_list, result_idx, is_connected);
        (*curr_idx)++;
        processed++;
    }

   // Return whether all devices in the source list have been processed
    return *curr_idx >= APP_UI_SYNC_NV_NUM;
}


/**
 * General log printing: Output original list information (reduce duplicate code)
 */
static void print_original_list(const char *list_name, const ibrt_ui_nv_info_rec *list)
{
    if (list == NULL || list_name == NULL)
    {
        LOG_E("NV-MERGE: List print parameter invalid ");
        return;
    }
    LOG_D("NV-MERGE: original %s:", list_name);
    app_ui_nv_list_debug((ibrt_ui_nv_info_rec *)list);
}

// -----------------------------------------------------------------------------
// Option 1: p_list priority processing (original logic retained, structure aligned)
// Sequence: p_list connected �� l_list connected �� p_list unconnected �� l_list unconnected
// -----------------------------------------------------------------------------
void app_ui_merge_nv_info_scheme1(ibrt_ui_nv_info_rec *p_list,
                                  ibrt_ui_nv_info_rec *l_list,
                                  ibrt_ui_nv_info_rec *r_list,
                                  bool is_peer_first)
{
    if (p_list == NULL || l_list == NULL)
    {
        LOG_E("NV-MERGE[Scheme 1]: The input list is empty, terminate the merge ");
        return;
    }

    uint8_t result_idx = 0;
    LOG_I("\n=====================================");
    LOG_I("NV-MERGE[Scheme 1]: Start merging (p_list priority) ");
    LOG_I("=====================================");

    print_original_list("p_list", p_list);
    print_original_list("l_list", l_list);

    if (is_peer_first)
    {
        // 1. Handle that p_list is connected
        LOG_D("NV-MERGE[Scheme 1]: handle p_list connected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(p_list, i, r_list, &result_idx, true);
        }

        // 2. Handle the connection of l_list
        LOG_D("NV-MERGE[Scheme 1]: Handle l_list connected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(l_list, i, r_list, &result_idx, true);
        }

        // 3. Handle that p_list is not connected
        LOG_D("NV-MERGE[Scheme 1]: Handle p_list unconnected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(p_list, i, r_list, &result_idx, false);
        }

        // 4. Handle the unconnected l_list
        LOG_D("NV-MERGE[Scheme 1]: Handle l_list unconnected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(l_list, i, r_list, &result_idx, false);
        }
    }
    else
    {
        // 1. Handle the connection of l_list
        LOG_D("NV-MERGE[Scheme 2]: Handle l_list connected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(l_list, i, r_list, &result_idx, true);
        }

        // 2. Handle that p_list is connected
        LOG_D("NV-MERGE[Scheme 2]: handle p_list connected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(p_list, i, r_list, &result_idx, true);
        }

        // 3. Handle the unconnected l_list
        LOG_D("NV-MERGE[Scheme 2]: Handle l_list unconnected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(l_list, i, r_list, &result_idx, false);
        }

        // 4. Handle p_list unconnected
        LOG_D("NV-MERGE[Scheme 2]: Handle p_list unconnected devices ");
        for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
        {
            app_ui_add_to_result_list(p_list, i, r_list, &result_idx, false);
        }
    }

    LOG_D("=====================================");
    LOG_D("NV-MERGE[Scheme 1]: merge completed (total %d devices) ", result_idx);
    LOG_D("NV-MERGE[Scheme 1]: Merge result :");
    app_ui_nv_list_debug(r_list);
    LOG_D("=====================================\n");
}

static bool process_batch_ext(ibrt_ui_nv_info_rec *src_list,
                                     uint8_t *src_idx,
                                     bool *src_done,
                                     ibrt_ui_nv_info_rec *dst_list,
                                     uint8_t *dst_idx,
                                     bool *dst_done,
                                     ibrt_ui_nv_info_rec *result_list,
                                     uint8_t *result_idx,
                                     bool is_process_conncetd)
{

    if (!*src_done)
    {
        LOG_D("NV-MERGE[Scheme 2]: peer_list takes N=%d unconnected devices (current starting index =%d)",
             APP_UI_PEER_BATCH_NUM, *src_idx);
        *src_done = process_batch(src_list, src_idx,
                                  APP_UI_PEER_BATCH_NUM, is_process_conncetd,
                                  result_list, result_idx);
        if (*src_done)
        {
            LOG_D("NV-MERGE[Scheme 2]: peer_list has been traversed and the unconnected phase is no longer processed");
        }
    }

    if (*result_idx >= APP_UI_SYNC_NV_NUM)
    {
        LOG_W("NV-MERGE[Scheme 2]: The result list is full. Exit the unconnected phase prematurely");
        return true;
    }

    if (!*dst_done)
    {
        LOG_D("NV-MERGE[Scheme 2]: local_list takes K=%d unconnected devices (current starting index =%d)",
             APP_UI_LOCAL_BATCH_NUM, *dst_idx);
        *dst_done = process_batch(dst_list, dst_idx,
                                   APP_UI_LOCAL_BATCH_NUM, is_process_conncetd,
                                   result_list, result_idx);
        if (*dst_done)
        {
            LOG_D("NV-MERGE[Scheme 2]: local_list has been traversed and the unconnected phase is no longer processed");
        }
    }

    return false;
}

// -----------------------------------------------------------------------------
// Scheme 2: N+K Batch Alternating Processing (Optimized Version)
//The core logic is consistent with the original scheme, and repetitive code is reduced through function encapsulation
// -----------------------------------------------------------------------------
void app_ui_merge_nv_info_scheme2(ibrt_ui_nv_info_rec *peer_list,
                                  ibrt_ui_nv_info_rec *local_list,
                                  ibrt_ui_nv_info_rec *result_list,
                                  bool is_peer_first)
{
    // Parameter legitimacy check
    if (peer_list == NULL || local_list == NULL)
    {
        LOG_E("NV-MERGE[Scheme 2]: The input list is empty, terminate the merge ");
        return;
    }

    // Configure validity checks (to avoid infinite loops caused by 0 batches)
    if (APP_UI_PEER_BATCH_NUM == 0 && APP_UI_LOCAL_BATCH_NUM == 0)
    {
        LOG_E("NV-MERGE[Scheme 2]: both N and K are 0, batch alternation is not possible, terminate the merge ");
        return;
    }

    // Initialize the index variable
    uint8_t result_idx = 0;           // Current index of the result list
    uint8_t peer_idx = 0;             // The peer list is currently processing the index
    uint8_t local_idx = 0;            // The current processing index of the local list

    // Log output initialization information
    LOG_D("\n=====================================");
    LOG_D("NV-MERGE[Scheme 2]: Start merging (alternating N+K batches) ");
    LOG_D("NV-MERGE[Scheme 2]: Configuration: N=%d (peer batch), K=%d (local batch)",
          APP_UI_PEER_BATCH_NUM, APP_UI_LOCAL_BATCH_NUM);
    LOG_D("=====================================");

    print_original_list("peer_list", peer_list);
    print_original_list("local_list", local_list);

    // -------------------------- Phase One: Handle all connected devices (priority) --------------------------
    LOG_D("NV-MERGE[Scheme 2]: Enter the connected device processing stage ");
    bool peer_connected_done = false;
    bool local_connected_done = false;

    while (!(peer_connected_done && local_connected_done) && result_idx < APP_UI_SYNC_NV_NUM)
    {
        if (is_peer_first)
        {
            process_batch_ext(peer_list, &peer_idx,&peer_connected_done, local_list, &local_idx,&local_connected_done,result_list, &result_idx,true);
        }
        else
        {
            process_batch_ext(local_list, &local_idx,&local_connected_done,peer_list, &peer_idx,&peer_connected_done,result_list, &result_idx,true);
        }
    }

    // -------------------------- Phase Two: Handle all unconnected devices --------------------------
    if (result_idx < APP_UI_SYNC_NV_NUM)
    {
        LOG_D("NV-MERGE[Scheme 2]: Enter the unconnected device processing stage ");
        bool peer_disconnected_done = false;
        bool local_disconnected_done = false;

        // Reset the index and traverse the unconnected devices again
        peer_idx = 0;
        local_idx = 0;

        while (!(peer_disconnected_done && local_disconnected_done) && result_idx < APP_UI_SYNC_NV_NUM)
        {
            if (is_peer_first)
            {
                process_batch_ext(peer_list, &peer_idx,&peer_connected_done, local_list, &local_idx,&local_connected_done,result_list, &result_idx,false);
            }
            else
            {
                process_batch_ext(local_list, &local_idx,&local_connected_done,peer_list, &peer_idx,&peer_connected_done,result_list, &result_idx,false);
            }
        }
    }
    else
    {
        LOG_W("NV-MERGE[Scheme 2]: The result list is full, skip the processing stage of unconnected devices ");
    }

    // -------------------------- Print the merge result --------------------------
    LOG_D("=====================================");
    LOG_D("NV-MERGE[Scheme 2]: merge completed (total %d devices) ", result_idx);
    LOG_D("NV-MERGE[Scheme 2]: Merge result :");
    app_ui_nv_list_debug(result_list);
    LOG_D("=====================================\n");
}

static ibrt_ui_nv_info_rec* app_ui_get_addr_match_rec_in_nv_list(bt_bdaddr_t *addr, ibrt_ui_nv_info_rec *list)
{
    if (app_ui_is_addr_null(addr) || list == NULL)
    {
        return NULL;
    }

    for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
    {
        ibrt_ui_nv_info_rec *rec = &list[i];
        if (!app_ui_is_addr_null(&rec->dev_record.record.bdAddr) &&
            memcmp(addr, &rec->dev_record.record.bdAddr, sizeof(rec->dev_record.record.bdAddr)) == 0)
        {
            return rec;
        }
    }
    return NULL;
}

void app_ui_record_local_mobile_status(ibrt_ui_nv_info_rec *merge_list, ibrt_ui_nv_info_rec *local_list)
{
    if (merge_list == NULL || local_list == NULL)
    {
        LOG_E("NV-MERGE: merge_list or local_list is NULL!");
        return;
    }

    for (uint8_t i = 0; i < APP_UI_SYNC_NV_NUM; i++)
    {
        ibrt_ui_nv_info_rec *merge_rec = &merge_list[i];

        if (app_ui_is_addr_null(&merge_rec->dev_record.record.bdAddr))
        {
            continue;
        }

        ibrt_ui_nv_info_rec *local_rec = app_ui_get_addr_match_rec_in_nv_list(&merge_rec->dev_record.record.bdAddr, local_list);

        if (local_rec != NULL)
        {
            merge_rec->mobile_link_status = local_rec->mobile_link_status;
            LOG_D("NV-MERGE: match addr, update mobile_link_status to %d", merge_rec->mobile_link_status);
        }
        else
        {
            merge_rec->mobile_link_status = 0;
            LOG_D("NV-MERGE: no match addr, set mobile_link_status to 0");
        }
    }
}

void app_ui_merge_nv_info(ibrt_ui_nv_info_rec *p_list, ibrt_ui_nv_info_rec *l_list, ibrt_ui_nv_info_rec *r_list,bta_tws_nv_merge_scheme_t Scheme)
{
   switch (Scheme)
   {
        case BTA_TWS_NV_MERGE_LOCAL_FIRST:
            app_ui_merge_nv_info_scheme1(p_list,l_list,r_list,false);
            break;
        case BTA_TWS_NV_MERGE_PEER_FIRST:
            app_ui_merge_nv_info_scheme1(p_list,l_list,r_list,true);
            break;
        case BTA_TWS_NV_MERGE_MIX_LOCAL_FIRST:
            app_ui_merge_nv_info_scheme2(p_list,l_list,r_list,false);
            break;
        case BTA_TWS_NV_MERGE_MIX_PEER_FIRST:
            app_ui_merge_nv_info_scheme2(p_list,l_list,r_list,true);
            break;
        default:
            break;
   }
}

static bool app_ui_nv_record_equal(ibrt_ui_nv_info_rec *ra, ibrt_ui_nv_info_rec *rb)
{
    for (int i = 0; i < APP_UI_SYNC_NV_NUM; i++) {
        uint8_t *addr_a = (uint8_t *)&ra[i].dev_record.record.bdAddr;
        uint8_t *addr_b = (uint8_t *)&rb[i].dev_record.record.bdAddr;
        if (memcmp(addr_a, addr_b, sizeof(bt_bdaddr_t))) {
            return false;
        }
    }
    return true;
}

static void app_ui_update_nv_record(ibrt_ui_nv_info_rec *nv_list)
{
    for (int idx = 0; idx < APP_UI_SYNC_NV_NUM; idx++)
    {
        int i = APP_UI_SYNC_NV_NUM - 1 - idx;
        if (app_ui_is_addr_null(&nv_list[i].dev_record.record.bdAddr))
        {
            LOG_D("NV-MERGE:addr is all zero, skip, %d", i);
            continue;
        }
        LOG_I("NV-MERGE:update addr %d: %02x:%02x:xx:xx:%02x:%02x connected:%d", i, nv_list[i].dev_record.record.bdAddr.address[0],
              nv_list[i].dev_record.record.bdAddr.address[1], nv_list[i].dev_record.record.bdAddr.address[4],
              nv_list[i].dev_record.record.bdAddr.address[5], nv_list[i].mobile_link_status);

        bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_UPD_SHARE_DEV_INFO, (void *)&nv_list[i].dev_record);
    }

    nv_record_all_ddbrec_print();
}

static void app_ui_get_latest_local_box_state(bud_box_state *box_state)
{
    *box_state = app_ui_get_local_box_state();
}

static void app_ui_update_ui_role_from_box_state(bud_box_state l_box_state, bud_box_state p_box_state)
{
    LOG_I("TWS-SYNC:local & peer box state = %s, %s",
          app_ui_box_state_to_string(l_box_state),
          app_ui_box_state_to_string(p_box_state));

    bt_ui_role_t init_role = bts_tws_if_is_nv_master() ? BT_IBRT_MASTER : BT_IBRT_SLAVE;

    if ((l_box_state == IBRT_BOX_UNKNOWN) || (l_box_state == IBRT_IN_BOX_CLOSED))
    {
        LOG_D("TWS-SYNC:warning, local box state is invalid");
        goto set_role;
    }

    if ((p_box_state == IBRT_BOX_UNKNOWN) || (p_box_state == IBRT_IN_BOX_CLOSED))
    {
        LOG_D("TWS-SYNC:warning, peer box state is invalid");
        goto set_role;
    }

    switch (l_box_state)
    {
        case IBRT_IN_BOX_OPEN:
            if (p_box_state != IBRT_IN_BOX_OPEN)
            {
                init_role = BT_IBRT_SLAVE;
            }
            break;
        case IBRT_OUT_BOX:
            if (p_box_state == IBRT_IN_BOX_OPEN)
            {
                init_role = BT_IBRT_MASTER;
            }
            else if (p_box_state == IBRT_OUT_BOX_WEARED)
            {
                init_role = BT_IBRT_SLAVE;
            }
            break;
        case IBRT_OUT_BOX_WEARED:
            if (p_box_state != IBRT_OUT_BOX_WEARED)
            {
                init_role = BT_IBRT_MASTER;
            }
            break;
        default:
            break;
    }

set_role:
    bts_core_set_ui_role(init_role);
}

static void app_ui_negotiate_ui_role(app_ui_share_info_t *p__info, app_ui_share_info_t *l__info, app_ui_share_info_t *r__info)
{
    uint8_t p_connect_cnt = 0;
    uint8_t l_connect_cnt = 0;
    bt_ui_role_t curr_role;

    if (l__info->pending_conn_req) {
        l_connect_cnt = 1;
    }

    if (p__info->pending_conn_req) {
        p_connect_cnt = 1;
    }

    for (int i = 0; i < APP_UI_SYNC_NV_NUM; i++)
    {
        if (r__info->nv_list[i].mobile_link_status)
        {
            for (uint8_t j = 0; j < APP_UI_SYNC_NV_NUM; j++)
            {
                if (p__info->nv_list[j].mobile_link_status)
                {
                    if (memcmp(&r__info->nv_list[i].dev_record.record.bdAddr,
                               &p__info->nv_list[j].dev_record.record.bdAddr, sizeof(bt_bdaddr_t)) == 0)
                    {
                        p_connect_cnt++;
                    }
                }
                if (l__info->nv_list[j].mobile_link_status)
                {
                    if (memcmp(&r__info->nv_list[i].dev_record.record.bdAddr,
                               &l__info->nv_list[j].dev_record.record.bdAddr, sizeof(bt_bdaddr_t)) == 0)
                    {
                        l_connect_cnt++;
                    }
                }
            }
        }
    }

    LOG_I("TWS-SYNC:negotiate role: l_cnt:%d l_connecting_cnt:%d,p_cnt:%d,p_connecting_cnt:%d", \
    l_connect_cnt, p_connect_cnt,l__info->connecting_dev_count,p__info->connecting_dev_count);


    int ui_role = 0;
    ui_role = (l_connect_cnt > p_connect_cnt) ? BT_IBRT_MASTER :
          (l_connect_cnt < p_connect_cnt) ? BT_IBRT_SLAVE :
          (l__info->connecting_dev_count > p__info->connecting_dev_count) ? BT_IBRT_MASTER :
          (l__info->connecting_dev_count < p__info->connecting_dev_count) ? BT_IBRT_SLAVE : -1;

    if (ui_role != -1)
    {
        bts_core_set_ui_role(ui_role);
    }
    else
    {
        app_ui_update_ui_role_from_box_state(l__info->box_state, p__info->box_state);
    }

    curr_role = bts_core_get_ui_role();

    if (curr_role == BT_IBRT_MASTER)
    {
        r__info->ui_role = BT_IBRT_SLAVE;
    }
    else
    {
        r__info->ui_role = BT_IBRT_MASTER;
    }
}

static void app_ui_negotiate_mode(uint8_t l_multi_support, bool l_lea_support, uint8_t p_multi_support, bool p_lea_support)
{
    if (l_multi_support != p_multi_support || l_lea_support != p_lea_support)
    {
        LOG_I("TWS-SYNC: multipoint/lea mismatch, P %d %d, L %d %d", p_multi_support, p_lea_support, l_multi_support, l_lea_support);
        if (bts_core_get_ui_role() == BT_IBRT_SLAVE)
        {
            _app_ui_change_support_max_links_ext((multipoint_mode_t)p_multi_support,NULL,0);
        }
    }
    else
    {
        LOG_I("TWS-SYNC: mode match: multi %d, lea %d", l_multi_support, l_lea_support);
    }
}

static void app_ui_update_incoming_conn_req_hdl(app_ui_share_info_t *l__info)
{
    bt_ui_role_t curr_role = bts_core_get_ui_role();

    LOG_I("incoming conn req: L=%d", l__info->pending_conn_req);

    if (curr_role == BT_IBRT_SLAVE && l__info->pending_conn_req) {
        app_ui_clr_pending_incoming_conn_req();
    }
}

void app_ui_share_info_callback(void)
{
    uint16_t info_size = sizeof(app_ui_share_info_t);

    /* reset local info */
    memset(&l_info, 0, sizeof(app_ui_share_info_t));

    /* prepare box state info */
    app_ui_get_latest_local_box_state(&l_info.box_state);

    /* remap nvrecord */
    app_ui_map_valid_device2nvrecord();

    /* prepare nv record info */
    app_ui_get_local_nv_record(l_info.nv_list);

    l_info.multipoint_mode = app_ui_support_max_links();

    l_info.lea_support = app_ui_support_bleaudio();
    l_info.connecting_dev_count = bts_bt_if_get_dev_acl_connecting_count();
    l_info.nv_role = bts_tws_if_get_nv_role();
    LOG_I("nv_role:%d",l_info.nv_role);
    /* prepare pending conn req info */
    if (app_ui_pending_conn_req_list_size()) {
        l_info.pending_conn_req = true;
        app_ui_get_from_pending_list((bt_bdaddr_t *)&l_info.pending_conn_req_addr.address[0]);
    }

#if BLE_AUDIO_ENABLED
    if (!bes_ble_aob_csip_sirk_already_refreshed())
    {
        /* generate random sequence */
        app_ui_generate_random_sequence(l_info.sirk, 16);
        /* update loacl sirk value */
        app_ui_update_csip_sirk(l_info.sirk);
    }
    else
    {
        bes_ble_aob_csip_if_get_sirk(l_info.sirk);
    }
#endif

    RUNTIME_ASSERT(info_size < APP_UI_TWS_MAX_PACKET, "pls check info struct size:%d, record_num:%d", info_size, APP_UI_SYNC_NV_NUM);

    app_ibrt_conn_sync_info((uint8_t*)&l_info, sizeof(app_ui_share_info_t));
}

uint8_t app_ui_get_all_sides_connected_dev_count()
{
    uint8_t all_connected_count = bts_bt_if_get_dev_acl_connected_count();

    if (bts_tws_if_is_tws_link_connected() == false)
    {
        LOG_I("tws is not connected,curr_connected_count:%d",all_connected_count);
    }
    else
    {
        uint8_t p_connect_cnt = 0;
        uint8_t l_connect_cnt = 0;

        if (l_info.pending_conn_req)
        {
            l_connect_cnt = 1;
        }

        if (p_info.pending_conn_req)
        {
            p_connect_cnt = 1;
        }

        for (uint8_t j = 0; j < APP_UI_SYNC_NV_NUM; j++)
        {
            if (p_info.nv_list[j].mobile_link_status)
            {
                p_connect_cnt++;
            }
            if (l_info.nv_list[j].mobile_link_status)
            {
                l_connect_cnt++;
            }
        }
        LOG_I("l_connected:%d,p_connected:%d",l_connect_cnt,p_connect_cnt);
        all_connected_count = (l_connect_cnt + p_connect_cnt);
    }

    return all_connected_count;
}


void app_ui_sync_info_cb_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    app_ui_share_info_t merged_info;
    auto cfg = app_ui_get_config();
#if BLE_AUDIO_ENABLED
    uint8_t l_sirk[16] = {0};
#endif

    memcpy(&p_info, p_buff, length);
    LOG_D("TWS-SYNC:length %d, p_sync_info size %d", length, sizeof(app_ui_share_info_t));

    if (p_info.nv_role == bts_tws_if_get_nv_role())
    {
        LOG_I("input addr erro,disconnect the tws link");
        bts_tws_if_disconnect_acl_link();
        return;
    }

    /* reset merged info */
    memset(&merged_info, 0, sizeof(app_ui_share_info_t));

    /* reset local info */
    memset(&l_info, 0, sizeof(app_ui_share_info_t));

    /* prepare box state info */
    app_ui_get_latest_local_box_state(&l_info.box_state);

    app_ui_set_peer_box_state(p_info.box_state);

    l_info.connecting_dev_count = bts_bt_if_get_dev_acl_connecting_count();
    /* remap nvrecord */
    app_ui_map_valid_device2nvrecord();

    /* prepare nv record info */
    app_ui_get_local_nv_record(l_info.nv_list);

    /* prepare pending conn req info */
    if (app_ui_pending_conn_req_list_size()) {
        l_info.pending_conn_req = true;
        app_ui_get_from_pending_list((bt_bdaddr_t *)&l_info.pending_conn_req_addr.address[0]);
        memcpy((uint8_t *)&merged_info.pending_conn_req_addr.address[0],
            (uint8_t *)&l_info.pending_conn_req_addr.address[0], sizeof(bt_bdaddr_t));
    }

    /* merge nv record info */
    app_ui_merge_nv_info(p_info.nv_list, l_info.nv_list, merged_info.nv_list,cfg->merge_nv_scheme);

    /* negotiate ui role */
    app_ui_negotiate_ui_role(&p_info, &l_info, &merged_info);

    app_ui_record_local_mobile_status(merged_info.nv_list,l_info.nv_list);

    merged_info.multipoint_mode = app_ui_support_max_links();

    merged_info.lea_support = app_ui_support_bleaudio();

    merged_info.box_state = l_info.box_state;

    app_ui_negotiate_mode(merged_info.multipoint_mode, merged_info.lea_support, p_info.multipoint_mode, p_info.lea_support);

    /* negotiate incoming conn req */
    app_ui_update_incoming_conn_req_hdl(&l_info);

#if BLE_AUDIO_ENABLED
    /* update loacl sirk by peer sirk value */
    bes_ble_aob_csip_if_get_sirk(l_sirk);
    if (memcmp(l_sirk, p_info.sirk, 16))
    {
        app_ui_update_csip_sirk(p_info.sirk);
    }
#endif

    app_ibrt_conn_sync_info_rsp(rsp_seq, (uint8_t *)&merged_info, sizeof(app_ui_share_info_t));

    if (!app_ui_nv_record_equal(l_info.nv_list, merged_info.nv_list)) {
        app_ui_update_nv_record(merged_info.nv_list);
    } else {
        LOG_D("NV-MERGE:no need update nvrecord");
    }

    bts_tws_conn_send_share_info_complete_evt();

    app_ui_show_nv_record();
}

void app_ui_sync_info_cb_rsp_handler(uint8_t *p_buff, uint16_t length)
{
    memcpy(&p_info, p_buff, length);

    app_ui_set_peer_box_state(p_info.box_state);
    /* update ui role */
    bts_core_set_ui_role(p_info.ui_role);

    app_ui_negotiate_mode(l_info.multipoint_mode, l_info.lea_support, p_info.multipoint_mode, p_info.lea_support);

    app_ui_update_incoming_conn_req_hdl(&l_info);

    LOG_D("NV-MERGE:### print record list result ###");
    app_ui_nv_list_debug(p_info.nv_list);

    if (!app_ui_nv_record_equal(l_info.nv_list, p_info.nv_list)) {
        app_ui_update_nv_record(p_info.nv_list);
    } else {
        LOG_D("NV-MERGE:no need update nvrecord");
    }

    bts_tws_conn_send_share_info_complete_evt();

    app_ui_show_nv_record();
}

void app_ui_sync_info_cb_rsp_timeout_handler(uint8_t *p_buff, uint16_t length)
{
    LOG_I("TWS-SYNC:sync_info_timeout");
    bts_tws_conn_send_share_info_complete_evt();
}

bool app_ui_sync_info_get_local_pending_req()
{
    return l_info.pending_conn_req;
}

bool app_ui_sync_info_get_peer_pending_req()
{
    return p_info.pending_conn_req;
}

bt_bdaddr_t *app_ui_sync_info_get_local_pending_addr(void)
{
    return &l_info.pending_conn_req_addr;
}

bt_bdaddr_t * app_ui_sync_info_get_peer_pending_addr(void)
{
    return &p_info.pending_conn_req_addr;
}


