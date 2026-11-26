#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "wifi_linkinfo.h"
#include "bwifi_interface.h"
#include "eshell.h"
#if (NET_TX_HEAP_LIMIT > 0)
#include "net_memory.h"
#endif
#include "net_debug.h"
#include "net_misc.h"
#ifdef WIFI_BT_COEX_SUPPORT
#include "coex_bt_def.h"
#endif
#ifdef ADHOC_MODE_SUPPORT
#include "wifi_adhoc.h"
#endif
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#ifdef WIFI_LP_DBG_INFO
#include "hal_timer.h"
#endif
#ifdef __STA_AUX_SUPPORT__
#include "bwifi_sta_aux.h"
#endif

#ifndef WIFI_LINKINFO_PRINT_INTV
#define WIFI_LINKINFO_PRINT_INTV 10
#endif

static osSemaphoreId_t linkinfo_wait_sema = NULL;
static osSemaphoreId_t linkinfo_teminate_sema = NULL;
static osThreadId linkinfo_thread_id = NULL;
static uint8_t linkinfo_print_interval = WIFI_LINKINFO_PRINT_INTV;

#ifdef WIFI_BT_COEX_SUPPORT
static void coex_bt_state_show(u32 bt_status)
{
    const char *bt_opr_str[] = {"Off", "Break", "Linking", "Sniff", "Link"};
    const char *bt_scan_str[] = {"Off", "Both", "PScan", "IScan"};
    const char *bt_inquiry_str[] = {"Off", "On"};
    const char *ble_scan_str[] = {"Off", "On"};
    const char *ble_adv_str[] = {"Off", "On"};
    const char *ble_link_str[] = {"Break", "Link"};
    const char *bt_audio_str[] = {"None", "A2DP", "SCO"};
    uint32_t bt_scan_state, bt_audio_state, bt_inq_state;
    uint32_t ble_scan_state, ble_adv_state, ble_link_state, bt_opr_state;

    /* Output bt status information */
    bt_scan_state = BT_REQUEST_SCAN_VALUE(bt_status);
    bt_audio_state = BT_REQUEST_AUDIO_VALUE(bt_status);
    bt_inq_state = BT_REQUEST_INQ_VALUE(bt_status);
    bt_opr_state = BT_REQUEST_STATUS_VALUE(bt_status);
    printf("BT scan:%s, audio:%s, inq:%s, oper:%s\n",
           (bt_scan_state < COEX_BT_SCAN_MAX) ? bt_scan_str[bt_scan_state] : "Unknow",
           (bt_audio_state < COEX_BT_AUDIO_MAX) ? bt_audio_str[bt_audio_state] : "Unknow",
           (bt_inq_state < COEX_BT_INQ_MAX) ? bt_inquiry_str[bt_inq_state] : "Unknow",
           (bt_opr_state < COEX_BT_STATUS_MAX) ? bt_opr_str[bt_opr_state] : "Unknow");

    /* Output ble status information */
    ble_scan_state = BT_REQUEST_LE_SCAN_VALUE(bt_status);
    ble_adv_state = BT_REQUEST_LE_ADV_VALUE(bt_status);
    ble_link_state = BT_REQUEST_LE_STATUS_VALUE(bt_status);
    printf("BLE scan:%s, adv:%s, link:%s\n",
           (ble_scan_state < COEX_LE_SCAN_MAX) ? ble_scan_str[ble_scan_state] : "Unknow",
           (ble_adv_state < COEX_LE_ADV_MAX) ? ble_adv_str[ble_adv_state] : "Unknow",
           (ble_link_state < COEX_LE_MAX) ? ble_link_str[ble_link_state] : "Unknow");
}

static void linkinfo_print_coex_stats(struct bwifi_coex_stats *coex_stats)
{
    printf("\n[coex stats]\n");

    coex_bt_state_show(coex_stats->bt_state);
    printf("Coex duration, wifi:%d, bt:%d\n",
            coex_stats->wifi_dur, coex_stats->bt_dur);

    printf("Coex proportion, block_bt:%d%%, unblock_bt:%d%%, fdd:%d%%, toatl time:%u(us)\n",
            coex_stats->stats_info.mode_prop[BWIFI_COEX_MODE_BLOCKBT],
            coex_stats->stats_info.mode_prop[BWIFI_COEX_MODE_UNBLOCKBT],
            coex_stats->stats_info.mode_prop[BWIFI_COEX_MODE_FDD],
            coex_stats->stats_info.total_time);

    /* Print the situation of tansq and host rx buf*/
    printf("Tansq count, success:%u, fail:%u\n",
            coex_stats->stats_info.transq_stats.succ,
            coex_stats->stats_info.transq_stats.fail);
}
#endif /* WIFI_BT_COEX_SUPPORT */

static void linkinfo_print_tp_dbg_info(struct bwifi_tp_dbg_stats *stats)
{
    int i;
    uint32_t frm_total_cnt[BWIFI_MON_FRAME_MAX] = {0};
    uint8_t frm_succ_rate[BWIFI_MON_FRAME_MAX] = {0};

    printf("\n[tp dbg stats]\n");

    /* Print the ipc ipc statistics */
    printf("RX process latency(ticks), max:%u, min:%u, avg:%u\n",
            stats->rx_proc_latency.max, stats->rx_proc_latency.min,
            stats->rx_proc_latency.avg);

    printf("IRQ process latency(ticks), max:%u, min:%u, avg:%u\n",
            stats->irq_latency.max, stats->irq_latency.min,
            stats->irq_latency.avg);
    printf("rxbuf unavail cnt:%u\n", stats->rxbuf_unavail);
#ifdef WIFI_NETBUF_PREALLOC
    printf("rxbuf location info, free:%u, fw:%u, tcpip:%u\n",
           stats->rxbuf_loc_info.free_cnt, stats->rxbuf_loc_info.fw_cnt, stats->rxbuf_loc_info.tcpip_cnt);
#endif

    /* Print monitor frame sending statistics */
    for (i = 0; i < BWIFI_MON_FRAME_MAX; i++) {
        frm_total_cnt[i] = stats->mon_frame[i].succ_cnt + stats->mon_frame[i].fail_cnt;
        if (frm_total_cnt[i])
            frm_succ_rate[i] = (u8)div_u64((u64)(stats->mon_frame[i].succ_cnt) * 100, frm_total_cnt[i]);
        else
            frm_succ_rate[i] = 0;
    }
    printf("Protection:NULL_ABS(%u/%u=%u%%), NULL_PRE(%u/%u=%u%%), CTS(%u/%u=%u%%), CFE(%u/%u=%u%%)\n",
            stats->mon_frame[BWIFI_MON_FRAME_NULL_ABSENCE].succ_cnt, frm_total_cnt[BWIFI_MON_FRAME_NULL_ABSENCE],
            frm_succ_rate[BWIFI_MON_FRAME_NULL_ABSENCE],
            stats->mon_frame[BWIFI_MON_FRAME_NULL_PRESENCE].succ_cnt, frm_total_cnt[BWIFI_MON_FRAME_NULL_PRESENCE],
            frm_succ_rate[BWIFI_MON_FRAME_NULL_PRESENCE],
            stats->mon_frame[BWIFI_MON_FRAME_CTS2SELF].succ_cnt, frm_total_cnt[BWIFI_MON_FRAME_CTS2SELF],
            frm_succ_rate[BWIFI_MON_FRAME_CTS2SELF],
            stats->mon_frame[BWIFI_MON_FRAME_CFEND].succ_cnt, frm_total_cnt[BWIFI_MON_FRAME_CFEND],
            frm_succ_rate[BWIFI_MON_FRAME_CFEND]);
}

static void fill_bps_rate(char* buf, int max_size, uint64_t rate)
{
    const char *units[] = {"B/s", "kB/s", "MB/s", "GB/s"};
    const u32 level[] = {0, 0x3FF, 0xFFFFF, 0x3FFFFFFF};
    const u8 units_size = ARRAY_SIZE(units);
    int i = 0;
    uint32_t integer = 0, fraction = 0;

    for (i = units_size - 1; i > 0; i--) {
        if (rate & (~level[i]))
            break;
    }

    integer = (rate & (~level[i])) >> (10 * i);
    if (level[i])
        fraction = (uint32_t)div_u64((u64)(rate & level[i]) * 100, level[i]);

    snprintf(buf, max_size, "%u.%02u%s", integer, fraction, units[i]);
}

static int ratio_calc(uint32_t dividend, uint32_t divisor)
{
    if (divisor == 0)
        return 0;

    return (int)div_u64((uint64_t)dividend * 1000, divisor);
}

static int fill_rate_cfg(char *buf, int size, struct bwifi_rate_cfg *r_cfg)
{
    int ret = 0;
    int bitrates_cck[4] = {10, 20, 55, 110};
    int bitrates_ofdm[8] = {6, 9, 12, 18, 24, 36, 48, 54};
    int ru_size_he_mu[] = {26, 52, 106, 242, 484, 996};
    char he_gi[3][4] = {"0.8", "1.6", "3.2"};
    char *pos = buf;
    char *end = buf + size;

    if (r_cfg->ft < BWIFI_FT_HT_MF) {
        if (r_cfg->mcs < 4) {
            ret = snprintf(pos, end - pos, "L-CCK/%cP%11c%2u.%1uM   ",
                           r_cfg->gi > 0 ? 'L' : 'S', ' ',
                           bitrates_cck[r_cfg->mcs] / 10, bitrates_cck[r_cfg->mcs] % 10);
            if (ret < 0 || ret >= (end - pos))
                goto out;
            pos += ret;
        } else {
            r_cfg->mcs -= 4;
            ret = snprintf(pos, end - pos, "L-OFDM%13c%2u.0M   ", ' ',
                           bitrates_ofdm[r_cfg->mcs]);
            if (ret < 0 || ret >= (end - pos))
                goto out;
            pos += ret;
        }

    } else if (r_cfg->ft < BWIFI_FT_VHT) {
        r_cfg->mcs += r_cfg->nss * 8;
        ret = snprintf(pos, end - pos, "HT%d/%cGI%11cMCS%d/%1d  ",
                       20 * (1 << r_cfg->bw), r_cfg->gi ? 'S' : 'L', ' ', r_cfg->mcs, r_cfg->nss + 1);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;
    } else if (r_cfg->ft == BWIFI_FT_VHT) {
        ret = snprintf(pos, end - pos, "VHT%d/%cGI%*cMCS%d/%1d  ",
                       20 * (1 << r_cfg->bw), r_cfg->gi ? 'S' : 'L',
                       r_cfg->bw > 2 ? 9 : 10, ' ', r_cfg->mcs, r_cfg->nss + 1);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

    } else if (r_cfg->ft == BWIFI_FT_HE_SU) {
        ret = snprintf(pos, end - pos, "HE%d/GI%s%4s%*cMCS%d/%1d%*c",
                       20 * (1 << r_cfg->bw), he_gi[r_cfg->gi],
                       r_cfg->dcm ? "/DCM" : "", r_cfg->bw > 2 ? 4 : 5, ' ',
                       r_cfg->mcs, r_cfg->nss + 1, r_cfg->mcs > 9 ? 1 : 2, ' ');
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

    } else if (r_cfg->ft == BWIFI_FT_HE_MU) {
        ret = snprintf(pos, end - pos, "HEMU-%d/GI%s%*cMCS%d/%1d%*c",
                       ru_size_he_mu[r_cfg->bw], he_gi[r_cfg->gi],
                       r_cfg->bw > 1 ? 5 : 6, ' ', r_cfg->mcs, r_cfg->nss + 1,
                       r_cfg->mcs > 9 ? 1 : 2, ' ');
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

    } else { /* HE ER */
        int ru_size_he_er[] = {242, 106};
        ret = snprintf(pos, end - pos, "HEER-%d/GI%s%4s%1cMCS%d/%1d%2c",
                       ru_size_he_er[r_cfg->bw], he_gi[r_cfg->gi],
                       r_cfg->dcm ? "/DCM" : "", ' ', r_cfg->mcs, r_cfg->nss + 1, ' ');
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;
    }

    return pos - buf;

out:
    printf("%s, buf size too small\n", __func__);
    return pos - buf;
}

static void linkinfo_print_tx_rate_stats(struct bwifi_rate_stats *rate_stats)
{
    int i, ret = 0;
    uint32_t mpdu = 0, mpdu_attempts = 0;
    int percent_attempts;
    int percent_mpdu;
    char buf[128];
    char *pos = buf;
    char *end = buf + sizeof(buf);

    if (!rate_stats->enable)
        return;

    ret = snprintf(pos, end - pos, "TX rate info:\n");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    /* 19 + 8 + 18 + 18 = 63 */
    ret = snprintf(pos, end - pos, "FT/GI%14cMCS/NSS%11cTX_MPDU%9cATTEMPTS\n", ' ', ' ', ' ');
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;
    printf("%s", buf);

    for (i = 0; i < BWIFI_RATE_RATE_NUM; i++) {
        uint32_t mpdu_tmp = rate_stats->tx_stats[i].tx_mpdu;
        uint32_t attempts_tmp = rate_stats->tx_stats[i].attempts;

        if (!rate_stats->tx_stats[i].attempts)
            continue;

        percent_mpdu = ratio_calc(mpdu_tmp, attempts_tmp);
        percent_attempts = ratio_calc(attempts_tmp, rate_stats->tx_attempts);
        mpdu += rate_stats->tx_stats[i].tx_mpdu;
        mpdu_attempts += attempts_tmp;

        /* reset to first */
        pos = buf;
        ret = fill_rate_cfg(pos, end - pos, &rate_stats->tx_stats[i].r_cfg);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

        ret = snprintf(pos, end - pos, ": %9d(%2d.%1d%%)",
                       mpdu_tmp, percent_mpdu / 10, percent_mpdu % 10);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

        ret = snprintf(pos, end - pos, " %9d(%2d.%1d%%)\n", attempts_tmp,
                       percent_attempts / 10, percent_attempts % 10);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;
        printf("%s", buf);
    }

    /* other rate */
    mpdu = rate_stats->tx_mpdu - mpdu;
    mpdu_attempts = rate_stats->tx_attempts - mpdu_attempts;
    if (mpdu_attempts > 0) {
        percent_mpdu = ratio_calc(mpdu, mpdu_attempts);
        percent_attempts = ratio_calc(mpdu_attempts, rate_stats->tx_attempts);

        /* reset to first */
        pos = buf;
        ret = snprintf(pos, end - pos, "\nOther rate statistics:\n%27c", ' ');
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

        ret = snprintf(pos, end - pos, ": %9d(%2d.%1d%%)", mpdu,
                       percent_mpdu / 10, percent_mpdu % 10);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

        ret = snprintf(pos, end - pos, " %9d(%2d.%1d%%)\n", mpdu_attempts,
                       percent_attempts / 10, percent_attempts % 10);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;
        printf("%s", buf);
    }

    return;

out:
    printf("%s, buf size too small\n", __func__);
}

static void linkinfo_print_rx_rate_stats(struct bwifi_rate_stats *rate_stats)
{
    int i, ret = 0;
    uint32_t mpdu = 0;
    int percent_mpdu;
    char buf[128];
    char *pos = buf;
    char *end = buf + sizeof(buf);

    if (!rate_stats->enable)
        return;

    ret = snprintf(pos, end - pos, "\nRX rate info:\n");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;
    printf("%s", buf);

    for (i = 0; i < BWIFI_RATE_RATE_NUM; i++) {
        if (!rate_stats->rx_stats[i].mpdu)
            continue;

        percent_mpdu = ratio_calc(rate_stats->rx_stats[i].mpdu, rate_stats->rx_mpdu);
        mpdu += rate_stats->rx_stats[i].mpdu;

        /* reset to first */
        pos = buf;
        ret = fill_rate_cfg(pos, end - pos, &rate_stats->rx_stats[i].r_cfg);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

        ret = snprintf(pos, end - pos, ": %9d(%2d.%1d%%)\n",
                       rate_stats->rx_stats[i].mpdu,
                       percent_mpdu / 10, percent_mpdu % 10);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;
        printf("%s", buf);
    }

    /* other rate */
    mpdu = rate_stats->rx_mpdu - mpdu;
    if (mpdu > 0) {
        percent_mpdu = ratio_calc(mpdu, rate_stats->rx_mpdu);

        /* reset to first */
        pos = buf;
        ret = snprintf(pos, end - pos, "\nOther rate statistics:\n%27c", ' ');
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;

        ret = snprintf(pos, end - pos, ": %9d(%2d.%1d%%)\n", mpdu,
                       percent_mpdu / 10, percent_mpdu % 10);
        if (ret < 0 || ret >= (end - pos))
            goto out;
        pos += ret;
        printf("%s", buf);
    }

    return;

out:
    printf("%s, buf size too small\n", __func__);
}

static void linkinfo_print_tx_step_cfg_rate(struct bwifi_station_linkinfo *info,
                                            char *buf, int buf_size)
{
    int ret = 0;
    char *pos = buf;
    char *end = buf + buf_size;

    ret = snprintf(pos, end - pos, "tx step cfg rate:");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = snprintf(pos, end - pos, "\nTx MNR:  ");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = fill_rate_cfg(pos, end - pos, &info->tx_nego_max_rate);
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = snprintf(pos, end - pos, "\nTx MTR:  ");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = fill_rate_cfg(pos, end - pos, &info->tx_highest_throughput);
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = snprintf(pos, end - pos, "\nTx MPR:  ");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = fill_rate_cfg(pos, end - pos, &info->tx_highest_probability_rate);
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    printf("%s\n", buf);
    return;

out:
    printf("%s, buf size too small\n", __func__);
}

static void linkinfo_print_last_rx_rate(struct bwifi_station_linkinfo *info,
                                        char *buf, int buf_size)
{
    int ret = 0;
    char *pos = buf;
    char *end = buf + buf_size;

    ret = snprintf(pos, end - pos, "\nrx rate: ");
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    ret = fill_rate_cfg(pos, end - pos, &info->rx_rate);
    if (ret < 0 || ret >= (end - pos))
        goto out;
    pos += ret;

    printf("%s\n", buf);
    return;

out:
    printf("%s, buf size too small\n", __func__);
}

#ifdef WIFI_LP_DBG_INFO
static struct bwifi_iftype_bcn_stats prev_bcn_stats[WIFI_IF_MAX] = {0};
unsigned last_show_time = 0;
#define BIT(x) (1 << (x))

static inline uint32_t lp_dbg_calc_inc(uint32_t curr, uint32_t last)
{
    if (curr >= last)
        return curr - last;
    else
        return curr;
}

unsigned get_elapsed_ms(void)
{
    unsigned diff_ms = 0;
    unsigned now = GET_CURRENT_MS();

    diff_ms = now - last_show_time;
    /* Update prev_stats and Timestamp */
    last_show_time = now;

    return diff_ms;
}

static void linkinfo_print_vif_bcn_stats(struct bwifi_lp_dbg_info *lp_dbg_info, uint8_t vif_type)
{
    struct bwifi_iftype_bcn_stats *curr_stats;
    struct bwifi_iftype_bcn_stats *prev_stats;
    uint32_t delta_expected_cnt, delta_rx_cnt, delta_tim_check, delta_tim_bcmc, delta_tim_uc;

    if (vif_type == WIFI_IF_STATION) {
        curr_stats = &lp_dbg_info->bcn_stats.iftype_bcn[WIFI_IF_STATION];
        prev_stats = &prev_bcn_stats[WIFI_IF_STATION];
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (vif_type == WIFI_IF_P2P) {
        curr_stats = &lp_dbg_info->bcn_stats.iftype_bcn[WIFI_IF_P2P];
        prev_stats = &prev_bcn_stats[WIFI_IF_P2P];
    }
#endif
    else {
        printf("%s: invalid vif_type %d", __FUNCTION__, vif_type);
        return;
    }

    delta_expected_cnt = lp_dbg_calc_inc(curr_stats->tbtt_cnt, prev_stats->tbtt_cnt);
    delta_rx_cnt       = lp_dbg_calc_inc(curr_stats->recv_bcn_cnt, prev_stats->recv_bcn_cnt);
    delta_tim_check    = lp_dbg_calc_inc(curr_stats->tim_check_cnt, prev_stats->tim_check_cnt);
    delta_tim_bcmc     = lp_dbg_calc_inc(curr_stats->tim_set_bcmc_cnt, prev_stats->tim_set_bcmc_cnt);
    delta_tim_uc       = lp_dbg_calc_inc(curr_stats->tim_set_uc_cnt, prev_stats->tim_set_uc_cnt);

    /* Print only if there were expected beacons to avoid noise */
    if (delta_expected_cnt > 0) {
        u32 loss_cnt = 0;
        u32 loss_pct = 0;

        if (delta_expected_cnt > delta_rx_cnt)
            loss_cnt = delta_expected_cnt - delta_rx_cnt;
        loss_pct = (u32)div_u64((u64)loss_cnt * 100, delta_expected_cnt);

        printf("[%s] Int:%u | Exp:+%u Rx:+%u (Loss %u%%) | TIM Check:+%u (BC:+%u UC:+%u)\n\n",
                (vif_type == WIFI_IF_STATION) ? "STA" : (vif_type == WIFI_IF_P2P) ? "GC" : "UNKNOW",
                curr_stats->bcn_int,
                delta_expected_cnt,
                delta_rx_cnt,
                loss_pct,
                delta_tim_check,
                delta_tim_bcmc,
                delta_tim_uc);
    }
}

static void linkinfo_print_lp_dbg_info(struct bwifi_lp_dbg_info *lp_dbg_info)
{
    uint32_t doze_pct = 0;
    unsigned duration_ms;
    struct bwifi_fw_sys_stats *sys_stats = &lp_dbg_info->sys_stats;
    struct bwifi_fw_bcn_stats *bcn_stats = &lp_dbg_info->bcn_stats;

    /* Calculate doze percentage */
    if (sys_stats->stats_time > 0)
        doze_pct = (u32)div_u64((u64)sys_stats->doze_time * 100, sys_stats->stats_time);

    printf("\n[Lowpower debug info]\n\n");
    /* Print the LMAC doze info */
    printf("[Sys] Total: %u ms | Sleep: %u ms | Doze: %u ms (%u%%)\n\n",
            sys_stats->stats_time, sys_stats->cpu_sleep_time, sys_stats->doze_time, doze_pct);

    /* Calculate duration since last fetch */
    duration_ms = get_elapsed_ms();

    printf("[Bcn] Stats Duration: %u ms\n", duration_ms);

    if (bcn_stats->valid_iftypes & BIT(WIFI_IF_STATION)) {
        linkinfo_print_vif_bcn_stats(lp_dbg_info, WIFI_IF_STATION);
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (bcn_stats->valid_iftypes & BIT(WIFI_IF_P2P)) {
        linkinfo_print_vif_bcn_stats(lp_dbg_info, WIFI_IF_P2P);
    }
#endif

    /* Update prev_stats */
    memcpy(&prev_bcn_stats[0], lp_dbg_info->bcn_stats.iftype_bcn, sizeof(struct bwifi_iftype_bcn_stats) * WIFI_IF_MAX);
}
#endif

static void linkinfo_print_thread(void const *arg)
{
    osStatus_t status;
    char tx_bps_buf[16];
    char rx_bps_buf[16];
    struct bwifi_station_linkinfo info[MAX_LINK_NUM];
    struct bwifi_mac_addr mac[MAX_LINK_NUM];
    int link_num, i;
    uint32_t txSucc, rxSucc, txFail, txRetry, txEffi;
    uint32_t life_timeout_pkts, over_retry_pkts, drop_tx;
    uint32_t last_txSucc[MAX_LINK_NUM] = {0}, last_rxSucc[MAX_LINK_NUM] = {0};
    uint32_t last_txFail[MAX_LINK_NUM] = {0}, last_txRetry[MAX_LINK_NUM] = {0};
    uint64_t txBytes, rxBytes;
    uint64_t last_txBytes[MAX_LINK_NUM] = {0}, last_rxBytes[MAX_LINK_NUM] = {0};
    struct bwifi_tx_fail_stats last_tx_fail[MAX_LINK_NUM] = {0};
#ifdef WIFI_LP_DBG_INFO
    last_show_time = GET_CURRENT_MS();
#endif

    while (1) {
        uint8_t interval = linkinfo_print_interval;
        bool sta_mode_connected = false;
#ifdef __STA_AUX_SUPPORT__
        bool sta_aux_mode_connected = false;
        int sta_aux_idx = -1;
#endif
        POSSIBLY_UNUSED bool p2p_go_present = false;
#ifdef __AP_MODE__
        int ap_first_idx = -1;
#endif
#ifdef __P2P_MODE_SUPPORT__
        int p2p_first_idx = -1;
        int p2p_last_idx = -1;
        BWIFI_P2P_ROLE_ID_T p2p_role;
        BWIFI_P2P_STATUS_T p2p_status;
#endif

        link_num = 0;
        memset(&info, 0, sizeof(struct bwifi_station_linkinfo) * MAX_LINK_NUM);
        memset(mac, 0, sizeof(struct bwifi_mac_addr) * MAX_LINK_NUM);

        if (bwifi_get_current_status() >= BWIFI_STATUS_CONNECTED) {
            bwifi_get_station_linkinfo(&info[link_num]);
            bwifi_get_current_bssid(mac[link_num].mac);
            link_num++;
            sta_mode_connected = true;
        }

#ifdef __STA_AUX_SUPPORT__
        if (bwifi_sta_aux_get_current_status() >= BWIFI_STATUS_CONNECTED &&
            link_num < MAX_LINK_NUM) {
            bwifi_sta_aux_get_station_linkinfo(&info[link_num]);
            bwifi_sta_aux_get_current_bssid(mac[link_num].mac);
            sta_aux_idx = link_num;
            link_num++;
            sta_aux_mode_connected = true;
        }
#endif

#ifdef __P2P_MODE_SUPPORT__
        p2p_role = bwifi_p2p_get_p2p_role();
        p2p_status = bwifi_p2p_get_current_status();

        if (p2p_role == BWIFI_P2P_GC_ID &&
            p2p_status >= BWIFI_P2P_STATUS_CONNECTED &&
            link_num < MAX_LINK_NUM) {

            bwifi_p2p_gc_get_bssid(mac[link_num].mac);
            bwifi_p2p_get_sta_linkinfo(mac[link_num].mac, &info[link_num]);
            p2p_first_idx = link_num;
            p2p_last_idx = link_num;
            link_num++;
        } else if (p2p_role == BWIFI_P2P_GO_ID &&
                   p2p_status >= BWIFI_P2P_STATUS_GO_DHCPD &&
                   link_num < MAX_LINK_NUM) {
            int sta_num = MAX_LINK_NUM - link_num;
            int sta_max;

            bwifi_p2p_go_get_client_list(&mac[link_num], &sta_num);

            if (sta_num > 0) {
                p2p_first_idx = link_num;
                p2p_go_present = true;
                p2p_last_idx = link_num + sta_num - 1;
            }

            sta_max = sta_num + link_num;
            for (; link_num < sta_max; link_num++) {
                if (bwifi_p2p_get_sta_linkinfo(mac[link_num].mac, &info[link_num]) != 0)
                    break;
            }
        }
#endif

#ifdef __AP_MODE__
        if (!p2p_go_present && bwifi_softap_get_current_status() == BWIFI_SOFTAP_STATUS_ON &&
            link_num < MAX_LINK_NUM) {
            int sta_num = MAX_LINK_NUM - link_num;
            int sta_max;

#ifdef ADHOC_MODE_SUPPORT
            if (adhoc_check_open())
                sta_num = adhoc_get_peer_query(&mac[link_num], sta_num);
            else
#endif
                bwifi_softap_get_station_list(&mac[link_num], &sta_num);

            if (sta_num > 0)
                ap_first_idx = link_num;

            sta_max = sta_num + link_num;
            for (; link_num < sta_max; link_num++) {
                if (bwifi_softap_get_sta_linkinfo(mac[link_num].mac, &info[link_num]) != 0) {
                    break;
                }
            }
        }
#endif

        if (link_num) {
            struct bwifi_tp_dbg_stats tp_dbg_stats = {0};
#ifdef WIFI_LP_DBG_INFO
            struct bwifi_lp_dbg_info lp_dbg_info = {0};
#endif

            printf("[In %us][wifi link statistics] link_num=%d\n", interval, link_num);

            for (i = 0; i < link_num && i < MAX_LINK_NUM; i++) {
                /* tx rx stats */
                txSucc = SAFE_SUBTRACT(info[i].stat.tx_succ_cnt, last_txSucc[i]);
                rxSucc = SAFE_SUBTRACT(info[i].stat.rx_cnt, last_rxSucc[i]);
                txFail = SAFE_SUBTRACT(info[i].stat.tx_fail_cnt, last_txFail[i]);
                txRetry = SAFE_SUBTRACT(info[i].stat.tx_retry_cnt, last_txRetry[i]);
                txEffi = ((txSucc + txFail) > 0) ? (txSucc * 100 / (txSucc + txFail)) : 0;
                txBytes = SAFE_SUBTRACT(info[i].stat.tx_bytes, last_txBytes[i]);
                rxBytes = SAFE_SUBTRACT(info[i].stat.rx_bytes, last_rxBytes[i]);
                life_timeout_pkts = SAFE_SUBTRACT(info[i].stat.tx_fail.life_timeout_pkts,
                                                last_tx_fail[i].life_timeout_pkts);
                over_retry_pkts = SAFE_SUBTRACT(info[i].stat.tx_fail.over_retry_pkts,
                                                last_tx_fail[i].over_retry_pkts);
                drop_tx = SAFE_SUBTRACT(info[i].stat.tx_fail.drop_tx_pkts, last_tx_fail[i].drop_tx_pkts);

                if (sta_mode_connected && i == 0) {
                    printf("\n[STA][peer_addr=" MACSTR "]\n", MAC2STR(mac[i].mac));
                }
#ifdef __STA_AUX_SUPPORT__
                else if (sta_aux_mode_connected && i == sta_aux_idx) {
                    printf("\n[STA_AUX][peer_addr=" MACSTR "]\n", MAC2STR(mac[i].mac));
                }
#endif
#ifdef __P2P_MODE_SUPPORT__
                else if (p2p_first_idx >= 0 && (i >= p2p_first_idx && i <= p2p_last_idx)) {
                    if (bwifi_p2p_get_p2p_role() == BWIFI_P2P_GC_ID)
                        printf("\n[P2P GC][peer_addr=" MACSTR "]\n", MAC2STR(mac[i].mac));
                    else
                        printf("\n[P2P GO][peer_addr=" MACSTR "]\n", MAC2STR(mac[i].mac));
                }
#endif
#ifdef __AP_MODE__
                else if (ap_first_idx >= 0 && i >= ap_first_idx) {
                    printf("\n[AP][peer_addr=" MACSTR "]\n", MAC2STR(mac[i].mac));
                }
#endif
                /* rate stats */
                if (info[i].stat.rate_stats.enable) {
                    linkinfo_print_tx_rate_stats(&info[i].stat.rate_stats);
                    linkinfo_print_rx_rate_stats(&info[i].stat.rate_stats);
                } else {
                    char rate_stat_buf[200] = {0};
                    /* tx control step rate */
                    linkinfo_print_tx_step_cfg_rate(&info[i], rate_stat_buf, sizeof(rate_stat_buf));
                    /* rx rate */
                    linkinfo_print_last_rx_rate(&info[i], rate_stat_buf, sizeof(rate_stat_buf));
                }

                printf("\nTX retry:%u, TX effi:%u%%(succ:%u/total:%u)\n",txRetry, txEffi, txSucc, (txSucc + txFail));

                printf("TX Fail (over retry:%u packets, Life timeout:%u packets, dropped:%u packets)\n",
                        over_retry_pkts, life_timeout_pkts, drop_tx);

                /* tx delay info */
                printf("TX delay:%u(us), CCA busy ratio:%u.%u%%, TX cfm delay:%u(us)\n",
                        info[i].stat.tx_delay.ack_delay, info[i].stat.tx_delay.cca_busy_ratio / 10,
                        info[i].stat.tx_delay.cca_busy_ratio % 10, info[i].stat.tx_delay.cfm_delay);

                printf("RX rssi:%d, channel:%d\n", info[i].rssi, info[i].channel);

                /* throughput info */
                fill_bps_rate(tx_bps_buf, sizeof(tx_bps_buf), txBytes / interval);
                fill_bps_rate(rx_bps_buf, sizeof(rx_bps_buf), rxBytes / interval);
                printf("Packets rate, TX:%u(%u pkt/s), RX:%u(%u pkt/s)\n",
                        txSucc, txSucc / interval, rxSucc, rxSucc / interval);
                printf("Bytes rate, TX:%s, RX:%s\n", tx_bps_buf, rx_bps_buf);

                /* update last stage stat */
                last_txSucc[i] = info[i].stat.tx_succ_cnt;
                last_rxSucc[i] = info[i].stat.rx_cnt;
                last_txFail[i] = info[i].stat.tx_fail_cnt;
                last_txRetry[i] = info[i].stat.tx_retry_cnt;
                last_txBytes[i] = info[i].stat.tx_bytes;
                last_rxBytes[i] = info[i].stat.rx_bytes;
                last_tx_fail[i].life_timeout_pkts = info[i].stat.tx_fail.life_timeout_pkts;
                last_tx_fail[i].over_retry_pkts = info[i].stat.tx_fail.over_retry_pkts;
                last_tx_fail[i].drop_tx_pkts = info[i].stat.tx_fail.drop_tx_pkts;
            }

            /* Get throughput statistics from LMAC */
            if (bwifi_get_tp_dbg_stats(&tp_dbg_stats) == 0) {
#ifdef WIFI_BT_COEX_SUPPORT
                linkinfo_print_coex_stats(&tp_dbg_stats.coex_stats);
#endif
                linkinfo_print_tp_dbg_info(&tp_dbg_stats);
            }

#ifdef WIFI_LP_DBG_INFO
            /* Get system statistics from LMAC */
            if (bwifi_get_lp_dbg_info(&lp_dbg_info) == 0)
                linkinfo_print_lp_dbg_info(&lp_dbg_info);
#endif
        }

#if (NET_TX_HEAP_LIMIT > 0)
        printf(HEAP_INFO, net_get_free_heap_size(), NET_TX_HEAP_LIMIT, NET_RX_HEAP_LIMIT);
#endif

        status = osSemaphoreAcquire(linkinfo_wait_sema, interval*1000);
        if (status == osOK) {
            /* Received the signal from kill_linkinfo_thread() */
            break;
        }
    }

    osSemaphoreRelease(linkinfo_teminate_sema);
    osThreadExit();
}
osThreadDef(linkinfo_print_thread, osPriorityNormal, 1, LINKINFO_STACK_SZIE, "print_linkinfo");

int print_wifi_linkinfo(void)
{
    if (linkinfo_thread_id) {
        printf("linkinfo thread is already running!\n");
        return -1;
    }

    linkinfo_wait_sema = osSemaphoreNew(1, 0, NULL);
    if (linkinfo_wait_sema == NULL) {
        printf("create wifi linkinfo_wait_sema fail\n");
        return -2;
    }

    linkinfo_teminate_sema = osSemaphoreNew(1, 0, NULL);
    if (linkinfo_teminate_sema == NULL) {
        printf("create wifi linkinfo_teminate_sema fail\n");
        osSemaphoreDelete(linkinfo_wait_sema);
        linkinfo_wait_sema = NULL;
        return -3;
    }

    linkinfo_thread_id = osThreadCreate(osThread(linkinfo_print_thread), NULL);
    if (linkinfo_thread_id == NULL) {
        printf("create wifi linkinfo print thread fail\n");
        osSemaphoreDelete(linkinfo_teminate_sema);
        linkinfo_teminate_sema = NULL;
        osSemaphoreDelete(linkinfo_wait_sema);
        linkinfo_wait_sema = NULL;
        return -4;
    }

#ifdef WIFI_RATE_STATS_ENABLE
    bwifi_enable_rate_stats(true);
#endif

    return 0;
}

int kill_linkinfo_thread(void)
{
    if (linkinfo_thread_id == NULL) {
        printf("linkinfo thread is not running!\n");
        return -1;
    }

    osSemaphoreRelease(linkinfo_wait_sema);
    osSemaphoreAcquire(linkinfo_teminate_sema, osWaitForever);
    osSemaphoreDelete(linkinfo_wait_sema);
    linkinfo_wait_sema = NULL;
    osSemaphoreDelete(linkinfo_teminate_sema);
    linkinfo_teminate_sema = NULL;
    linkinfo_thread_id = NULL;

    return 0;
}

static void do_print_wifi_linkinfo(int argc, char* argv[])
{
    if (argc < 2 || argc > 3) {
        printf("error args\n");
        printf("input like: linkinfo \"switch(1/0)\" \"interval(customizable, default 10s)\"\n");
        return;
    }

    if (strcmp(argv[1], "1") == 0) {
        if (argc == 3) {
            int interval = atoi(argv[2]);
            if (interval <= 0 || interval > 255) {
                printf("support interval:1~255\n");
                return;
            } else {
                linkinfo_print_interval = interval;
            }
        }
        print_wifi_linkinfo();
    } else if (strcmp(argv[1], "0") == 0) {
        kill_linkinfo_thread();
    }
}

static void do_enable_rate_stats(int argc, char *argv[])
{
    if (argc != 2) {
        printf("error args, rate_stats_en 0 or rate_stats_en 1\n");
        return;
    }

    if (strcmp(argv[1], "1") == 0)
        bwifi_enable_rate_stats(true);
    else
        bwifi_enable_rate_stats(false);
}

static void do_get_tp_dbg_stats(int argc, char *argv[])
{
    int ret;
    struct bwifi_tp_dbg_stats stats = {0};

    ret = bwifi_get_tp_dbg_stats(&stats);
    if (ret) {
        printf("get tp dbg stat failed, ret: %d\n", ret);
        return;
    }

#ifdef WIFI_BT_COEX_SUPPORT
    linkinfo_print_coex_stats(&stats.coex_stats);
#endif
    linkinfo_print_tp_dbg_info(&stats);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "linkinfo", "print wifi link info", do_print_wifi_linkinfo);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rate_stats_en", "rate statistic enable", do_enable_rate_stats);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "get_tp_dbg_stats", "throughput debug statistics", do_get_tp_dbg_stats);
