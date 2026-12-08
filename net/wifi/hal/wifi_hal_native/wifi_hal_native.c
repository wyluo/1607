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

#include "bwifi_hal.h"
#include "net_debug.h"
#include "net_misc.h"
#include "net_random.h"
#include "wifi_def.h"
#include "wifi_mac_ind.h"
#include "rwnx_drv.h"
#include "rwnx_control.h"
#include "wpa_agent.h"
#include "wpa_agent_config.h"
#include "net_al.h"

#include "factory_section.h"
#include "string.h"
#include "stdio.h"

#include "wifi_drv.h"
#if WIFI_CALI
#ifdef __RF_DIG_GAIN_USED__
#include "wifi_power_offset_cfg.h"
#endif
#endif

static char _country_code[BWIFI_MAX_COUNTRY_CODE_SIZE + 1];

static uint8_t vif_type_to_mode(uint8_t vif_type)
{
    uint8_t vif_mode;

    if (vif_type == WIFI_IF_STATION
#ifdef __STA_AUX_SUPPORT__
        || vif_type == WIFI_IF_STA_AUX
#endif
    ) {
        vif_mode = WPA_INTERFACE_MODE_STA;
    } else if (vif_type == WIFI_IF_SOFTAP) {
        vif_mode = WPA_INTERFACE_MODE_AP;
    } else if (vif_type == WIFI_IF_P2P) {
        vif_mode = WPA_INTERFACE_MODE_P2P;
#ifdef __AWARE_MODE_SUPPORT__
    } else if (vif_type == WIFI_IF_NAN) {
        vif_mode = WPA_INTERFACE_MODE_NAN;
#endif
    } else {
        vif_mode = 0xFF;
    }

    return vif_mode;
}

static int vif_type_to_idx(uint8_t vif_type)
{
    int vif_idx;

    if (vif_type == WIFI_IF_STATION)
        vif_idx = STA_VIF;
    else if (vif_type == WIFI_IF_SOFTAP)
        vif_idx = AP_VIF;
    else if (vif_type == WIFI_IF_P2P)
        vif_idx = P2P_VIF;
#ifdef __STA_AUX_SUPPORT__
    else if (vif_type == WIFI_IF_STA_AUX)
        vif_idx = STA_AUX_VIF;
#endif
    else
        vif_idx = -1;

    return vif_idx;
}

static int vif_type_to_sta_idx(uint8_t vif_type)
{
    int vif_idx;

    if (vif_type == WIFI_IF_STATION)
        vif_idx = STA_VIF;
#ifdef __STA_AUX_SUPPORT__
    else if (vif_type == WIFI_IF_STA_AUX)
        vif_idx = STA_AUX_VIF;
#endif
    else
        vif_idx = -1;

    return vif_idx;
}

static uint8_t _freq_to_channel(int freq)
{
    /* 2.4 GHz Band */
    if (freq == 2484)
        return 14;
    if (freq >= 2412 && freq < 2484)
        return (freq - 2407) / 5;

    /* 4.9 GHz Band */
    if (freq >= 4910 && freq <= 4980)
        return (freq - 4000) / 5;

    /* 5 GHz Band */
    if (freq > 5000 && freq < 5935)
        return (freq - 5000) / 5;

    /* 6 GHz Band (802.11ax) */
    if (freq == 5935)
        return 2;
    if (freq >= 5950 && freq <= 7115)
        return (freq - 5950) / 5;

    /* 60 GHz Band (802.11ad) */
    if (freq >= 58320 && freq <= 64800)
        return (freq - 56160) / 2160;

    /* Unknown frequency */
    return 0;
}

static int _channel_to_freq(u8 chan, uint8_t band)
{
    int freq = 0;

    if (band == BAND_2G4) {
        if (chan >= 1 && chan <= 13)
            freq = 2407 + chan * 5;
        else if (chan == 14)
            freq = 2484;
    } else if (band == BAND_5G) {
        if (chan >= 182 && chan <= 196)
            freq = 4000 + chan * 5;
        else if (chan > 0 && chan <= 177)
            freq = 5000 + chan * 5;
    } else if (band == BAND_6G) {
        if (chan == 2)
            freq = 5935;
        else if (chan >= 1 && chan <= 233)
            freq = 5950 + chan * 5;
    }

    return freq;
}

/*
 * For example:
 * input
 *     src: "bssid=30:80:9b:98:66:94\nfreq=2467\nssid=asuswifi666\nid=0\nmode=station"
 *     key: "ssid="
 * output
 *     value: "asuswifi666"
 */
static int find_value_by_key(char *src, char *key, char *value)
{
    int len = 0;
    char *pos, *idx_start;

    if (!src || !key || !value)
        return -1;

    pos = strstr(src, key);
    if (pos) {
        idx_start = pos + strlen(key);
        pos = strchr(idx_start, '\n');
        if (pos) {
            len = pos - idx_start;
            memcpy(value, idx_start, len);
            value[len] = '\0';
        }
    }

    return len;
}

static uint8_t string_to_channel(char *freq_str)
{
    int freq;

    freq = (freq_str[0] - '0') * 1000 + (freq_str[1] - '0') * 100 +
           (freq_str[2] - '0') * 10 + (freq_str[3] - '0');

    return _freq_to_channel(freq);
}

/*
 * Parse a security string into BWIFI_SEC_TYPE_T. Handles both formats:
 *   - SCAN_RESULTS "flags" field, e.g. "[WPA2-PSK+SAE-CCMP]"
 *   - STATUS "key_mgmt=" value, e.g. "SAE", "WPA2-PSK", "FT-PSK"
 *
 * The two formats share the same core AKM fields (WPA/WPA2/SAE/WEP), differing
 * only in presentation form (prefix vs bare word, "NONE"), so one function can
 * serve both without a mode flag.
 */
static BWIFI_SEC_TYPE_T string_to_security(const char *secu_str)
{
    BWIFI_SEC_TYPE_T type;
    uint8_t secu_wpa = 0, secu_wpa2 = 0, secu_wpa3 = 0, secu_wep = 0;

    if (secu_str == NULL)
        return BWIFI_SECURITY_UNSPEC;

    /*
     * SAE: matches both "WPA2-PSK+SAE" (SCAN_RESULTS) and bare "SAE" (STATUS),
     * and covers "SAE-EXT-KEY", "FT-SAE", etc.
     */
    if (strstr(secu_str, "SAE"))
        secu_wpa3 = 1;

    /*
     * WPA2: needs WPA2 or FT prefix plus PSK or EAP. In SCAN_RESULTS "WPA2-" is
     * always present for RSN IEs; SAE alone does not mean WPA2. In STATUS,
     * "FT-PSK" / "FT-EAP" have no "WPA2-" prefix.
     */
    if ((strstr(secu_str, "WPA2") || strstr(secu_str, "FT-")) &&
        (strstr(secu_str, "PSK") || strstr(secu_str, "EAP")))
        secu_wpa2 = 1;

    /*
     * WPA1: "WPA-PSK", "WPA/IEEE 802.1X/EAP" (STATUS), "WPA-" (SCAN_RESULTS).
     * "WPA/" won't match "WPA2/" since position 3 differs.
     */
    if (strstr(secu_str, "WPA-") || strstr(secu_str, "WPA/"))
        secu_wpa = 1;

    if (strstr(secu_str, "WEP"))
        secu_wep = 1;

    /* Contradiction: secure combo plus WEP, or all three levels enabled */
    if (((secu_wpa || secu_wpa2 || secu_wpa3) && secu_wep) ||
        (secu_wpa && secu_wpa2 && secu_wpa3))
        return BWIFI_SECURITY_UNSPEC;

    if (secu_wpa && secu_wpa2)
        type = BWIFI_SECURITY_WPA_WPA2;
    else if (secu_wpa2 && secu_wpa3)
        type = BWIFI_SECURITY_WPA3_SAE_WPA2;
    else if (secu_wpa)
        type = BWIFI_SECURITY_WPA;
    else if (secu_wpa2)
        type = BWIFI_SECURITY_WPA2;
    else if (secu_wpa3)
        type = BWIFI_SECURITY_WPA3_SAE;
    else if (secu_wep)
        type = BWIFI_SECURITY_WEP40;
    else
        type = BWIFI_SECURITY_NONE;

    return type;
}

#define SECURITY_CAPA_NONE  BIT(0)
#define SECURITY_CAPA_WEP   BIT(1)
#define SECURITY_CAPA_WPA   BIT(2)
#define SECURITY_CAPA_WPA2  BIT(3)
#define SECURITY_CAPA_WPA3  BIT(4)

#define SECURITY_CAPA_WPA_WPA2_MASK         SECURITY_CAPA_WPA | SECURITY_CAPA_WPA2
#define SECURITY_CAPA_WPA2_WPA3_MASK        SECURITY_CAPA_WPA2 | SECURITY_CAPA_WPA3
#define SECURITY_CAPA_WPA_MASK              SECURITY_CAPA_WPA | SECURITY_CAPA_WPA2 | \
                                            SECURITY_CAPA_WPA3
#define SECURITY_CAPA_MASK                  SECURITY_CAPA_NONE | SECURITY_CAPA_WEP | \
                                            SECURITY_CAPA_WPA_MASK

static uint8_t security_type_to_capab(uint8_t sec_type)
{
    if (sec_type == BWIFI_SECURITY_NONE) {
        return SECURITY_CAPA_NONE;
    } else if (sec_type == BWIFI_SECURITY_WEP40 ||
               sec_type == BWIFI_SECURITY_WEP104) {
        return SECURITY_CAPA_WEP;
    } else if (sec_type == BWIFI_SECURITY_WPA) {
        return SECURITY_CAPA_WPA;
    } else if (sec_type == BWIFI_SECURITY_WPA2) {
        return SECURITY_CAPA_WPA2;
    } else if (sec_type == BWIFI_SECURITY_WPA_WPA2) {
        return SECURITY_CAPA_WPA_WPA2_MASK;
    } else if (sec_type == BWIFI_SECURITY_WPA3_SAE) {
        return SECURITY_CAPA_WPA3;
    } else if (sec_type == BWIFI_SECURITY_WPA3_SAE_WPA2) {
        return SECURITY_CAPA_WPA2_WPA3_MASK;
    } else {
        return SECURITY_CAPA_MASK;
    }
}

static char *create_net_cfg(struct bwifi_network_config *config)
{
    char *net_cfg, *pos, *end, *tmp;
    int cfg_buflen = 512;
    int ret, passwd_len;
    uint8_t sec_capab = security_type_to_capab(config->sec_type);

    net_cfg = malloc(cfg_buflen);
    if (net_cfg == NULL) {
        TRACE(0, "%s: Failed to malloc net_cfg buffer", __func__);
        return NULL;
    }

    pos = net_cfg;
    end = pos + cfg_buflen;

    if (config->ssid_len > 0) {
        ret = snprintf(pos, end - pos, "ssid P\"%s\"\n",
                       ssid_generate_txt(config->ssid, config->ssid_len));
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
    }

    if (!net_is_zero_mac(config->bssid)) {
        ret = snprintf(pos, end - pos, "bssid %02x:%02x:%02x:%02x:%02x:%02x\n",
                       config->bssid[0], config->bssid[1], config->bssid[2],
                       config->bssid[3], config->bssid[4], config->bssid[5]);
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
    }

    /**
     * Fill key_mgmt in the order consistent with wpa_config_write_key_mgmt(),
     * since we will retrieve it from supplicant and compare when reconnect.
     */
    ret = snprintf(pos, end - pos, "key_mgmt");
    if (ret < 0 || ret >= (end - pos))
        goto err;
    pos += ret;
    tmp = pos;
    passwd_len = strlen((char *)config->passwd);
    if (passwd_len) {
        if (passwd_len >= 8 && passwd_len < 64 && (sec_capab != SECURITY_CAPA_NONE)) { // ASCII passphrase
            if (sec_capab & (SECURITY_CAPA_WPA_WPA2_MASK)) {
                ret = snprintf(pos, end - pos, " WPA-PSK");
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
#ifdef IEEE80211R_SUPPORT
                ret = snprintf(pos, end - pos, " FT-PSK");
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
#endif
#ifdef IEEE80211W_SUPPORT
                ret = snprintf(pos, end - pos, " WPA-PSK-SHA256");
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
#endif
            }
#ifdef SAE_SUPPORT
            if (sec_capab & SECURITY_CAPA_WPA3) {
                ret = snprintf(pos, end - pos, " SAE");
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
            }
#endif
#ifdef WAPI_SUPPORT
            ret = snprintf(pos, end - pos, " WAPI-PSK");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
#endif
#ifdef IEEE8021X_SUPPORT
            ret = snprintf(pos, end - pos, " WPA-EAP");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
#endif
#ifdef WEP_SUPPORT
            if (passwd_len == 13 && (sec_capab & SECURITY_CAPA_WEP)) { // WEP ASCII passphrase
                ret = snprintf(pos, end - pos,
                            " NONE\nwep_key0 \"%s\"",config->passwd);
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
            } else if ((passwd_len == 10 || passwd_len == 26) &&
                      (sec_capab & SECURITY_CAPA_WEP)) { // WEP Hex string passphrase
                uint8_t passwd[17] = {0};
                if (!hexstring2bin((const char *)config->passwd, passwd,
                    passwd_len / 2)) {
                    ret = snprintf(pos, end - pos,
                                " NONE\nwep_key0 %s", config->passwd);
                    if (ret < 0 || ret >= (end - pos))
                        goto err;
                    pos += ret;
                }
            }
#endif
            if (tmp == pos) {
                goto sec_err;
            }
            ret = snprintf(pos, end - pos, "\npsk \"%s\"\n", config->passwd);
        } else if (passwd_len == 64 && (sec_capab & (SECURITY_CAPA_WPA_WPA2_MASK))) { // Hex string PMK
            ret = snprintf(pos, end - pos, " WPA-PSK");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
#ifdef IEEE80211R_SUPPORT
            ret = snprintf(pos, end - pos, " FT-PSK");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
#endif
#ifdef IEEE80211W_SUPPORT
            ret = snprintf(pos, end - pos, " WPA-PSK-SHA256");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
#endif
            ret = snprintf(pos, end - pos, "\npsk %s\n", config->passwd);
        }
#ifdef WEP_SUPPORT
        else if (passwd_len == 5 && (sec_capab & SECURITY_CAPA_WEP)) { // WEP ASCII passphrase
            ret = snprintf(pos, end - pos,
                           " NONE\nwep_key0 \"%s\"\n",
                           config->passwd);
        }
#endif
        else {
            goto sec_err;
        }
    } else if (sec_capab & SECURITY_CAPA_NONE) {
        ret = snprintf(pos, end - pos, " NONE");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
#ifdef OWE_SUPPORT
        ret = snprintf(pos, end - pos, " OWE");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
#endif
#ifdef IEEE8021X_SUPPORT
        ret = snprintf(pos, end - pos, " WPA-EAP");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
#endif
        ret = snprintf(pos, end - pos, "\n");
    } else {
        goto sec_err;
    }

    if (ret < 0 || ret >= (end - pos))
        goto err;
    pos += ret;

    if ((sec_capab & SECURITY_CAPA_WPA2) && !(sec_capab & SECURITY_CAPA_WPA)) {
        ret = snprintf(pos, end - pos, "proto RSN\n");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
    } else if ((sec_capab & SECURITY_CAPA_WPA) && !(sec_capab & SECURITY_CAPA_WPA2)) {
        ret = snprintf(pos, end - pos, "proto WPA\n");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
    }

#ifdef IEEE8021X_SUPPORT
    if (config->eap_type == BWIFI_EAP_PEAP) {
        ret = snprintf(pos, end - pos, "eap PEAP\n");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
        if (config->identity) {
            ret = snprintf(pos, end - pos, "identity \"%s\"\n", config->identity);
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
        }
        if (config->passwd) {
            ret = snprintf(pos, end - pos, "password \"%s\"\n", config->passwd);
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
        }
        if (config->phase2_type == BWIFI_EAP_MD5) {
            ret = snprintf(pos, end - pos, "phase2 \"auth=MD5\"\n");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
        }
        if (config->phase2_type == BWIFI_EAP_GTC) {
            ret = snprintf(pos, end - pos, "phase2 \"auth=GTC\"\n");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
        }
        if (config->phase2_type == BWIFI_EAP_MSCHAPV2) {
            ret = snprintf(pos, end - pos, "phase2 \"auth=BWIFI_EAP_MSCHAPV2\"\n");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
        }
    } else if (config->eap_type == BWIFI_EAP_TLS) {
        ret = snprintf(pos, end - pos, "eap TLS\n");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
        if (config->identity) {
            ret = snprintf(pos, end - pos, "identity \"%s\"\n", config->identity);
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;
        }
        ret = snprintf(pos, end - pos, "client_cert \"blob://clent_cert_blob\"\n");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;

        ret = snprintf(pos, end - pos, "private_key \"blob://parivate_key_blob\"\n");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
    }
#endif

    ret = snprintf(pos, end - pos, "scan_ssid %d\n", config->hidden ? 1 : 0);
    if (ret < 0 || ret >= (end - pos))
        goto err;
    pos += ret;

#ifdef IEEE80211W_SUPPORT
    if (config->mfp >= 0 && config->mfp <= 2) {
        ret = snprintf(pos, end - pos, "ieee80211w %d\n", config->mfp);
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;
    }
#endif

    return net_cfg;

sec_err:
    TRACE(0, "%s: Security error: passwd length=%d, sec_capab=0x%x",
          __func__, passwd_len, sec_capab);

err:
    free(net_cfg);
    return NULL;
}

static bool compare_net_cfg_item(int vif_idx, char *net_cfg, int nid, char *item)
{
    #define TEMP_STRING_LEN (64)

    char res[TEMP_STRING_LEN], *item_str, *item_end;
    int res_len = TEMP_STRING_LEN, ret;
    bool match = false;

    // TRACE(0, "net_cfg:%s | item:%s", net_cfg, item);

    item_end = NULL;
    memset(res, 0, TEMP_STRING_LEN);

    item_str = strstr(net_cfg, item);
    if (!item_str) {
        // Set default value, refer to wpa_config_set_network_defaults()
        if (!strcmp(item, "proto")) {
            item_str = "proto WPA RSN";
        } else if (!strcmp(item, "ieee80211w")) {
            item_str = "ieee80211w 3";
        }
    } else {
        /**
         * After modifying the '\n' in net_cfg to '\0', it is necessary
         * to restore it to '\n' at the end of the function.
         */
        item_end = strstr(item_str, "\n");
        *item_end = '\0';
    }

    if (item_str) {
        item_str = item_str + strlen(item) + 1;
    }

    ret = wpa_agent_execute_cmd(vif_idx, res, &res_len, 1000, "GET_NETWORK %d %s", nid, item);
    if (ret != 0) {
        TRACE(0, "GET_NETWORK(%d) (%s) failed(%d)", nid, item, ret);
        if (!strcmp(item, "wep_key0") && ret > 0 && !item_str) {
            match = true;
        } else {
            match = false;
        }
    } else {
        if (!strcmp(item, "wep_key0") && item_str) {
            match = true;
        } else if (item_str) {
            TRACE(0, "%s: %s new:%s, old:%s", __func__, item, item_str, res);
            if (!strcmp(res, item_str))
                match = true;
        }
    }

    if (item_end)
        *item_end = '\n';

    return match;
}

static bool network_security_changed(int vif_idx, char *net_cfg, int nid)
{
    if (!compare_net_cfg_item(vif_idx, net_cfg, nid, "key_mgmt"))
        return true;
    if (!compare_net_cfg_item(vif_idx, net_cfg, nid, "proto"))
        return true;
    if (!compare_net_cfg_item(vif_idx, net_cfg, nid, "ieee80211w"))
        return true;
    if (!compare_net_cfg_item(vif_idx, net_cfg, nid, "wep_key0"))
        return true;

    return false;
}

static int wifi_vif_add_network(int vif, struct bwifi_network_config *config)
{
    char *net_cfg;
    int nid, ret;

    net_cfg = create_net_cfg(config);
    if (net_cfg == NULL)
        return -1;

    nid = wpa_agent_find_network(vif, config->ssid, config->ssid_len, config->bssid);
    if (nid >= 0) {
        if (network_security_changed(vif, net_cfg, nid) || vif != STA_VIF) {
            ret = wpa_agent_remove_network(vif, nid);
            if (ret < 0) {
                TRACE(0, "%s: Remove the existed network %d failed!", __func__, nid);
            }
        } else {
            ret = wpa_agent_set_network(vif, net_cfg, nid);
            if (ret < 0) {
                TRACE(0, "%s: Update network %d failed, remove it.", __func__, nid);
                ret = wpa_agent_remove_network(vif, nid);
                if (ret < 0) {
                    TRACE(0, "%s: Remove the existed network %d failed!", __func__, nid);
                }
            } else {
                TRACE(0, "%s: Update network %d success!", __func__, nid);
                wpa_agent_allow_network_by_nid(vif, nid);
                free(net_cfg);
                return nid;
            }
        }
    }

    ret = wpa_agent_create_network(vif, net_cfg, false);
    if (ret < 0)
        TRACE(0, "%s: Create network failed!", __func__);

    free(net_cfg);
    return ret;
}

int wifi_hal_add_network(uint8_t iftype, struct bwifi_network_config *config)
{
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    return wifi_vif_add_network(vif_idx, config);
}

int wifi_hal_modify_network(uint8_t iftype, struct bwifi_config_item *item)
{
    char *res;
    int ret = 0;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        return -1;
    }

    //ret = wpa_agent_set_network(vif_idx, (char *)item->val, res, ALLOC_REPLY_SIZE);

    free(res);

    return ret;
}

static int wifi_get_networks(int vif_idx, struct bwifi_network_info *network, int *count)
{
    char *res, *pos, *tok, *end, *tmp_tok;
    int res_len = ALLOC_REPLY_SIZE - 1;
    int nid, last_nid = -1, cnt = 0;
    int title_len = strlen("network id / ssid / bssid / flags\n");
    char *str_bssid, *str_disabled;

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        return -1;
    }

    if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 100, "LIST_NETWORKS")) {
        free(res);
        return -1;
    }

    while (res_len > title_len) {
        res[res_len] = '\0';

        pos = strchr(res, '\n');
        if (pos == NULL)
            break;
        pos++;
        tok = strtok_r(pos, "\n", &tmp_tok);
        while (tok)
        {
            TRACE(0, "NETWORK: %s", tok);
            // Parsing out nid
            nid = atoi(tok);
            last_nid = nid;
            if (network) {
                if (cnt >= *count)
                    break;
                network[cnt].nid = nid;

                pos = tok;
                if (!(pos = strchr(pos, '\t')))
                    break;
                if (!(end = strchr(++pos, '\t')))
                    break;
                *end = '\0';
                ssid_parse_txt(pos, network[cnt].ssid, &network[cnt].ssid_len);
                pos = end;
                str_bssid = ++pos;

                if (strstr(str_bssid, "any"))
                    memset(network[cnt].bssid, 0, ETH_ALEN);
                else
                    str2mac(pos, (uint8_t *)&network[cnt].bssid);

                if (!(pos = strchr(pos, '\t')))
                    break;
                str_disabled = ++pos;

                if (strstr(str_disabled, "[P2P-PERSISTENT]"))
                    network[cnt].disabled = 2;
                else if (strstr(str_disabled, "[DISABLED]"))
                    network[cnt].disabled = 1;
                else
                    network[cnt].disabled = 0;
            }
            cnt++;
            // Move to next token
            tok = strtok_r(NULL, "\n", &tmp_tok);
        }
        // Check if there are more results
        res_len = ALLOC_REPLY_SIZE - 1;
        if (wpa_agent_execute_cmd(STA_VIF, res, &res_len, 100,
                                  "LIST_NETWORKS LAST_ID=%d", last_nid))
            break;
    }

    *count = cnt;

    free(res);

    return 0;
}

int wifi_hal_get_networks(uint8_t iftype, struct bwifi_network_info *network, int count)
{
    int ret = -1;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    if ((count < 0) || ((count > 0) && (network == NULL))) {
        TRACE(0, "%s: invalid args", __func__);
        return -1;
    }

    if (count == 0) {
        network = NULL;
    }

    ret = wifi_get_networks(vif_idx, network, &count);
    if (ret < 0) {
        TRACE(0, "Failed to get networks! ret:%d", ret);
        return -1;
    }

    return count;
}

int wifi_hal_del_network(uint8_t iftype, struct bwifi_network_config *config)
{
    int ret = -1;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    if (config) {
        int nid = -1;
        nid = wpa_agent_find_network(vif_idx, config->ssid, config->ssid_len, config->bssid);
        if (nid >= 0) {
            ret = wpa_agent_remove_network(vif_idx, nid);
            if (ret < 0) {
                TRACE(0, "%s: Failed to remove network %s!", __func__, config->ssid);
                return -1;
            }
        } else {
            TRACE(0, "%s: Cannot find network %s in supplicant!", __func__, config->ssid);
            return -2;
        }
    } else {
        ret = wpa_agent_remove_network(vif_idx, -1);
        if (ret < 0) {
            TRACE(0, "%s: Failed to remove all networks!", __func__);
            return -1;
        }
    }

    return 0;
}

int wifi_hal_enable_network(uint8_t iftype, int nid)
{
    char str[30];
    int ret;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    if (nid == -1)
        ret = snprintf(str, sizeof(str), "all");
    else
        ret = snprintf(str, sizeof(str), "%d no-connect", nid);

    if (ret < 0 || ret >= sizeof(str))
        return -1;

    if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 100, "ENABLE_NETWORK %s", str))
        return -1;

    if (nid == -1)
        wpa_agent_allow_any_network(vif_idx);
    else
        wpa_agent_allow_network_by_nid(vif_idx, nid);

    return 0;
}

int wifi_hal_disable_network(uint8_t iftype, int nid)
{
    char str[20];
    int ret;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    if (nid == -1)
        ret = snprintf(str, sizeof(str), "all");
    else
        ret = snprintf(str, sizeof(str), "%d", nid);

    if (ret < 0 || ret >= sizeof(str))
        return -1;

    if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 100, "DISABLE_NETWORK %s", str))
        return -1;

    return 0;
}

int wifi_hal_scan(uint8_t iftype)
{
    char res[15];
    int res_len;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    res_len = sizeof(res);
    if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 100, "SCAN TYPE=ONLY"))
        return -1;

    return 0;
}

int wifi_hal_config_scan(uint8_t iftype, struct bwifi_scan_config *scan_config)
{
    char req[256];
    char res[15];
    char *pos, *end;
    int res_len, ret;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    pos = req;
    end = pos + sizeof(req);

    ret = snprintf(pos, end - pos, "SCAN TYPE=ONLY");
    if (ret < 0 || ret >= (end - pos))
        goto err;
    pos += ret;

    /* Channel has higher priority than band */
    if (scan_config->channels || scan_config->channels_6g) {
        int i = 0, j = 0, freq;

        ret = snprintf(pos, end - pos, " freq=");
        if (ret < 0 || ret >= (end - pos))
            goto err;
        pos += ret;

        if (scan_config->channels) {
            for (i = 0; scan_config->channels[i]; i++) {
                freq = _channel_to_freq(scan_config->channels[i],
                                        scan_config->channels[i] <= 14 ? BAND_2G4 : BAND_5G);
                if (i == 0)
                    ret = snprintf(pos, end - pos, "%d", freq);
                else
                    ret = snprintf(pos, end - pos, ",%d", freq);
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
            }
        }

        if (scan_config->channels_6g) {
            for (j = 0; scan_config->channels_6g[j]; j++) {
                freq = _channel_to_freq(scan_config->channels_6g[j], BAND_6G);
                if (i == 0 && j == 0)
                    ret = snprintf(pos, end - pos, "%d", freq);
                else
                    ret = snprintf(pos, end - pos, ",%d", freq);
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
            }
        }
    } else {
        char band[8] = {0};

        /* 0 - AUTO, 1 - 2G4, 2 - 5G, 3 - 6G */
        if (scan_config->band == 1)
            strcpy(band, "2G");
        else if (scan_config->band == 2)
            strcpy(band, "5G");
        else if (scan_config->band == 3)
            strcpy(band, "6G");
        else if (scan_config->band == 0)
            strcpy(band, "AUTO");
        else
            return -1;

        if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 100, "SET setband %s", band))
            return -1;
    }

    if (scan_config->ssids) {
        struct bwifi_ssid *ssid;

        for (ssid = scan_config->ssids; ssid; ssid = ssid->next) {
            int i = 0;

            ret = snprintf(pos, end - pos, " ssid ");
            if (ret < 0 || ret >= (end - pos))
                goto err;
            pos += ret;

            for (i = 0; i < ssid->ssid_len; i++) {
                ret = snprintf(pos, end - pos, "%02x", ssid->ssid[i]);
                if (ret < 0 || ret >= (end - pos))
                    goto err;
                pos += ret;
            }
        }
    }

    if (scan_config->passive) {
        ret = snprintf(pos, end - pos, " passive=1");
        if (ret < 0 || ret >= (end - pos))
            goto err;
    }

    res_len = sizeof(res);
    if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 100, "%s", req))
        return -1;

    /* restore to default band after config scan if it has changed */
    if (!scan_config->channels && scan_config->band) {
        if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 100, "SET setband AUTO")) {
            TRACE(0, "restore to default band failed\n");
            //return -1;
        }
    }

    return 0;

err:
    TRACE(0, "%s: Not enough buffer for scan req", __func__);
    return -1;
}


int wifi_hal_abort_scan(uint8_t iftype)
{
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 300, "ABORT_SCAN"))
        return -1;

    return 0;
}

/*
 * For example results:
 * bssid / frequency / signal level / flags / ssid
 * 68:d7:9a:c8:04:de       5805    5       [WPA2-PSK-CCMP][ESS]    bes03_5G
 * 68:d7:9a:c8:07:11       5180    -58     [WPA2-PSK-CCMP][ESS]    bes03_5G
 * 6e:d7:9a:c8:07:34       5280    -67     [WPA2-PSK-CCMP][ESS]
 */

int wifi_hal_get_scan_result(uint8_t iftype, struct bwifi_bss_info *result, int count)
{
    char *res, *head;
    int res_len;
    int title_len = strlen("bssid / frequency / signal level / flags / ie / ssid\n");
    int start_id = 0;
    struct bwifi_bss_info *bss;
    char *scan_tok = NULL, *tmp_scan_tok;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        return -1;
    }

    while (start_id < count) {
        res_len = ALLOC_REPLY_SIZE - 1;
        if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 300, "SCAN_RESULTS %d", start_id)) {
            free(res);
            return -1;
        }

        // No more results if only title is fetched
        if (res_len <= title_len)
            break;

        res[res_len] = '\0';
        //TRACE(0, "scan results:\r\n%s", res);

        // skip title
        head = strchr(res, '\n');
        if (head == NULL)
            break;
        head++;
        scan_tok = strtok_r(head, "\n", &tmp_scan_tok);
        while (scan_tok) {
            //TRACE(0, "scan_tok: %s", scan_tok);
            bss = (struct bwifi_bss_info *)(result + start_id);

            head = scan_tok;
            str2mac(head, bss->bssid);

            if (!(head = strchr(head, '\t')))
                break;
            bss->channel = string_to_channel(++head);

            if (!(head = strchr(head, '\t')))
                break;
            bss->rssi = atoi(++head);

            if (!(head = strchr(head, '\t')))
                break;
            bss->security_type = string_to_security(++head);

            if (!(head = strchr(head, '\t')))
                break;
            if (sscanf(++head, "%p %d", (void **)&bss->ie, &bss->ie_length) != 2)
                break;
            if (!(head = strchr(head, '\t')))
                break;
            head++;
            ssid_parse_txt(head, bss->ssid, &bss->ssid_len);

            if (++start_id >= count)
                break;
            // Move to next token
            scan_tok = strtok_r(NULL, "\n", &tmp_scan_tok);
        }
    }

    free(res);
    return start_id;
}

int wifi_hal_flush_scan_result(uint8_t iftype)
{
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    /* Remove BSS entries that have not been updated during the last @flush_age seconds */
    /* 0 - Flush all unused BSS entries */
    int flush_age = 0;

    if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 300, "BSS_FLUSH %d", flush_age)) {
        TRACE(0, "%s failed.", __func__);
        return -1;
    }

    return 0;
}

int wifi_hal_connect(uint8_t iftype)
{
    int ret;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    ret = wpa_agent_connect(vif_idx, NULL);
    if (ret == 0)
        ret = 1;
    return ret;
}

int wifi_hal_wps_bss_find(uint8_t iftype, struct bwifi_bss_info *bss)
{
/*
#ifdef CONFIG_WPS
    return wpas_wps_wildcard_ok(bss->ie, bss->ie_length);
#else
    return -1;
#endif
*/
    return 0;
}

int wifi_hal_wps_connect(uint8_t iftype, uint8_t *bssid)
{
/*
#ifdef CONFIG_WPS
    return wpa_interface_wps_pbc(bssid);
#else
    return -1;
#endif
*/
    return 0;
}

int wifi_hal_disconnect(uint8_t iftype)
{
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    return wpa_agent_disconnect(vif_idx);
}

int wifi_hal_get_current_ssid(uint8_t iftype, uint8_t *ssid, uint8_t *ssid_len)
{
    char *res;
    char ssid_str[SSID_MAX_LEN*4 + 1] = {0};
    int ret, res_len = ALLOC_REPLY_SIZE - 1;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL)
        return -1;

    if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 500, "STATUS")) {
        free(res);
        return -1;
    }

    res[res_len] = '\0';
    ret = find_value_by_key(res, "\nssid=", ssid_str);

    if (ret > 0) {
        ssid_parse_txt(ssid_str, ssid, ssid_len);
    } else {
        *ssid_len = 0;
    }

    free(res);
    return (ret > 0) ? 0 : -1;
}

int wifi_hal_get_current_bssid(uint8_t iftype, uint8_t *bssid)
{
    char *res, bssid_str[18];
    int ret, res_len = ALLOC_REPLY_SIZE - 1;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        return -1;
    }

    if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 500, "STATUS")) {
        free(res);
        return -1;
    }

    res[res_len] = '\0';
    ret = find_value_by_key(res, "bssid=", bssid_str);
    if (ret > 0)
        str2mac(bssid_str, bssid);

    free(res);
    return (ret > 0) ? 0 : -1;
}

int wifi_hal_get_current_bss_capa(uint8_t iftype, struct bwifi_bss_capa *capa)
{
    char *res;
    char val[64];
    int res_len = ALLOC_REPLY_SIZE - 1;
    int ret;
    int vif_idx = vif_type_to_sta_idx(iftype);

    if (capa == NULL || vif_idx < 0)
        return -1;

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL)
        return -1;

    if (wpa_agent_execute_cmd(vif_idx, res, &res_len, 500, "STATUS")) {
        free(res);
        return -1;
    }
    res[res_len] = '\0';

    /* bssid */
    ret = find_value_by_key(res, "bssid=", val);
    if (ret > 0)
        str2mac(val, capa->bssid);

    /* key_mgmt -> sec_type */
    capa->sec_type = BWIFI_SECURITY_UNSPEC;
    ret = find_value_by_key(res, "\nkey_mgmt=", val);
    if (ret > 0)
        capa->sec_type = string_to_security(val);

    /*
     * WEP shares key_mgmt=NONE with open network, tell them apart by
     * pairwise_cipher, which is "WEP-40" / "WEP-104" for WEP.
     */
    if (capa->sec_type == BWIFI_SECURITY_NONE) {
        ret = find_value_by_key(res, "\npairwise_cipher=", val);
        if (ret > 0) {
            if (strstr(val, "WEP-104"))
                capa->sec_type = BWIFI_SECURITY_WEP104;
            else if (strstr(val, "WEP-40"))
                capa->sec_type = BWIFI_SECURITY_WEP40;
        }
    }

    /*
     * wifi_generation -> wifi_proto. wpa_supplicant only reports
     * "wifi_generation=" when HT or above has been negotiated; a missing
     * key keeps the PROTOCOL_LEGACY default below.
     */
    capa->wifi_proto = PROTOCOL_LEGACY;
    ret = find_value_by_key(res, "\nwifi_generation=", val);
    if (ret > 0) {
        int gen = atoi(val);
        switch (gen) {
        case 4:
            capa->wifi_proto = PROTOCOL_HT;
            break;
        case 5:
            capa->wifi_proto = PROTOCOL_VHT;
            break;
        case 6:
            capa->wifi_proto = PROTOCOL_HE;
            break;
        case 7:
            capa->wifi_proto = PROTOCOL_EHT;
            break;
        default:
            if (gen < 4)
                capa->wifi_proto = PROTOCOL_LEGACY;
            else
                capa->wifi_proto = PROTOCOL_EHT; /* newest known 802.11be and later */
            break;
        }
    }

    free(res);
    return 0;
}

int wifi_hal_get_dev_mac(uint8_t iftype, uint8_t *addr)
{
    int vif_idx, ret;

    memset(addr, 0, ETH_ALEN);
    vif_idx = vif_type_to_idx(iftype);
    if (vif_idx < 0) {
        return -1;
    }

    ret = rwnx_cntrl_get_dev_mac(vif_idx, addr);
    if (ret) {
        TRACE(0, "%s failed.", __func__);
    }

    return ret;
}

int wifi_hal_get_current_rate(void)
{
    //return get_cur_tx_rate();
    return 0;
}

int wifi_hal_get_station_linkinfo(uint8_t *mac_addr, uint8_t id, void *arg)
{
    uint8_t addr[ETH_ALEN];

    if (mac_addr)
        memcpy(addr, mac_addr, ETH_ALEN);
    else if (wifi_hal_get_current_bssid(WIFI_IF_STATION, addr) != 0)
        return -1;

    return rwnx_cntrl_get_station_linkinfo(addr, id, arg);
}

int wifi_hal_set_ifa_ip(uint8_t iftype, uint32_t *ip)
{
    uint8_t vif_idx;
    int ret;

    vif_idx = vif_type_to_idx(iftype);
    if (vif_idx < 0) {
        return -1;
    }

    ret = rwnx_cntrl_set_ifa_ip_addr(vif_idx, ip);
    if (ret != 0)
        TRACE(0, "Failed to set ip addr on vif%d!", vif_idx);

    return ret;
}

int wifi_hal_work_channel_notify(uint8_t iftype, uint8_t ch)
{
    return 0;
}

static void _wifi_init_parameter(void)
{
    uint8_t dflt_mac_addr[ETH_ALEN] = {0x06, 0x80, 0xe1, 0x33, 0x44, 0x00};
    POSSIBLY_UNUSED char *tmp_country_code = NULL;
#if USE_RANDOM_MAC
    get_random_bytes(&dflt_mac_addr[1], 5);
    TRACE(0, "use random mac: " TR_MACSTR "\n", TR_MAC2STR(dflt_mac_addr));
    // factory_section_set_wifi_address(dflt_mac_addr);
#else
#ifdef FLASH_NV_FACTORY
    uint8_t *wifi_address = NULL;
    wifi_address = factory_section_get_wifi_address();
    if (wifi_address && net_is_valid_mac(wifi_address)) {
        memcpy(dflt_mac_addr, wifi_address, ETH_ALEN);
        TRACE(0, "use mac from factory: " TR_MACSTR "\n", TR_MAC2STR(dflt_mac_addr));
    }
#endif
#endif

    if (dflt_mac_addr[3] == 0 && dflt_mac_addr[4] == 0 && dflt_mac_addr[5] == 0) {
        get_random_bytes(&dflt_mac_addr[3], 3);
        TRACE(0, "update mac to: " TR_MACSTR "\n", TR_MAC2STR(dflt_mac_addr));
        // factory_section_set_wifi_address(dflt_mac_addr);
    }

    // Set mac addr to driver
    if (rwnx_cntrl_set_mac_addr(dflt_mac_addr))
        TRACE(0, "Failed to set mac addr to driver!\n");

#ifdef FLASH_NV_FACTORY
    tmp_country_code = factory_section_get_country_code();
    if (tmp_country_code != NULL) {
        memcpy(_country_code, tmp_country_code, BWIFI_MAX_COUNTRY_CODE_SIZE);
        TRACE(0, "Set factory country code=%c%c\n", *tmp_country_code, *(tmp_country_code + 1));
    } else
#endif
    {
#if defined(COUNTRY_US)
        strcpy(_country_code, "US");
#elif defined(COUNTRY_EU)
        strcpy(_country_code, "DE");
#elif defined(COUNTRY_CN)
        strcpy(_country_code, "CN");
#else
        strcpy(_country_code, "WW");
#endif
    }

    // Set country code to driver
    if (rwnx_cntrl_set_country_code(_country_code)) {
        TRACE(0, "Failed to set country code to driver!\n");
    }

    // TODO: other parameters set
}

int wifi_hal_init(uint8_t flag)
{
    if (flag == WIFI_RUN_RESET_MODE) {
        TRACE(0, "RESET mode is not supported now!!");
        return -1;
    }

    net_init();

    _wifi_init_parameter();

    if (rwnx_wifi_init()) {
        TRACE(0, "Initialize wifi driver failed!\n");
        return -1;
    }

    // WPA supplicant environment
    if (wpa_agent_init()) {
        TRACE(0, "Initialize WPA agent failed!\n");
        rwnx_wifi_deinit();
        return -1;
    }

    return 0;
}

int wifi_hal_deinit(uint8_t flag)
{
    if (wpa_agent_deinit()) {
        TRACE(0, "Deinitialize WPA agent failed!\n");
        return -1;
    }

    rwnx_wifi_deinit();

#ifdef NET_DEINIT_ENABLE
    if (flag & WIFI_DEINIT_FLAG_NET)
        net_deinit();
#endif

    return 0;
}

int wifi_hal_add_if(uint8_t iftype)
{
    int vif_idx = vif_type_to_idx(iftype);
    uint8_t vif_mode = vif_type_to_mode(iftype);

    if (vif_idx < 0 || vif_mode == 0xFF) {
        return -1;
    }

    if (wpa_agent_add_vif(vif_idx, vif_mode)) {
        TRACE(0, "Add interface failed idx=%d\n", vif_idx);
        return -1;
    }

    return 0;
}

int wifi_hal_del_if(uint8_t iftype)
{
    int vif_idx = vif_type_to_idx(iftype);

    if (vif_idx < 0) {
        return -1;
    }

    if (wpa_agent_remove_vif(vif_idx)) {
        TRACE(0, "Remove interface failed idx=%d\n", vif_idx);
        return -1;
    }

    return 0;
}

int wifi_hal_power_on(uint8_t onoff)
{
#if 0 //FIXME: 2005
    if (onoff) {
        whops.power_status = 0;
        wifi_init_dual_band(wifi_param.band, WIFI_RUN_NORMAL_MODE);
        detect_wifi_card(NULL);
    } else {
        whops.power_status = 1;
        wpa_interface_disconnect();
        remove_wifi_card();
        hal_cmu_wifi_reset_set();
        hal_cmu_wifi_clock_disable();
        hal_psc_wifi_disable();
    }
#endif
    return 0;
}

int wifi_hal_ps_mode_set(uint8_t iftype, uint8_t ps)
{
    uint8_t vif_idx;

    vif_idx = vif_type_to_idx(iftype);
    if (vif_idx < 0) {
        return -1;
    }

    return rwnx_cntrl_set_ps_mode(vif_idx, ps);
}

uint8_t get_band(uint8_t channel, bool is_6ghz)
{
    if (is_6ghz)
        return BAND_6G;
    else if (channel > 14)
        return BAND_5G;
    else
        return BAND_2G4;
}

#ifdef __AP_MODE__
static int8_t get_sec_channel_offset(uint8_t pri_channel)
{
    if (pri_channel >=1 && pri_channel <= 13)
        return pri_channel > 6 ? -1 : 1;
    else if (pri_channel >= 36 && pri_channel <= 64)
        return (((pri_channel - 36) / 4) & 1) ? -1 : 1;
    else  if (pri_channel >= 100 && pri_channel <= 144)
        return (((pri_channel - 100) / 4) & 1) ? -1 : 1;
    else  if (pri_channel >= 149 && pri_channel <= 161)
        return (((pri_channel - 149) / 4) & 1) ? -1 : 1;
    else
        TRACE(0, "40/80MHz channel width not supported on primary channel %d\n",
              pri_channel);

    return 0;
}

static uint16_t get_center1_freq(uint16_t prim20_freq, uint8_t bandwidth)
{
    if (bandwidth == BAND_WIDTH_20M) {
        return prim20_freq;
    } else if (bandwidth == BAND_WIDTH_40M) {
        if (prim20_freq >= 2412 && prim20_freq <= 2437) {
            return prim20_freq + 10;
        } else if (prim20_freq > 2437 && prim20_freq <= 2472) {
            return prim20_freq - 10;
        } else if (prim20_freq >= 5180 && prim20_freq <= 5720) {
            return ((prim20_freq - 5180) / 40) * 40 + 5190;
        } else if (prim20_freq > 5720 && prim20_freq <= 5885) {
            return ((prim20_freq - 5745) / 40) * 40 + 5755;
        } else if (prim20_freq >= 5955 && prim20_freq <= 7055) {
            return ((prim20_freq - 5955) / 40) * 40 + 5965;
        } else {
            TRACE(0, "40MHz bandwidth not supported on prim20_freq %d\n",
                  prim20_freq);
            return 0;
        }
    } else if (bandwidth == BAND_WIDTH_80M) {
        if (prim20_freq >= 5180 && prim20_freq <= 5240) {
            return 5210;
        } else if (prim20_freq >= 5260 && prim20_freq <= 5320) {
            return 5290;
        } else if (prim20_freq >= 5500 && prim20_freq <= 5560) {
            return 5530;
        } else if (prim20_freq >= 5580 && prim20_freq <= 5640) {
            return 5610;
        } else if (prim20_freq >= 5660 && prim20_freq <= 5720) {
            return 5690;
        } else if (prim20_freq >= 5745 && prim20_freq <= 5805) {
            return 5775;
        } else if (prim20_freq >= 5825 && prim20_freq <= 5885) {
            return 5855;
        } else if (prim20_freq >= 5955 && prim20_freq <= 7055) {
            return ((prim20_freq - 5955) / 80) * 80 + 5985;
        } else {
            TRACE(0, "80MHz bandwidth not supported on prim20_freq %d\n",
                  prim20_freq);
            return 0;
        }
    } else if (bandwidth == BAND_WIDTH_160M) {
        if (prim20_freq >= 5180 && prim20_freq <= 5320) {
            return 5250;
        } else if (prim20_freq >= 5500 && prim20_freq <= 5640) {
            return 5570;
        } else if (prim20_freq >= 5745 && prim20_freq <= 5885) {
            return 5815;
        } else if (prim20_freq >= 5955 && prim20_freq <= 7055) {
            return ((prim20_freq - 5955) / 160) * 160 + 6025;
        } else {
            TRACE(0, "160MHz bandwidth not supported on prim20_freq %d\n",
                  prim20_freq);
            return 0;
        }
    } else if (bandwidth == BAND_WIDTH_320M) {
        if (prim20_freq >= 5955 && prim20_freq <= 6895) {
            return ((prim20_freq - 5955) / 320) * 320 + 6105;
        } else {
            TRACE(0, "320MHz bandwidth not supported on prim20_freq %d\n",
                  prim20_freq);
            return 0;
        }
    }

    TRACE(0, "Not supported channel width on AP mode now\n");
    return 0;
}

static int ap_cfg(struct vif_ap_cfg *cfg)
{
    char *cfg_str, *ptr;
    int res, cfg_str_len = 512;
    int key_len;
    uint32_t akm;

    if (cfg == NULL)
        return -1;

    cfg_str = malloc(cfg_str_len + 1);
    if (!cfg_str)
        return -1;
    ptr = cfg_str;

    // Enable AP mode
    res = snprintf(ptr, cfg_str_len, "mode 2\n");
    if (res < 0 || res >= cfg_str_len)
        goto end;
    ptr += res;
    cfg_str_len -= res;

    // SSID
    res = cfg->ssid_length + 8; // 8 = 'ssid ""\n'
    if (cfg_str_len < res)
        goto end;

    memcpy(ptr, "ssid \"", 6);
    ptr += 6;
    memcpy(ptr, cfg->ssid_array, cfg->ssid_length);
    ptr += cfg->ssid_length;
    *ptr++ = '"';
    *ptr++ = '\n';
    cfg_str_len -= res;

    res = snprintf(ptr, cfg_str_len, "frequency %d\nignore_broadcast_ssid %d\n", cfg->chan_prim20_freq, cfg->hidden);
    if (res < 0 || res >= cfg_str_len)
        goto end;
    ptr += res;
    cfg_str_len -= res;

#ifdef ACS_SUPPORT
    if (cfg->chan_prim20_freq == 0)
    {
        res = snprintf(ptr, cfg_str_len, "acs 1\n");
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
    }
#endif

    if (cfg->mode == AP_MODE_NON_HT)
    {
        res = snprintf(ptr, cfg_str_len, "ht 0\n");
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
    }
    else
    {
        int freq_offset = cfg->chan_center1_freq - cfg->chan_prim20_freq;
        int vht = 0, he = 0, ht40 = 0, chwidth = 0;

        if (((cfg->mode == AP_MODE_AUTO) || (cfg->mode >= AP_MODE_VHT)) &&
            (cfg->chan_band == BAND_5G))
            vht = 1;

        if (((cfg->mode == AP_MODE_AUTO) || (cfg->mode == AP_MODE_HE)))
            he = 1;

        if (cfg->chan_type == BAND_WIDTH_20M)
        {
            if (
#ifndef ACS_SUPPORT
                !cfg->chan_prim20_freq ||
#endif
                freq_offset != 0)
                goto end;
        }
        else if (cfg->chan_type == BAND_WIDTH_40M)
        {
            if (freq_offset == -10)
                ht40 = -1;
            else if (freq_offset == 10)
                ht40 = 1;
            else
                goto end;
        }
        else if (cfg->chan_type == BAND_WIDTH_80M)
        {
            if (cfg->mode == AP_MODE_HT)
                goto end;

            if ((freq_offset == 10) || (freq_offset == -30))
                ht40 = -1;
            else if ((freq_offset == -10) || (freq_offset == 30))
                ht40 = 1;
            else
                goto end;

            chwidth = 1;
        }
        else
        {
            // not supported
            goto end;
        }

        res = snprintf(ptr, cfg_str_len, "vht %d\nhe %d\nht40 %d\n%smax_oper_chwidth %d\nvht_center_freq1 %d\nvht_center_freq2 %d\n",
                           vht, he, ht40,
                           ht40 ? "ht_no_overlap_check 1\n" : "",
                           chwidth, cfg->chan_center1_freq, cfg->chan_center2_freq);
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
    }

    // Beacon
    if (cfg->bcn_interval == 0)
        cfg->bcn_interval = 100;
    else if (cfg->bcn_interval < 15)
        cfg->bcn_interval = 15;
    if (cfg->dtim_period < 1)
        cfg->dtim_period = 1;
    res = snprintf(ptr, cfg_str_len, "beacon_int %d\ndtim_period %d\n",
                   cfg->bcn_interval, cfg->dtim_period);
    if (res < 0 || res >= cfg_str_len)
        goto end;
    ptr += res;
    cfg_str_len -= res;

    // AKM (remove unsupported ones)
    akm = cfg->akm & (BIT(WPA_AKM_PSK) |
                      BIT(WPA_AKM_PRE_RSN) |
                      #ifdef SAE_SUPPORT
                      BIT(WPA_AKM_SAE) |
                      #endif
                      BIT(WPA_AKM_NONE));
    if (!akm)
        goto end;

    key_len = strlen(cfg->key);
    if (akm & BIT(WPA_AKM_NONE))
    {
        if (cfg->akm & ~BIT(WPA_AKM_NONE))
            goto end;
    }
    else if (akm & BIT(WPA_AKM_PRE_RSN))
    {
        if (akm & BIT(WPA_AKM_PSK))
        {
            if (key_len < 8)
                goto end;

            akm = BIT(WPA_AKM_PSK);
            cfg->unicast_cipher = BIT(WPA_CIPHER_TKIP);
            // WEP is no longer allowed for group cipher so always use TKIP
            cfg->group_cipher =  BIT(WPA_CIPHER_TKIP);
            res = snprintf(ptr, cfg_str_len, "proto WPA\n");
            if (res < 0 || res >= cfg_str_len)
                goto end;
        }
        else if ((key_len == 5) || (key_len == 13))
        {
            akm = BIT(WPA_AKM_NONE);
            res = snprintf(ptr, cfg_str_len, "wep_key0 \"%s\"\nwep_tx_keyidx 0\n",
                           cfg->key);
            if (res < 0 || res >= cfg_str_len)
                goto end;
        }
        else
            goto end;

        if (res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
    }
    else
    {
        if (key_len < 8)
            goto end;
        res = snprintf(ptr, cfg_str_len, "proto RSN\n");
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
    }
    res = 8;
    if (cfg_str_len < res)
        goto end;
    memcpy(ptr, "key_mgmt", res);
    ptr += res;
    cfg_str_len -= res;
    res = wpa_agent_akm_name(akm, ptr, cfg_str_len);
    if (res < 0)
        goto end;
    ptr += res;
    cfg_str_len -= res;

    // WPAx config (cipher, PSK, MFP)
    if (akm & (BIT(WPA_AKM_PSK) | BIT(WPA_AKM_SAE)))
    {
        uint32_t group, pairwise;
        uint32_t cipher_supported = 0;

        cipher_supported |= BIT(WPA_CIPHER_TKIP);
        cipher_supported |= BIT(WPA_CIPHER_CCMP);
        #if NX_MAC_HE
        cipher_supported |= BIT(WPA_CIPHER_CCMP_256);
        #endif
        #if NX_MAC_HE
        cipher_supported |= BIT(WPA_CIPHER_GCMP_128) | BIT(WPA_CIPHER_GCMP_256);
        #endif

        // Remove unsupported cipher or set default value if not set
        if (cfg->unicast_cipher)
        {
            pairwise = cfg->unicast_cipher & cipher_supported;
            if (!pairwise)
                goto end;
        }
        else
            pairwise = BIT(WPA_CIPHER_CCMP);

        res = 8;
        if (cfg_str_len < res)
            goto end;
        memcpy(ptr, "pairwise", res);
        ptr += res;
        cfg_str_len -= res;
        res = wpa_agent_cipher_name(pairwise, ptr, cfg_str_len);
        if (res < 0)
            goto end;
        ptr += res;
        cfg_str_len -= res;

        if (cfg->group_cipher)
        {
            group = cfg->group_cipher & cipher_supported;
            if (!group)
                goto end;
        }
        else
            group = BIT(WPA_CIPHER_CCMP);

        res = 5;
        if (cfg_str_len < res)
            goto end;
        memcpy(ptr, "group", res);
        ptr += res;
        cfg_str_len -= res;
        res = wpa_agent_cipher_name(group, ptr, cfg_str_len);
        if (res < 0)
            goto end;
        ptr += res;
        cfg_str_len -= res;

        res = snprintf(ptr, cfg_str_len, "psk \"%s\"\n", cfg->key);
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;

        #ifdef IEEE80211W_SUPPORT
        if (cfg->mfp < 0 || cfg->mfp > 2)
            goto end;

        res = snprintf(ptr, cfg_str_len, "ieee80211w %d\n", cfg->mfp);
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
        #endif
    }

    // Extra user config
    if (cfg->extra_cfg)
    {
        res = snprintf(ptr, cfg_str_len, "%s", cfg->extra_cfg);
        if (res < 0 || res >= cfg_str_len)
            goto end;
        ptr += res;
        cfg_str_len -= res;
    }

    res = wpa_agent_create_network(AP_VIF, cfg_str, false);

  end:
    if (res > 0)
    {
        if (res >= cfg_str_len)
        {
            TRACE(0, "Missing at least %d character for wpa_supplicant config (AP)\n",
                  res - cfg_str_len);
        }
        else
        {
            TRACE(0, "Invalid AP config: chan_freq=%d akm=%08x unicast=%08x group=%08x key_len=%d str=%s\n",
                  cfg->chan_prim20_freq, cfg->akm, cfg->unicast_cipher,
                  cfg->group_cipher, strlen(cfg->key), cfg_str);
        }
        res = -1;
    }

    free(cfg_str);

    return res;
}

int wifi_hal_softap_start(void)
{
    int res;

    res = (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 500, "AP_SCAN 2") |
           wpa_agent_enable_network(AP_VIF));

    if (res)
        wpa_agent_remove_vif(AP_VIF);

    return res;
}

int wifi_hal_softap_stop(void)
{
    wpa_agent_remove_vif(AP_VIF);
#ifdef SOFTAP_USE_STA_MAC
    wpa_agent_add_vif(STA_VIF, WPA_INTERFACE_MODE_STA);
#endif
    return 0;
}

int wifi_hal_softap_config_set(struct bwifi_ap_info *info)
{
#define DEF_BCN_PERIOD  100
#define DEF_DTIM_PERIOD 2

    struct vif_ap_cfg cfg;
    int res = 0;

#ifdef SOFTAP_USE_STA_MAC
    wpa_agent_remove_vif(STA_VIF);
#endif
    if (wpa_agent_add_vif(AP_VIF, WPA_INTERFACE_MODE_AP))
        return -1;

    if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 100, "SET country %s", _country_code))
        return -1;

    memset(&cfg, 0, sizeof(struct vif_ap_cfg));
    cfg.ssid_length = info->ssid_len;
    memcpy(cfg.ssid_array, info->ssid, cfg.ssid_length);
    cfg.hidden = info->hidden;
    cfg.chan_type = info->bandwidth;
    cfg.chan_band = get_band(info->channel, info->is_6ghz);

    cfg.chan_prim20_freq = _channel_to_freq(info->channel, cfg.chan_band);
    cfg.chan_center1_freq = get_center1_freq(cfg.chan_prim20_freq, cfg.chan_type);

    if (!info->bcn_int)
        cfg.bcn_interval = DEF_BCN_PERIOD;
    else
        cfg.bcn_interval = info->bcn_int;

    if (!info->dtim)
        cfg.dtim_period = DEF_DTIM_PERIOD;
    else
        cfg.dtim_period = info->dtim;

    cfg.mode = AP_MODE_AUTO;

    switch (info->security) {
    case BWIFI_SECURITY_NONE:
        cfg.akm = BIT(WPA_AKM_NONE);
        break;
    case BWIFI_SECURITY_WPA:
        cfg.akm = BIT(WPA_AKM_PRE_RSN) | BIT(WPA_AKM_PSK);
        // HT shoud be disabled when using TKIP according 802.11n-2009 spec.
        cfg.mode = AP_MODE_NON_HT;
        break;
    case BWIFI_SECURITY_WPA2:
        cfg.akm = BIT(WPA_AKM_PSK);
        break;
    case BWIFI_SECURITY_WPA_WPA2:
        cfg.akm = BIT(WPA_AKM_PSK);
        break;
    case BWIFI_SECURITY_WPA3_SAE:
        cfg.akm = BIT(WPA_AKM_SAE);
        // Management Frame Protection (mfp=Required) is mandatory for WPA3.
        cfg.mfp = 2;
        break;
    case BWIFI_SECURITY_WPA3_SAE_WPA2:
        cfg.akm = BIT(WPA_AKM_SAE) | BIT(WPA_AKM_PSK);
        cfg.mfp = 2;
        break;
    default:
        cfg.akm = BIT(WPA_AKM_NONE);
        break;
    }

    if (strlen(info->passwd) && strlen(info->passwd) < 64)
        strcpy(cfg.key, info->passwd);

    res = ap_cfg(&cfg);

    if (res < 0) {
        wpa_agent_remove_vif(AP_VIF);
#ifdef SOFTAP_USE_STA_MAC
        wpa_agent_add_vif(STA_VIF, WPA_INTERFACE_MODE_STA);
#endif
    } else {
        if (info->adhoc_flags) {
            bool silent = false;

            if (info->adhoc_flags & BWIFI_ADHOC_SILENT)
                silent = true;
            rwnx_cntrl_adhoc_config_set(silent);
        }
    }

    return res;
}

int wifi_hal_softap_peer_num_set(int num)
{
    if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 100, "SET max_num_sta %d", num))
        return -1;

    return 0;
}

int wifi_hal_softap_vendor_elements_set(const uint8_t *ie, size_t ie_len)
{
    if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 600, "SET ap_vendor_elements %s", ie)) {
        TRACE(0, "%s SET ap_vendor_elements failed.", __func__);
        return -1;
    }

    if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 600, "UPDATE_BEACON")) {
        TRACE(0, "%s UPDATE_BEACON failed.", __func__);
        return -1;
    }

    return 0;
}

int wifi_hal_softap_peer_query(struct bwifi_mac_addr *mac_list, int count)
{
    int sta_num = 0;
    char mac_str[18];
    char *res;
    int res_len = ALLOC_REPLY_SIZE;

    if (!mac_list || count <= 0) {
        TRACE(0, "%s: invalid param.\n", __func__);
        return -1;
    }

    res = malloc(res_len);
    if (!res) {
        TRACE(0, "%s: Failed to malloc reply buffer\n", __func__);
        return -1;
    }

    if (wpa_agent_execute_cmd(AP_VIF, res, &res_len, 100, "STA-FIRST")) {
        free(res);
        return -1;
    }

    while (res_len >= 17 && sta_num < count) {
        memcpy(mac_str, res, 17);
        mac_str[17] = '\0';
        str2mac((const char *)mac_str, mac_list[sta_num].mac);
        sta_num++;

        res_len = ALLOC_REPLY_SIZE;
        if (wpa_agent_execute_cmd(AP_VIF, res, &res_len, 100, "STA-NEXT %s",
                                  mac_str))
            break;
    }

    free(res);
    return sta_num;
}

int wifi_hal_softap_disconnect_sta(uint8_t *mac_addr)
{
    if (mac_addr == NULL) {
        TRACE(0, "%s: invalid mac address\n", __func__);
        return -1;
    }

    if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 100, "DEAUTHENTICATE " MACSTR "", MAC2STR(mac_addr))) {
        return -1;
    }

    return 0;
}
#endif

int wifi_hal_channel_switch(uint8_t iftype, uint8_t prim20_channel, uint8_t bandwidth,
                            uint8_t csa_count, uint8_t is_6ghz)
{
    int ret = -1;

#ifdef __AP_MODE__
    int vif_idx;
    int prim20_freq, center1_freq, bw = 20, sec_channel_offset = 0;
    uint8_t band;
    char cmd_buff[100];

    if (iftype == WIFI_IF_SOFTAP)
        vif_idx = AP_VIF;
    else if (iftype == WIFI_IF_P2P)
        vif_idx = P2P_VIF;
    else
        return ret;

    band = get_band(prim20_channel, is_6ghz);
    prim20_freq = _channel_to_freq(prim20_channel, band);

    if (bandwidth == BAND_WIDTH_20M)
        bw = 20;
    else if (bandwidth == BAND_WIDTH_40M)
        bw = 40;
    else if (bandwidth == BAND_WIDTH_80M)
        bw = 80;

    if (bandwidth == BAND_WIDTH_20M) {
        ret = snprintf(cmd_buff, sizeof(cmd_buff), "%d %d bandwidth=%d blocktx ht vht he",
                       csa_count, prim20_freq, bw);
    } else if (bandwidth == BAND_WIDTH_40M || bandwidth == BAND_WIDTH_80M) {
        sec_channel_offset = get_sec_channel_offset(prim20_channel);

        if (!sec_channel_offset)
            return ret;

        center1_freq = get_center1_freq(prim20_freq, bandwidth);
        ret = snprintf(cmd_buff, sizeof(cmd_buff), "%d %d sec_channel_offset=%d center_freq1=%d bandwidth=%d blocktx ht vht he",
                       csa_count, prim20_freq, sec_channel_offset, center1_freq, bw);
    } else {
        TRACE(0, "Not supported bandwidth now!");
        return ret;
    }

    if (ret < 0 || ret >= sizeof(cmd_buff))
        return -1;

    cmd_buff[ret] = '\0';
    ret = wpa_agent_execute_cmd(vif_idx, NULL, NULL, 100, "CHAN_SWITCH %s", cmd_buff);
    if (ret)
        TRACE(0, "Channel switch for vif%d failed!", vif_idx);
#endif

    return ret;
}

int wifi_hal_set_country_code(char *country)
{
#if !defined(ROM_BUILD) && !defined(WIFI_RAMRUN)
    int ret;

    if (country == NULL ||
        strlen(country) > BWIFI_MAX_COUNTRY_CODE_SIZE) {
        TRACE(0, "Invalid country code!\n");
        return -1;
    }

    TRACE(0, "Set country code %c%c\n", country[0], country[1]);

#ifdef FLASH_NV_FACTORY
    ret = factory_section_set_country_code(country);
    if (ret) {
        TRACE(0, "Set factory country:%c%c fail!\n", country[0], country[1]);
    }
#endif

    ret = rwnx_cntrl_set_country_code(country);
    if (ret) {
        TRACE(0, "Failed to set country code\n");
        return ret;
    }
    strcpy(_country_code, country);
#endif
    return 0;
}

int wifi_hal_get_country_code(char *country)
{
    if (country == NULL)
        return -1;

    strcpy(country, _country_code);

    return 0;
}

int wifi_hal_get_supported_chan_list(int *chan_list)
{
    return rwnx_cntrl_get_supported_chan_list(chan_list);
}

int wifi_hal_set_wpa_log_level(char *level)
{
    if (!level)
        return -1;

    if (strcmp(level, "EXCESSIVE") == 0 || strcmp(level, "MSGDUMP") == 0 ||
        strcmp(level, "DEBUG") == 0 || strcmp(level, "INFO") == 0 ||
        strcmp(level, "WARNING") == 0 || strcmp(level, "ERROR") == 0) {
        if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "LOG_LEVEL %s", level))
        {
            TRACE(0, "Set WPA log level failed!\n");
            return -1;
        }
    } else {
        TRACE(0, "%s: invalid param %s\n", __func__, level);
        return -1;
    }

    return 0;
}

int wifi_hal_probe_req_filter(uint8_t enable)
{
    if (wpa_agent_get_vif_state(AP_VIF) == WPA_INTERFACE_STATE_STOPPED) {
        TRACE(0, "Softap mode is not active!\n");
        return -1;
    }

    TRACE(0, "Probe Request filter %s\n", enable ? "enable" : "disable");

    return rwnx_cntrl_probe_request_filter(enable);
}

int wifi_hal_send_mgmt_frame(uint8_t iftype, const uint8_t *data, size_t len, int noack, uint8_t chan)
{
    uint8_t vif_idx;
    int ret;

    if (iftype == WIFI_IF_STATION)
        vif_idx = STA_VIF;
    else if (iftype == WIFI_IF_SOFTAP)
        vif_idx = AP_VIF;
    else
        return -1;

    ret = rwnx_cntrl_send_mgmt_frame(vif_idx, data, len, noack, chan);
    if (ret != 0)
        TRACE(0, "Failed to send mgmt frame on vif%d, ret=%d!\n", vif_idx, ret);

    return ret;
}

int wifi_hal_data_rate_set(const uint8_t *mac_addr, uint32_t rate_idx)
{
    /* rate idx is as a rate table */
    if (rate_idx >= WIFI_FIX_RATE_MIN_VALUE)
        return rwnx_cntrl_set_rate_table(mac_addr, rate_idx);
    else
        return rwnx_cntrl_set_rate(mac_addr, rate_idx);
}

int wifi_hal_noa_request(uint8_t iftype, struct bwifi_noa_config *config)
{
    uint8_t vif_idx;

    if (iftype == WIFI_IF_SOFTAP)
        vif_idx = AP_VIF;
    else if (iftype == WIFI_IF_P2P)
        vif_idx = P2P_VIF;
    else
        return -1;

    return rwnx_cntrl_noa_request(vif_idx, config->count, config->interval,
                                  config->duration, config->dyn_noa);
}

int wifi_hal_twt_setup(const uint8_t *addr, uint8_t setup_type,
                       struct bwifi_twt_config *config)
{
    return rwnx_cntrl_twt_request(addr, setup_type, config->flow_type, config->flow_id,
                                  config->wake_dur_unit, config->min_wake_dur,
                                  config->wake_int_exp, config->wake_int_mantissa);
}

int wifi_hal_twt_teardown(const uint8_t *addr, uint8_t flow_id)
{
    return rwnx_cntrl_twt_teardown(addr, flow_id);
}

#ifdef __RXF_HELPER__
int wifi_hal_rxf_enable(uint8_t en)
{
     return rwnx_cntrl_rxf_enable(en);
}

int wifi_hal_rxf_update(uint8_t *buf, uint16_t len)
{
    return rwnx_cntrl_rxf_update(buf, len);
}
#endif

#ifdef __SET_ARP_OFFLOAD__
int wifi_hal_set_arp_offload(uint32_t ipv4_addr)
{
    return rwnx_cntrl_arp_offload(ipv4_addr);
}
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
int wifi_hal_set_arp_keepalive(uint8_t iftype, uint8_t enable)
{
    uint8_t vif_idx;

    if (iftype == WIFI_IF_STATION)
        vif_idx = STA_VIF;
    else if (iftype == WIFI_IF_P2P)
        vif_idx = P2P_VIF;
    else
        return -1;

    return rwnx_cntrl_arp_keepalive(vif_idx, enable);
}
#endif

#ifdef __SET_BEACON_FILTER__
int wifi_hal_set_beacon_filter(uint8_t enable)
{
    return rwnx_cntrl_beacon_filter(enable);
}
#endif

#ifdef WIFI_BT_COEX_SUPPORT
int wifi_hal_coex_cmd(struct coex_cmd_param *param)
{
    int ret = -1;

    if (!param)
        return ret;

    if (!param->len)
        return ret;

#if (WIFI_BT_COEX_VER == 2)
    if (param->id == COEX_SET_WIFI_PRI_MAP) {
        rwnx_cntrl_user_sleep_cfg(false, false);
        ret = wifi_set_coex_wifi_pri_map((uint16_t)param->value[0], (uint8_t)param->value[1]);
        rwnx_cntrl_user_sleep_cfg(true, false);

        return ret;
    }
#endif

    return rwnx_cntrl_coex_cmd(param->id, param->value, param->len);
}
#endif

int wifi_hal_reset(void)
{
    return rwnx_wifi_reset();
}

int wifi_hal_mgmt_frame_recv_cb_set(wifi_mgmt_recv_handler hdl, uint16_t subscribe_types)
{
    wifi_mac_reg_rx_mgmt_frame_handler(hdl, subscribe_types);
    return 0;
}

#ifdef CSI_REPORT
int wifi_hal_csi_recv_cb_set(csi_recv_handler hdl)
{
    wifi_mac_reg_rx_csi_handler(hdl);
    return 0;
}

int wifi_hal_csi_cap_req(void *param)
{
    return rwnx_cntrl_csi_cap_req(param);
}
#endif

int wifi_hal_event_cb_set(evt_recv_handler hdl)
{
    wifi_mac_reg_rx_event_handler(hdl);

    return 0;
}

#ifdef FHOST_DEVICE
extern  int rf_parse_command(char *argstr);
extern void rf_wifi_trace_callback(char *rsp_buf, size_t rsp_size);
#endif

int wifi_hal_str_cmd(uint8_t type, char *cmd_buf, char *rsp_buf, size_t rsp_size)
{
    if (!cmd_buf)
        return -1;

    TRACE(0, "%s: %s\n", __func__, cmd_buf);

#ifdef FHOST_DEVICE
    if (strstr(cmd_buf, "besphy") != NULL) {
        rf_parse_command(cmd_buf);
        rf_wifi_trace_callback(rsp_buf, rsp_size);
    } else
#endif
    {
        char *error = "wifi_hal_str_cmd unknown cmd";
        strncpy(rsp_buf, error, rsp_size);
        rsp_buf[rsp_size - 1] = '\0';
    }
    return 0;
}

int wifi_hal_dat_cmd(uint8_t type, uint8_t *data_buf, size_t buf_len)
{
    if (!data_buf) {
        TRACE(0, "%s: invalid param", __func__);
        return -1;
    }

#if WIFI_CALI
#if defined (__RF_DIG_GAIN_USED__) && defined (WIFI_POWER_OFFSET_CFG)
    if (type == DATA_CMD_RF_POWER_CFG_SET_ONE_CHAN) {
        int16_t *pwr_cfg = (int16_t *)data_buf;
        wifi_set_power_offset(*(uint16_t *)pwr_cfg, pwr_cfg + 1, buf_len / sizeof(int16_t) - 1);
    } else if (type == DATA_CMD_RF_POWER_CFG_SET_TABLE) {
        wifi_set_power_table((int16_t *)data_buf);
    } else if (type == DATA_CMD_RF_POWER_CFG_GET_TABLE) {
        wifi_get_power_table((int16_t *)data_buf);
    } else
#endif
#endif
    {
        TRACE(0, "%s: cmd_type %d not supported!", __func__, type);
    }
    return 0;
}

#ifdef __P2P_MODE_SUPPORT__
int wifi_hal_p2p_cmd(uint8_t *cmd_buf, uint8_t cmd_len, char *rsp_buf, int *rsp_size)
{
    int ret;
    #ifdef SENSITIVE_LOG_HIDE
    uint8_t *space_ptr;
    #endif /* SENSITIVE_LOG_HIDE */

    if (cmd_len > 128)
        return -1;

    ret = wpa_agent_execute_cmd(P2P_VIF, rsp_buf, rsp_size, 2000, (char *)cmd_buf);

    // Print log truncates some sensitive information.
    #ifdef SENSITIVE_LOG_HIDE
    space_ptr = (uint8_t *)memchr(cmd_buf, ' ', cmd_len);
    if (space_ptr) {
        *space_ptr = '\0';
    }
    #endif /* SENSITIVE_LOG_HIDE */

    TRACE(0, "%s: cmd[%s] ret=%d", __func__, cmd_buf, ret);

    #ifdef SENSITIVE_LOG_HIDE
    if (space_ptr) {
        *space_ptr = ' ';
    }
    #endif /* SENSITIVE_LOG_HIDE */

    if (ret)
        return -1;

    return 0;
}

int wifi_hal_p2p_persistent_connect(struct bwifi_p2p_connect_config *p2p_config)
{
    int ret = 0;
    char params[16] = {0};

    wifi_vif_add_network(P2P_VIF, &p2p_config->config);

    if (p2p_config->channel != 0) {
        snprintf(params, sizeof(params), "freq=%d", _channel_to_freq(p2p_config->channel,
                                                                     get_band(p2p_config->channel, p2p_config->is_6ghz)));
    }
    ret = wpa_agent_connect(P2P_VIF, params);
    if (ret == 0)
        ret = 1;
    return ret;
}
#endif

#ifdef IEEE8021X_SUPPORT
static int wifi_hal_eap_config_set(uint8_t *client_cert, uint32_t client_cert_len,
                                   uint8_t *private_key, uint32_t private_key_len)
{
    if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "SET blob clent_cert_blob %p %d",
                              client_cert, client_cert_len))
        return -1;

    if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "SET blob parivate_key_blob %p %d",
                              private_key, private_key_len))
        return -1;

    return 0;
}
#endif

static int vendor_cmd_get_net_if(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct get_net_if *cmd = (struct get_net_if *)hdr;
    int vif_idx;

    vif_idx = vif_type_to_idx(cmd->type);
    if (vif_idx < 0) {
        return -1;
    }

    cmd->net_if = rwnx_find_net_if(vif_idx);

    return cmd->net_if ? 0 : -1;
}

static int vendor_cmd_set_tdd_station_p2p_dur(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_station_p2p_dur *cmd = (struct set_station_p2p_dur *)hdr;

    return rwnx_cntrl_sta_p2p_timeslot_repartition_param(cmd->sta_dur, cmd->p2p_dur);
}

static int vendor_cmd_set_lmac_modules_level(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct lmac_log_level *cmd = (struct lmac_log_level *)hdr;
    int level = 0;

    rwnx_cntrl_get_lmac_log_level(cmd->module, &level);
    TRACE(0, "%s: modules[%s] 0x%08x->0x%08x!", __func__, cmd->module, level, cmd->level);

    return rwnx_cntrl_set_lmac_log_level(cmd->module, cmd->level);
}

static int vendor_cmd_set_lmac_log_mode(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint8_t log_mode = (uint8_t)hdr->val;
    uint8_t cur_log_mode = 255;

    if (log_mode >= NX_PRINT_PRINTK) {
        TRACE(0, "%s: invalid log_mode %d", __func__, log_mode);
        return -1;
    }
    rwnx_cntrl_get_lmac_log_mode(&cur_log_mode);
    if (cur_log_mode == 255) {
        TRACE(0, "%s: do not support log_mode switch", __func__);
        return -2;
    }
    if (cur_log_mode == log_mode) {
        TRACE(0, "%s: skip cur_log_mode %d", __func__, log_mode);
        return 0;
    }
    TRACE(0, "%s: log_mode %d->%d", __func__, cur_log_mode, log_mode);
    return rwnx_cntrl_set_lmac_log_mode(log_mode);
}

static int vendor_cmd_set_wifi_diag(struct ext_vendor_cmd_info_hdr *hdr)
{
#ifdef WIFI_DIAG
    char *cmd_buf = ((struct set_wifi_diag *)hdr)->cmd_buf;

    wifi_diag_main(cmd_buf);
    return 0;
#else
    return -1;
#endif
}

static int vendor_cmd_set_wifi_debug_gpio(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_wifi_gpio *cmd = (struct set_wifi_gpio *)hdr;

    rwnx_cntrl_user_sleep_cfg(false, false);
    wifi_set_debug_gpio(cmd->enable, cmd->gpio, cmd->valid_cnt);
    rwnx_cntrl_user_sleep_cfg(true, false);
    return 0;
}

static int vendor_cmd_set_scan_param_ext(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_scan_param_ext *cmd = (struct set_scan_param_ext *)hdr;

    return rwnx_cntrl_set_scan_param_ext(cmd->max_probes, cmd->probe_interval_ms, cmd->duration_ms);
}

static int vendor_cmd_set_vif_info(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_lmac_vif_info *cmd = (struct set_lmac_vif_info *)hdr;

    return rwnx_cntrl_set_vif_info(cmd->vif_idx, cmd->offset, cmd->len, cmd->value);
}

static int vendor_cmd_get_vif_tsf_offset(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct get_lmac_vif_tsf_oft *cmd = (struct get_lmac_vif_tsf_oft *)hdr;
    int ret = -1;
    int vif_idx, lmac_vif_idx;

    vif_idx = vif_type_to_idx(cmd->hdr.val);
    if (vif_idx < 0) {
        return -1;
    }

    lmac_vif_idx = rwnx_find_lmac_vif_idx(vif_idx);
    if (lmac_vif_idx >= 0 && lmac_vif_idx < 4) {
#ifdef WIFI_FW_AON_RAM_BASE
        int64_t *tsf_offset = (int64_t *)(WIFI_FW_AON_RAM_BASE + WIFI_VIF_TSFOFT_OFFSET);
        cmd->offset = tsf_offset[lmac_vif_idx];
        ret = 0;
#endif
    }

    return ret;
}

#ifdef STA_HAS_P2P_CAPA
static int vendor_cmd_change_vif_type(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct change_lmac_vif_type *cmd = (struct change_lmac_vif_type *)hdr;

    return rwnx_cntrl_change_vif_type(cmd->vif_idx, cmd->vif_type);
}
#endif

static int vendor_cmd_get_mac_capa(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct get_wifi_mac_capa *cmd = (struct get_wifi_mac_capa *)hdr;
    uint8_t protocol_type, band_width, tx_mcs, rx_mcs = 0;

    if (rwnx_cntrl_get_mac_capa(&protocol_type, &band_width, &tx_mcs, &rx_mcs))
        return -1;

    cmd->mac_config.protocol_type = protocol_type;
    cmd->mac_config.band_width = band_width;
    cmd->mac_config.tx_mcs = tx_mcs;
    cmd->mac_config.rx_mcs = rx_mcs;

    return 0;
}

#ifdef __AP_MODE__
static int vendor_cmd_softap_add_entry(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_adhoc_req *cmd = (struct wifi_adhoc_req *)hdr;

    return rwnx_cntrl_ap_add_entry(AP_VIF, cmd->peer_info.mac_addr, cmd->peer_info.protocol_type,
                                   cmd->peer_info.band_width, cmd->peer_info.tx_mcs,
                                   cmd->peer_info.rx_mcs, cmd->peer_info.nss);
}

static int vendor_cmd_softap_del_entry(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_adhoc_req *cmd = (struct wifi_adhoc_req *)hdr;

    return rwnx_cntrl_ap_del_entry(AP_VIF, cmd->peer_info.mac_addr);
}

static int vendor_cmd_switch_channel(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_adhoc_req *cmd = (struct wifi_adhoc_req *)hdr;
    int i, ch_cnt = cmd->switch_channel.ch_cnt;
    struct ch_switch_desc chs[WIFI_MAX_CHAN_SWITCH_NUM] = {0};

    if (!ch_cnt || ch_cnt > WIFI_MAX_CHAN_SWITCH_NUM)
        return -1;

    for (i = 0; i < ch_cnt; i++) {
        chs[i].band = get_band(cmd->switch_channel.chs[i].channel, cmd->switch_channel.chs[i].is_6ghz);
        chs[i].freq = _channel_to_freq(cmd->switch_channel.chs[i].channel, chs[i].band);
        chs[i].band_width = cmd->switch_channel.chs[i].band_width;
        chs[i].center1_freq = get_center1_freq(chs[i].freq, chs[i].band_width);
        chs[i].target_tsf = cmd->switch_channel.chs[i].target_tsf;

        if (chs[i].freq == 0 || chs[i].center1_freq == 0) {
            TRACE(0, "%s: error combination of channel and bandwidth.", __func__);
            return -1;
        }
    }

    return rwnx_cntrl_switch_channel_bypass_csa(AP_VIF, chs, ch_cnt);
}

static int vendor_cmd_softap_change_beaconing(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_adhoc_req *cmd = (struct wifi_adhoc_req *)hdr;

    return rwnx_cntrl_ap_change_beaconing(AP_VIF, cmd->bcn_enable);
}

static int vendor_cmd_softap_tbtt_move(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_tbtt_move_req((int32_t)hdr->val);
}
#endif

#ifdef ADVANCED_CSA_SUPPORT
static int vendor_cmd_set_csa_mode(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_csa_mode *cmd = (struct set_csa_mode *)hdr;

    return rwnx_cntrl_set_csa_mode(cmd->csa_mode, cmd->sched_time);
}
#endif

#ifdef WIFI_NARROW_BW_SUPPORT
static int vendor_cmd_set_narrow_bw(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct narrow_bw_cfg *cmd = (struct narrow_bw_cfg *)hdr;
    return rwnx_cntrl_set_narrow_bw(cmd->bw, cmd->mode);
}
#endif

static int vendor_cmd_custom_ie_add(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_wifi_ext_custom_ie *cmd = (struct set_wifi_ext_custom_ie *)hdr;
    char *ie_str = NULL;
    int ret = 0;
    uint32_t ie_str_len = 2 * cmd->ie_info_len + 1;

    switch (cmd->trans_type) {
#ifdef __AP_MODE__
    case WIFI_CUSTOM_IE_TRANS_BEACON:
    case WIFI_CUSTOM_IE_TRANS_PROBE_RSP:
        if ((ie_str = malloc(ie_str_len)) == NULL) {
            TRACE(0, "%s malloc out buf failed", __func__);
            ret = -1;
            goto out;
        }
        memset(ie_str, 0x00, ie_str_len);
        if (bin2hexstring(cmd->ie_info, cmd->ie_info_len, ie_str, ie_str_len) < 0) {
            TRACE(0, "%s bin2hexstring failed", __func__);
            ret = -1;
            goto out;
        }
        if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 600, "SET ap_vendor_elements %s", ie_str)) {
            TRACE(0, "%s SET ap_vendor_elements failed.", __func__);
            ret = -1;
            goto out;
        }

        if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 600, "UPDATE_BEACON")) {
            TRACE(0, "%s UPDATE_BEACON failed.", __func__);
            ret = -1;
            goto out;
        }
        break;
#endif
    case WIFI_CUSTOM_IE_TRANS_PROBE_REQ:
        if ((ie_str = malloc(ie_str_len)) == NULL) {
            TRACE(0, "%s malloc out buf failed", __func__);
            ret = -1;
            goto out;
        }
        memset(ie_str, 0x00, ie_str_len);
        if (bin2hexstring(cmd->ie_info, cmd->ie_info_len, ie_str, ie_str_len) < 0) {
            TRACE(0, "%s bin2hexstring failed", __func__);
            ret = -1;
            goto out;
        }
        if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "VENDOR_ELEM_ADD 14 %s", ie_str)) {
            TRACE(0, "%s: wpa cmd VENDOR_ELEM_ADD error.\n", __func__);
            ret = -1;
            goto out;
        }
        break;
    case WIFI_CUSTOM_IE_TRANS_ASSOC_REQ:
        if ((ie_str = malloc(ie_str_len)) == NULL) {
            TRACE(0, "%s malloc out buf failed", __func__);
            ret = -1;
            goto out;
        }
        memset(ie_str, 0x00, ie_str_len);
        if (bin2hexstring(cmd->ie_info, cmd->ie_info_len, ie_str, ie_str_len) < 0) {
            TRACE(0, "%s bin2hexstring failed", __func__);
            ret = -1;
            goto out;
        }
        if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "VENDOR_ELEM_ADD 13 %s", ie_str)) {
            TRACE(0, "%s: wpa cmd VENDOR_ELEM_ADD error.\n", __func__);
            ret = -1;
            goto out;
        }
        break;
    default:
        break;
    }

out:
    if (ie_str) {
        free(ie_str);
    }

    return ret;
}

static int vendor_cmd_custom_ie_del(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint16_t trans_type = (uint16_t)hdr->val;

    switch (trans_type) {
#ifdef __AP_MODE__
    case WIFI_CUSTOM_IE_TRANS_BEACON:
    case WIFI_CUSTOM_IE_TRANS_PROBE_RSP:
        if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 600, "SET ap_vendor_elements %s", "")) {
            TRACE(0, "%s SET ap_vendor_elements failed.", __func__);
            return -1;
        }

        if (wpa_agent_execute_cmd(AP_VIF, NULL, NULL, 600, "UPDATE_BEACON")) {
            TRACE(0, "%s UPDATE_BEACON failed.", __func__);
            return -1;
        }
        break;
#endif
    case WIFI_CUSTOM_IE_TRANS_PROBE_REQ:
        if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "VENDOR_ELEM_REMOVE 14 *")) {
            TRACE(0, "%s: wpa cmd VENDOR_ELEM_REMOVE error.\n", __func__);
            return -1;
        }
        break;
    case WIFI_CUSTOM_IE_TRANS_ASSOC_REQ:
        if (wpa_agent_execute_cmd(STA_VIF, NULL, NULL, 100, "VENDOR_ELEM_REMOVE 13 *")) {
            TRACE(0, "%s: wpa cmd VENDOR_ELEM_REMOVE error.\n", __func__);
            return -1;
        }
        break;
    default:
        break;
    }

    return 0;
}

static int vendor_cmd_set_listen_interval(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_set_listen_interval(STA_VIF, hdr->val);
}

static int vendor_cmd_set_hw_bssid(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_hw_bssid_cfg *cmd = (struct set_hw_bssid_cfg *)hdr;

    return rwnx_cntrl_set_hw_bssid(cmd->hw_bssid);
}

static int vendor_cmd_set_key(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_key_cfg *cfg = (struct set_key_cfg *)hdr;
    uint8_t *data = (uint8_t *)(cfg + 1);
    int vif_idx;

    vif_idx = vif_type_to_idx(cfg->vif_type);
    if (vif_idx < 0) {
        return -1;
    }

    if (cfg->mac) {
        cfg->mac = (uint8_t *)data;
    }
    cfg->key = (uint8_t *)(data + ETH_ALEN);
    cfg->seq = (uint8_t *)(data + ETH_ALEN + cfg->key_len);

    return rwnx_cntrl_set_key(vif_idx, cfg->key_idx, cfg->cipher, cfg->key, cfg->key_len,
                              cfg->seq, cfg->seq_len, cfg->mac);
}

#ifdef __WIFI_RM_EXTEND__
static int vendor_cmd_radio_measure(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct radio_measure_req *cmd = (struct radio_measure_req *)hdr;
    uint8_t vif_idx;

    vif_idx = vif_type_to_idx(cmd->iftype);
    if (vif_idx < 0) {
        return -1;
    }

    return rwnx_cntrl_radio_measure(vif_idx, &cmd->param);
}
#endif

static int vendor_cmd_set_sleep_mode(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_set_sleep_mode *cmd = (struct wifi_set_sleep_mode *)hdr;

    return rwnx_cntrl_set_sleep_mode(cmd->sleep_config_item, cmd->val);
}

static int vendor_cmd_set_user_sleep(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_user_sleep_cfg *cmd = (struct wifi_user_sleep_cfg *)hdr;

    return rwnx_cntrl_user_sleep_cfg(cmd->sleep_en, cmd->fastctrl);
}

#ifdef WIFI_PD_SLEEP
static int vendor_cmd_set_pd_sleep(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint8_t sleep_en = (uint8_t)(hdr->val);

    return rwnx_cntrl_set_pd_sleep(sleep_en);
}
#endif

#ifdef WIFI_LOGIC_DBG
static int vendor_cmd_get_logic_dbg_param(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct get_logic_dbg_cfg *cmd = (struct get_logic_dbg_cfg *)hdr;

    return rwnx_cntrl_get_logic_dbg_param(&cmd->start, &cmd->report_types);
}

static int vendor_cmd_set_logic_dbg_param(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_logic_dbg_cfg *cmd = (struct set_logic_dbg_cfg *)hdr;

    return rwnx_cntrl_set_logic_dbg_param(cmd->start, cmd->report_types);
}
#endif

static int vendor_cmd_mib2_dbg_cfg(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct mib2_dbg_cfg *cmd = (struct mib2_dbg_cfg *)hdr;

    if (cmd->cfg == 1)
        return rwnx_cntrl_set_mib2_dbginfo_enable();
    else if (cmd->cfg == 2)
        return rwnx_cntrl_set_mib2_dbginfo_clear();
    else
        return rwnx_cntrl_get_mib2_dbginfo(cmd->mib2_dbginfo);
}

static int vendor_cmd_trigger_lmac_crash(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_trigger_lmac_crash(hdr->val);
}

#ifdef WIFI_MULTICAST_ACK
static int vendor_cmd_set_multicast_ack(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_multicast_ack_cfg *cmd = (struct set_multicast_ack_cfg *)hdr;

    return rwnx_cntrl_set_multicast_ack(&cmd->params, sizeof(struct bwifi_multicast_ack_cfg));
}
#endif

#ifdef HARQ_MODE_SUPPORT
static int vendor_cmd_enable_harq(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct bwifi_harq_enable_req *cmd = (struct bwifi_harq_enable_req *)hdr;
    return rwnx_cntrl_harq_enable(cmd->en_cfg.harq_en, cmd->en_cfg.harq_use_lsig);
}

static int vendor_cmd_set_harq(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_harq_cfg  *cmd = (struct wifi_harq_cfg *)hdr;

    return rwnx_cntrl_harq_config(cmd->param.sta_id, cmd->param.bw, cmd->param.rate_idx,
                                  cmd->param.send_cnt, cmd->param.type_flag,
                                  cmd->param.type_tid, cmd->param.type_ether);
}

static int vendor_cmd_send_harq(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_harq_send_test((uint8_t)hdr->val);
}
#endif

static int vendor_cmd_fix_policy_table_set(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct bwifi_fix_policy_table_req *cmd = (struct bwifi_fix_policy_table_req *)hdr;

    return rwnx_cntrl_fix_policy_table_set(&cmd->cfg, sizeof(struct mm_fix_policy_table_req));
}

static int vendor_cmd_bss_color_phy_cfg_set(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct bwifi_bss_color_phy_cfg_req *cmd = (struct bwifi_bss_color_phy_cfg_req *)hdr;

    return rwnx_cntrl_bss_color_phy_cfg_set(&cmd->cfg, sizeof(struct mm_bss_color_phy_cfg_req));
}

static int vendor_cmd_nav_cfg_set(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct bwifi_nav_cfg_req *cmd = (struct bwifi_nav_cfg_req *)hdr;

    return rwnx_cntrl_nav_cfg_set(&cmd->cfg, sizeof(struct mm_nav_cfg_req));
}

#ifdef WIFI_HW_ADAPTIVE_CCA
static int vendor_cmd_hw_cca_req(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct hw_adaptive_cca_req *cmd = (struct hw_adaptive_cca_req *)hdr;

    if (cmd->hdr.val == HW_ADAPT_CCA_ENABLE) {
        return rwnx_cntrl_enable_hw_adaptive_cca(cmd->opt.enable);
    } else if (cmd->hdr.val == HW_ADAPT_CCA_CONFIG) {
        return rwnx_cntrl_config_hw_adaptive_cca(&cmd->opt.params);
    }

    return -1;
}
#endif

static int vendor_cmd_set_tsf_sw_update(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_set_tsf_sw_update(hdr->val);
}

#ifdef WIFI_ACKINFO
static int vendor_cmd_ackinfo_req(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct ackinfo_req *cmd = (struct ackinfo_req *)hdr;

    if (cmd->hdr.val == ACKINFO_ENABLE) {
        return rwnx_cntrl_enable_ackinfo(cmd->opt.mode);
    } else if (cmd->hdr.val == ACKINFO_SET) {
        return rwnx_cntrl_set_ackinfo(cmd->opt.ackinfo);
    }

    return -1;
}
#endif

static int vendor_cmd_set_txq_params(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct txq_params_set_req *cmd = (struct txq_params_set_req *)hdr;
    uint8_t vif_idx;

    vif_idx = vif_type_to_idx(cmd->iftype);
    if (vif_idx < 0) {
        return -1;
    }

    return rwnx_cntrl_set_txq_params(vif_idx, cmd->ac, cmd->txop,
                                     cmd->cwmin, cmd->cwmax, cmd->aifs);
}

#ifdef WIFI_NAN_SUPPORT
static int vendor_cmd_nan_req(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_nan_req *cmd = (struct wifi_nan_req *)hdr;

    if (cmd->hdr.val == NAN_ENABLE) {
        return rwnx_cntrl_enable_nan(cmd->opt.enable, cmd->opt.vif_idx);
    } else if (cmd->hdr.val == NAN_DW_SET) {
        return rwnx_cntrl_set_nan_dw(cmd->opt.pre_time, cmd->opt.duration, cmd->opt.interval);
    } else if (cmd->hdr.val == NAN_CLUSTER_SET) {
        return rwnx_cntrl_set_nan_culster(cmd->opt.cluster_id, cmd->opt.hop_count);
    } else if (cmd->hdr.val == NAN_ROLE_SET) {
        return rwnx_cntrl_set_nan_role(cmd->opt.anchor_mac, cmd->opt.role);
    } else if (cmd->hdr.val == NAN_FRAME_SEND) {
        return rwnx_cntrl_send_nan_frame(cmd->opt.vif_type, cmd->opt.value, cmd->opt.len, cmd->opt.channel, cmd->opt.frame_type);
    } else if (cmd->hdr.val == NAN_ABS_MODE) {
        return rwnx_cntrl_enable_nan_abs_mode(cmd->opt.abs_ac, cmd->opt.abs_duration);
    } else if (cmd->hdr.val == NAN_FAW_SET) {
        return rwnx_cntrl_set_nan_faw(&cmd->opt.faw_info);
    } else if (cmd->hdr.val == NAN_S3_SET) {
        return rwnx_cntrl_set_nan_s3(&cmd->opt.s3_info);
    } else if (cmd->hdr.val == NAN_ULW_SET) {
        return rwnx_cntrl_set_nan_ulw(&cmd->opt.ulw_info);
    } else if (cmd->hdr.val == NAN_NDL_SET) {
        return rwnx_cntrl_set_nan_ndl(&cmd->opt.faw_info, cmd->opt.sta_addr);
    } else if (cmd->hdr.val == NAN_NDC_SET) {
        return rwnx_cntrl_set_nan_ndc(&cmd->opt.faw_info);
    } else if (cmd->hdr.val == NAN_PS_ENABLE) {
        return rwnx_cntrl_enable_nan_ps(cmd->opt.enable);
    }

    return -1;
}
#endif

#ifdef WIFI_HT_GF
static int vendor_cmd_set_ht_gf(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint8_t en = hdr->val ? 1 : 0;

    return rwnx_cntrl_set_ht_gf(en);
}
#endif

static int vendor_cmd_set_freq_shift_1M(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint8_t en = hdr->val ? 1 : 0;

    wifi_set_freq_shift_1M(en);

    return 0;
}

static int vendor_cmd_noa_advanced_ps(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct noa_advanced_ps_req *cmd = (struct noa_advanced_ps_req *)hdr;
    uint8_t iftype = cmd->hdr.val;
    uint8_t vif_idx;

    if (iftype == WIFI_IF_P2P)
        vif_idx = P2P_VIF;
#ifdef STA_HAS_P2P_CAPA
    else if (iftype == WIFI_IF_STATION)
        vif_idx = STA_VIF;
#endif
    else
        return -1;

    return rwnx_cntrl_noa_advanced_ps(vif_idx, &cmd->param);
}

static int vendor_cmd_set_phy_misc_config(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint16_t type = hdr->val >> 16;
    uint16_t val  = hdr->val & 0xffff;

    return rwnx_cntrl_set_phy_misc_config(type, val);
}

static int vendor_cmd_set_mac_misc_config(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint16_t type = hdr->val >> 16;
    uint16_t val  = hdr->val & 0xffff;

    return rwnx_cntrl_set_mac_misc_config(type, val);
}

static int vendor_cmd_read_fw_mem(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct fw_mem_access *cmd = (struct fw_mem_access *)hdr;

    return rwnx_cntrl_read_fw_mem(cmd->addr, &cmd->value);
}

static int vendor_cmd_write_fw_mem(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct fw_mem_access *cmd = (struct fw_mem_access *)hdr;

    return rwnx_cntrl_write_fw_mem(cmd->addr, cmd->value);
}

static int vendor_cmd_get_fw_sys_stats(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct get_fw_sys_stats *cmd = (struct get_fw_sys_stats *)hdr;

    return rwnx_cntrl_get_fw_sys_stats(&cmd->stats);
}

#ifdef WIFI_BT_COEX_SUPPORT
static int vendor_cmd_dump_coex_win_stats(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_dump_coex_win_stats();
}
#endif

#ifdef WIFI_BT_P2P_TWS
static int vendor_cmd_tws_audio_switch(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_tws_audio_switch((bool)(hdr->val));
}
#endif

#ifdef WIFI_AGC_DYN_UPDATE
static int vendor_cmd_update_agc_bin(struct ext_vendor_cmd_info_hdr *hdr)
{
    uint8_t idx = hdr->val;
    uint32_t data = wifi_drv_agc_mem_addr();
    uint16_t len = wifi_drv_agc_mem_len(idx);

    rwnx_cntrl_user_sleep_cfg(false, false);
    wifi_drv_agc_bin_update(idx);
    rwnx_cntrl_user_sleep_cfg(true, false);
    return rwnx_cntrl_set_phy_agc_update(PHY_UPDATE_AGC, idx, data, len);
}
#endif

#ifdef WIFI_BIGDATA_COLLECT
static int vendor_cmd_get_last_bss_info(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct get_last_bss_info_req *req = (struct get_last_bss_info_req *)hdr;

    return rwnx_cntrl_get_last_bss_info(&req->info);
}
#endif

#ifdef WIFI_DIAG
static int vendor_cmd_get_hang_info(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct wifi_fw_info_req *req = (struct wifi_fw_info_req *)hdr;
    int ret;

    if (hdr->cmd_len < sizeof(struct bwifi_fw_hang_info))
        return -1;

    /* The hang info is filled directly into the request buffer. */
    ret = rwnx_cntrl_get_hang_info((uint8_t *)&req->info, sizeof(struct bwifi_fw_hang_info));
    if (ret > 0)
        ret = 0;

    return ret;
}
#endif

#ifdef WIFI_WAKEUP_SRC_DIAG
static int vendor_cmd_set_wakeup_report(struct ext_vendor_cmd_info_hdr *hdr)
{
    return rwnx_cntrl_set_wakeup_report(!!hdr->val);
}
#endif

static int vendor_cmd_get_chan_survey(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct bwifi_chan_survey_req *cmd = (struct bwifi_chan_survey_req *)hdr;
    uint32_t max_cnt;
    int ret;
    struct bwifi_chan_survey_info *survey;

    /* Reject short/truncated messages before touching cross-core fields. */
    if (hdr->cmd_len < (offsetof(struct bwifi_chan_survey_req, survey) -
                        sizeof(struct ext_vendor_cmd_info_hdr))) {
        return -EINVAL;
    }

    /* Zero out_cnt so the caller never reads stale cross-core values. */
    cmd->out_cnt = 0;

    /* max_cnt <= 0 also rejects negatives; over-limit is clamped here. */
    if (cmd->max_cnt <= 0) {
        return -EINVAL;
    }
    max_cnt = (uint32_t)cmd->max_cnt;
    if (max_cnt > BWIFI_SURVEY_MAX_CNT) {
        max_cnt = BWIFI_SURVEY_MAX_CNT;
    }

    survey = cmd->survey;

    ret = rwnx_cntrl_get_chan_survey(survey, (int)max_cnt);
    if (ret < 0) {
        return ret;
    }
    if (ret > (int)max_cnt) {   /* defensive: clamp to the buffer capacity */
        ret = (int)max_cnt;
    }

    cmd->out_cnt = ret;
    return 0;
}

#ifdef WIFI_SCHED_SCAN
static int wifi_hal_sched_scan_config_net_no_connect(uint8_t iftype)
{
    struct bwifi_network_info *networks;
    int vif_idx = vif_type_to_idx(iftype);
    int count = 0, i, ret;

    if (vif_idx < 0)
        return -1;

    ret = wifi_get_networks(vif_idx, NULL, &count);
    if (ret < 0 || count <= 0) {
        TRACE(0, "%s: no network available (ret=%d, count=%d)",
              __func__, ret, count);
        return -1;
    }

    networks = malloc(count * sizeof(*networks));
    if (!networks) {
        TRACE(0, "%s: malloc failed", __func__);
        return -1;
    }

    if (wifi_get_networks(vif_idx, networks, &count) < 0) {
        free(networks);
        return -1;
    }

    /* Enable every configured network as "no-connect", including the
     * currently disabled ones, so the PNO match set is non-empty and
     * enabling them does not trigger a normal scan/auto-connect. */
    for (i = 0; i < count; i++) {
        if (wifi_hal_enable_network(iftype, networks[i].nid)) {
            TRACE(0, "%s: enable network %d no-connect fail",
                  __func__, networks[i].nid);
            free(networks);
            return -1;
        }
    }

    free(networks);
    return 0;
}

int wifi_hal_set_sched_scan(uint8_t iftype, bool start, const char *plans)
{
    int vif_idx = vif_type_to_idx(iftype);

    if (vif_idx < 0)
        return -1;

    if (start) {
        int plans_len;

        /* Starting requires a valid, non-empty plans string */
        if (!plans)
            return -1;

        /* strnlen bounds the scan to keep a non-NUL-terminated input
         * safe; it also guards the "%s" of sched_scan_plans below
         * against an over-read. Reject empty (invalid plans) and
         * overlong ones. */
        plans_len = strnlen(plans, BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE);
        if (plans_len == 0 || plans_len >= BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE)
            return -1;

        if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 100,
                                  "SET sched_scan_plans %s", plans))
            return -1;

        /* Represent all enabled networks as "no-connect" before starting sched scan
         * to avoid normal scan/auto-connect triggered by plain ENABLE_NETWORK. */
        if (wifi_hal_sched_scan_config_net_no_connect(iftype) < 0)
            return -1;
    }

    /* Plans is ignored when stopping PNO */
    if (wpa_agent_execute_cmd(vif_idx, NULL, NULL, 300, "SET pno %d",
                              start ? 1 : 0))
        return -1;

    return 0;
}
#endif /* WIFI_SCHED_SCAN */

static int vendor_cmd_add_ba(struct ext_vendor_cmd_info_hdr *hdr)
{
    struct set_add_ba_req *req = (struct set_add_ba_req *)hdr;
    int vif_idx;

    if (!req)
        return -1;

    vif_idx = vif_type_to_idx(req->vif_type);
    if (vif_idx < 0) {
        return -1;
    }

    return rwnx_cntrl_add_ba(vif_idx, req->mac_addr, req->tid);
}

int wifi_hal_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr)
{
    int ret = -1;

    hdr->cmd_id = hdr->cmd_id & VENDOR_CMD_ID_MASK;
    switch (hdr->cmd_id) {
    case GET_NET_IF:
        ret = vendor_cmd_get_net_if(hdr);
        break;
    case SET_TDD_STAION_P2P_DUR:
        ret = vendor_cmd_set_tdd_station_p2p_dur(hdr);
        break;
    case SET_LMAC_LOG_LEVEL:
        ret = vendor_cmd_set_lmac_modules_level(hdr);
        break;
    case SET_LMAC_LOG_MODE:
        ret = vendor_cmd_set_lmac_log_mode(hdr);
        break;
    case SET_WIFI_DIAG_CMD:
        ret = vendor_cmd_set_wifi_diag(hdr);
        break;
    case SET_WIFI_DBG_GPIO:
        ret = vendor_cmd_set_wifi_debug_gpio(hdr);
        break;
    case SET_SCAN_PARAM_EXT:
        ret = vendor_cmd_set_scan_param_ext(hdr);
        break;
    case SET_VIF_INFO:
        ret = vendor_cmd_set_vif_info(hdr);
        break;
    case GET_VIF_TSF_OFFSET:
        ret = vendor_cmd_get_vif_tsf_offset(hdr);
        break;
#ifdef STA_HAS_P2P_CAPA
    case CHANGE_VIF_TYPE:
        ret = vendor_cmd_change_vif_type(hdr);
        break;
#endif
    case GET_WIFI_MAC_CAPA:
        ret = vendor_cmd_get_mac_capa(hdr);
        break;
#ifdef __AP_MODE__
    case SOFTAP_ADD_ENTRY:
        ret = vendor_cmd_softap_add_entry(hdr);
        break;
    case SOFTAP_DEL_ENTRY:
        ret = vendor_cmd_softap_del_entry(hdr);
        break;
    case SWITCH_CHANNEL_BYPASS_CSA:
        ret = vendor_cmd_switch_channel(hdr);
        break;
    case SOFTAP_CHANGE_BEACONING:
        ret = vendor_cmd_softap_change_beaconing(hdr);
        break;
    case SOFTAP_TBTT_MOVE:
        ret = vendor_cmd_softap_tbtt_move(hdr);
        break;
#endif
#ifdef ADVANCED_CSA_SUPPORT
    case SET_CSA_MODE:
        ret = vendor_cmd_set_csa_mode(hdr);
        break;
#endif
#ifdef WIFI_NARROW_BW_SUPPORT
    case SET_NARROW_BW:
        ret = vendor_cmd_set_narrow_bw(hdr);
        break;
#endif
    case SET_WIFI_EXT_CUSTOM_IE:
        ret = vendor_cmd_custom_ie_add(hdr);
        break;
    case DEL_WIFI_EXT_CUSTOM_IE:
        ret = vendor_cmd_custom_ie_del(hdr);
        break;
    case SET_LISTEN_INTERVAL:
        ret = vendor_cmd_set_listen_interval(hdr);
        break;
    case SET_HW_BSSID:
        ret = vendor_cmd_set_hw_bssid(hdr);
        break;
    case SET_WIFI_KEY:
        ret = vendor_cmd_set_key(hdr);
        break;
#ifdef __WIFI_RM_EXTEND__
    case RADIO_MEASURE_EXTEND:
        ret = vendor_cmd_radio_measure(hdr);
        break;
#endif
    case SET_WIFI_SLEEP_MODE:
        ret = vendor_cmd_set_sleep_mode(hdr);
        break;
    case SET_WIFI_USER_SLEEP:
        ret = vendor_cmd_set_user_sleep(hdr);
        break;
#ifdef WIFI_PD_SLEEP
    case SET_WIFI_PD_SLEEP:
        ret = vendor_cmd_set_pd_sleep(hdr);
        break;
#endif

#ifdef WIFI_LOGIC_DBG
    case GET_LOGIC_DBG_PARAM:
        ret = vendor_cmd_get_logic_dbg_param(hdr);
        break;
    case SET_LOGIC_DBG_PARAM:
        ret = vendor_cmd_set_logic_dbg_param(hdr);
        break;
#endif
    case TRIGGER_LMAC_CRASH:
        ret = vendor_cmd_trigger_lmac_crash(hdr);
        break;
#ifdef WIFI_MULTICAST_ACK
    case SET_MULTICAST_ACK:
        ret = vendor_cmd_set_multicast_ack(hdr);
        break;
#endif
    case MIB2_DBG_CFG:
        ret = vendor_cmd_mib2_dbg_cfg(hdr);
        break;
#ifdef HARQ_MODE_SUPPORT
    case WIFI_HARQ_ENABLE:
        ret = vendor_cmd_enable_harq(hdr);
        break;
    case WIFI_HARQ_SET:
        ret = vendor_cmd_set_harq(hdr);
        break;
    case WIFI_HARQ_SEND:
        ret = vendor_cmd_send_harq(hdr);
        break;
#endif
    case WIFI_FIX_POLICY_TABLE:
        ret = vendor_cmd_fix_policy_table_set(hdr);
        break;
    case WIFI_BSS_COLOR_PHY_CFG:
        ret = vendor_cmd_bss_color_phy_cfg_set(hdr);
        break;
    case WIFI_NAV_CFG:
        ret = vendor_cmd_nav_cfg_set(hdr);
        break;
#ifdef WIFI_HW_ADAPTIVE_CCA
    case HW_ADAPT_CCA_REQ:
        ret = vendor_cmd_hw_cca_req(hdr);
        break;
#endif
    case SET_TSF_SW_UPDATE:
        ret = vendor_cmd_set_tsf_sw_update(hdr);
        break;
#ifdef WIFI_ACKINFO
    case WIFI_ACKINFO_REQ:
        ret = vendor_cmd_ackinfo_req(hdr);
        break;
#endif
    case SET_TXQ_PARAMS:
        ret = vendor_cmd_set_txq_params(hdr);
        break;
#ifdef WIFI_NAN_SUPPORT
    case WIFI_NAN_REQ:
        ret = vendor_cmd_nan_req(hdr);
        break;
#endif
#ifdef WIFI_HT_GF
    case SET_HT_GF:
        ret = vendor_cmd_set_ht_gf(hdr);
        break;
#endif
    case SET_FREQ_SHIFT:
        ret = vendor_cmd_set_freq_shift_1M(hdr);
        break;
    case NOA_ADVANCED_PS:
        ret = vendor_cmd_noa_advanced_ps(hdr);
        break;
    case SET_PHY_MISC_CONFIG:
        ret = vendor_cmd_set_phy_misc_config(hdr);
        break;
    case SET_MAC_MISC_CONFIG:
        ret = vendor_cmd_set_mac_misc_config(hdr);
        break;
    case READ_FW_MEM:
        ret = vendor_cmd_read_fw_mem(hdr);
        break;
    case WRITE_FW_MEM:
        ret = vendor_cmd_write_fw_mem(hdr);
        break;
    case GET_FW_SYS_STATS:
        ret = vendor_cmd_get_fw_sys_stats(hdr);
        break;
#ifdef WIFI_BT_COEX_SUPPORT
    case DUMP_COEX_WIN_STATS:
        ret = vendor_cmd_dump_coex_win_stats(hdr);
        break;
#endif
#ifdef WIFI_BT_P2P_TWS
    case TWS_AUDIO_SWITCH:
        ret = vendor_cmd_tws_audio_switch(hdr);
        break;
#endif
#ifdef WIFI_AGC_DYN_UPDATE
    case UPDATE_AGC_BIN:
        ret = vendor_cmd_update_agc_bin(hdr);
        break;
#endif
#ifdef WIFI_BIGDATA_COLLECT
    case GET_LAST_BSS_INFO:
        ret = vendor_cmd_get_last_bss_info(hdr);
        break;
#endif
#ifdef WIFI_DIAG
    case GET_FW_HANG_INFO:
        ret = vendor_cmd_get_hang_info(hdr);
        break;
#endif
#ifdef WIFI_WAKEUP_SRC_DIAG
    case SET_WAKEUP_REPORT:
        ret = vendor_cmd_set_wakeup_report(hdr);
        break;
#endif
    case GET_CHAN_SURVEY:
        ret = vendor_cmd_get_chan_survey(hdr);
        break;
    case ADD_BA:
        ret = vendor_cmd_add_ba(hdr);
        break;
    default:
        break;
    }

    return ret;
}

int wifi_hal_trigger_send(uint8_t vif_idx, uint32_t bcn_addr, uint16_t bcn_len, uint16_t tim_oft)
{
    return rwnx_cntrl_trigger_send(vif_idx, bcn_addr, bcn_len, tim_oft);
}

int wifi_hal_burst_tx_send(void *list, u64 timestamp)
{
    int ret;

    ret = rwnx_cntrl_burst_tx_send(list, timestamp);

    return (ret > 0) ? 0 : -1;
}

int wifi_hal_bcn_q_tx_done_cb_set(wifi_mac_bcn_q_tx_done_handler cb)
{
    wifi_mac_reg_bcn_q_tx_done_handler(cb);
    return 0;
}

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
int wifi_hal_spurious_frame_recv_cb_set(spurious_frame_recv_handler cb)
{
    wifi_mac_reg_spurious_recv_handler(cb);
    return 0;
}
#endif

int wifi_hal_radar_detected_recv_cb_set(radar_detected_info_recv_handler cb)
{
    wifi_mac_reg_radar_detected_recv_handler(cb);
    return 0;
}

#ifdef __WIFI_RM_EXTEND__
int wifi_hal_rm_result_recv_cb_set(wifi_rm_result_recv_handler cb)
{
    wifi_mac_reg_rm_result_handler(cb);
    return 0;
}
#endif

int wifi_hal_bcn_prefin(struct bwifi_beacon_pre_finish_req *param)
{
    return rwnx_cntrl_bcn_prefin((void *)param);
}

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
int wifi_hal_tx_data_frame_ack_cb_set(wifi_tx_data_frame_ack_handler cb)
{
    wifi_mac_reg_tx_data_frame_ack_handler(cb);
    return 0;
}
#endif

#ifdef WIFI_TX_PKTLOSS_IND
int wifi_hal_tx_pktloss_cb_set(wifi_tx_pktloss_info_handler cb)
{
    wifi_mac_reg_tx_pktloss_handler(cb);
    return 0;
}
#endif

int wifi_hal_get_tp_dbg_stats(struct bwifi_tp_dbg_stats *stats)
{
    return rwnx_cntrl_get_tp_dbg_stats(stats);
}

int wifi_hal_get_lp_dbg_info(struct bwifi_lp_dbg_info *info)
{
    return rwnx_cntrl_get_lp_dbg_info(info);
}

int wifi_hal_enable_rate_stats(bool enable)
{
    return rwnx_cntrl_enable_rate_stats(enable);
}

#ifdef __AWARE_MODE_SUPPORT__
static int append_snprintf(char **ptr, size_t *remaining, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    int written = vsnprintf(*ptr, *remaining, format, args);

    va_end(args);

    if (written < 0 || (size_t)written >= *remaining) {
        return -1;
    }

    *ptr += written;
    *remaining -= written;
    return written;
}

static void nan_cmd_dump(char *buf, uint32_t len)
{
    uint32_t i = 0;
    char *dump_buf = NULL;
    char *pos = NULL;
    if (buf) {
        dump_buf = malloc(len + 1);
        pos = buf;
        if (dump_buf) {
            for (i = 0; i < len; i++) {
                memset(dump_buf, 0, len + 1);
                if (isspace((unsigned char)buf[i])) {
                    memcpy(dump_buf, pos, &buf[i] - pos);
                    pos = &buf[i] + 1;
                    TRACE(0, "nan_cmd [%s]", dump_buf);
                }
            }
            if (pos != buf + len) {
                memset(dump_buf, 0, len + 1);
                memcpy(dump_buf, pos, buf + len - pos);
                TRACE(0, "nan_cmd 2 [%s]", dump_buf);
            }
            free(dump_buf);
        }
    }
}

int wifi_hal_nan_add_vif(void)
{
    return wpa_agent_add_vif(NAN_VIF, WPA_INTERFACE_MODE_NAN);
}

int wifi_hal_nan_del_vif(void)
{
    return wpa_agent_remove_vif(NAN_VIF);
}

int wifi_hal_nan_get_local_nmi(uint8_t *nmi)
{
    char *res;
    int res_len;
    char mac_str[18];

    if (!nmi) {
        TRACE(0, "%s nmi NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        return -1;
    }

    res_len = ALLOC_REPLY_SIZE - 1;

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, "NAN_GET_LOCAL_NMI ")) {
        TRACE(0, "%s cmd execute error", __func__);
        free(res);
        return -1;
    }

    if (res_len < 17) {
        TRACE(0, "%s res_len %d error", __func__, res_len);
        free(res);
        return -1;
    }

    memcpy(mac_str, res, 17);
    mac_str[17] = '\0';
    TRACE(0, "%s %s", __func__, mac_str);

    str2mac((const char *)mac_str, nmi);

    free(res);
    return 0;
}

int wifi_hal_nan_storage_init(uint32_t image_size)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 64;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;
    int ret = -1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_STORAGE_INIT size=%u ", image_size) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    ret = 0;

exit:
    free(cmd_buf);
    return ret;
}

int wifi_hal_nan_storage_deinit(void)
{
    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, "NAN_STORAGE_DEINIT")) {
        TRACE(0, "%s cmd execute error", __func__);
        return -1;
    }

    return 0;
}

int wifi_hal_nan_storage_get(uint8_t *buf, uint32_t *len)
{
    char *res = NULL;
    int res_len;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 64;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;
    int ret = -1;

    if (!buf || !len) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_STORAGE_GET image=%p,%u ",
                        buf, *len) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf))
        goto exit;

    {
        char *pos = strstr(res, "used=");
        if (!pos)
            goto exit;
        *len = (uint32_t)atoi(pos + 5);
    }

    ret = 0;

exit:
    if (cmd_buf)
        free(cmd_buf);
    if (res)
        free(res);
    return ret;
}

int wifi_hal_nan_storage_set(const uint8_t *buf, uint32_t len)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 64;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;
    int ret = -1;

    if (!buf || !len) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_STORAGE_SET image=%p,%u ",
                        buf, len) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf))
        goto exit;

    ret = 0;

exit:
    if (cmd_buf)
        free(cmd_buf);
    return ret;
}

int wifi_hal_nan_get_paired_dev_count(uint32_t *count)
{
    char *res = NULL;
    int res_len;
    char *pos;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (count) {
        *count = 0;
    } else {
        TRACE(0, "%s count NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_GET_PAIRED_DEV_COUNT ") < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    pos = strstr(res, "count=");
    if (pos) {
        pos += strlen("count=");
        *count = (uint32_t)atoi(pos);
    }

    free(cmd_buf);
    free(res);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    if (res) {
        free(res);
    }
    return -1;
}

int wifi_hal_nan_delete_all_paired_dev(void)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_DEL_PAIRED_DEV ") < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_start(void)
{
    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, "NAN_START")) {
        TRACE(0, "%s cmd execute error", __func__);
        return -1;
    }

    return 0;
}

int wifi_hal_nan_stop(void)
{
    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, "NAN_STOP")) {
        TRACE(0, "%s cmd execute error", __func__);
        return -1;
    }

    return 0;
}

int wifi_hal_nan_publish(struct bwifi_nan_publish_cfg *cfg, int *pub_id)
{
    char *res = NULL;
    int res_len;
    char *pos;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (pub_id) {
        *pub_id = -1;
    } else {
        TRACE(0, "%s pub_id NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_PUBLISH ") < 0)
        goto exit;
    if (cfg->srv_name.name_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "srv_name=%p,%d ", cfg->srv_name.name, cfg->srv_name.name_len) < 0)
        goto exit;
    if (cfg->tx_filter.filter_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "tx_filter=%p,%d ", cfg->tx_filter.filter, cfg->tx_filter.filter_len) < 0)
        goto exit;
    if (cfg->rx_filter.filter_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "rx_filter=%p,%d ", cfg->rx_filter.filter, cfg->rx_filter.filter_len) < 0)
        goto exit;
    if (cfg->ssi.sda_ssi_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "sda_ssi=%p,%d ", cfg->ssi.sda_ssi, cfg->ssi.sda_ssi_len) < 0)
        goto exit;
    if (cfg->ssi.sdea_ssi_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "sdea_ssi=%p,%d ", cfg->ssi.sdea_ssi, cfg->ssi.sdea_ssi_len) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pub_type=%d ", cfg->pub_type) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "tx_type=%d ", cfg->tx_type) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "ann_period=%d ", cfg->announcement_period) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "ttl=%d ", cfg->time_to_live) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "evt_cond=%d ", cfg->event_conditions) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "filter_flag=%d ", cfg->match_filter_flag) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "data_flag=%d ", cfg->data_path_flag) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "dw_int=%d ", cfg->awake_dw_interval) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "fsd_flag=%d ", cfg->further_service_discovery_flag) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "fsd_func=%d ", cfg->fsd_function) < 0)
        goto exit;
    if (cfg->data_path_flag) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "data_type=%d ", cfg->datapath_cfg.datapath_type) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "qos=%d ", cfg->datapath_cfg.qos_required) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "security=%d ", cfg->datapath_cfg.security) < 0)
            goto exit;
        if (cfg->datapath_cfg.qos_required) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "tid=%d ", cfg->datapath_qos_cfg.tid) < 0)
                goto exit;
            if (append_snprintf(&cmd_pos, &cmd_remain, "pkg_size=%d ", cfg->datapath_qos_cfg.service_data_packet_size) < 0)
                goto exit;
            if (append_snprintf(&cmd_pos, &cmd_remain, "data_rate=%d ", cfg->datapath_qos_cfg.mean_data_rate) < 0)
                goto exit;
            if (append_snprintf(&cmd_pos, &cmd_remain, "srv_int=%d ", cfg->datapath_qos_cfg.max_service_interval) < 0)
                goto exit;
        }
    }
    if (cfg->security_cfg.cipher_suite_id_count) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "cs_id=%p,%d ", cfg->security_cfg.cipher_suite_id, cfg->security_cfg.cipher_suite_id_count) < 0)
            goto exit;
    }
    if (cfg->security_cfg.pmkid_count) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "pmkid=%p,%d ", cfg->security_cfg.pmkid, cfg->security_cfg.pmkid_count) < 0)
            goto exit;
    }
    if (append_snprintf(&cmd_pos, &cmd_remain, "group_data_prot=%d ", cfg->security_cfg.group_data_frame_protection) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "group_mgmt_prot=%d ", cfg->security_cfg.group_mgmt_frame_protection) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_setup=%d ", cfg->pairing_cfg.pairing_setup) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nik_cache=%d ", cfg->pairing_cfg.npk_nik_caching) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_verify=%d ", cfg->pairing_cfg.pairing_verify) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_bp_method=%d ", cfg->pairing_cfg.pairing_bootstrapping_method) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_bp_cbd=%d ", cfg->pairing_cfg.pairing_bootstrapping_comeback_delay) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    pos = strstr(res, "pub_id=");
    if (pos) {
        pos += strlen("pub_id=");
        *pub_id = atoi(pos);
        TRACE(0, "%s pub_id %d", __func__, *pub_id);
    } else {
        TRACE(0, "%s pub_id not found", __func__);
        goto exit;
    }

    free(cmd_buf);
    free(res);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    if (res) {
        free(res);
    }
    return -1;
}

int wifi_hal_nan_publish_cancel(int pub_id)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_PUBLISH_CANCEL ") < 0)
        goto exit;

    if (append_snprintf(&cmd_pos, &cmd_remain, "pub_id=%d ", pub_id) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_subscribe(struct bwifi_nan_subscribe_cfg *cfg, int *sub_id)
{
    char *res = NULL;
    int res_len;
    char *pos;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (sub_id) {
        *sub_id = -1;
    } else {
        TRACE(0, "%s sub_id NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_SUBSCRIBE ") < 0)
        goto exit;
    if (cfg->srv_name.name_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "srv_name=%p,%d ", cfg->srv_name.name, cfg->srv_name.name_len) < 0)
        goto exit;
    if (cfg->tx_filter.filter_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "tx_filter=%p,%d ", cfg->tx_filter.filter, cfg->tx_filter.filter_len) < 0)
        goto exit;
    if (cfg->rx_filter.filter_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "rx_filter=%p,%d ", cfg->rx_filter.filter, cfg->rx_filter.filter_len) < 0)
        goto exit;
    if (cfg->ssi.sda_ssi_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "sda_ssi=%p,%d ", cfg->ssi.sda_ssi, cfg->ssi.sda_ssi_len) < 0)
        goto exit;
    if (cfg->ssi.sdea_ssi_len &&
        append_snprintf(&cmd_pos, &cmd_remain, "sdea_ssi=%p,%d ", cfg->ssi.sdea_ssi, cfg->ssi.sdea_ssi_len) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "sub_type=%d ", cfg->sub_type) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "query_period=%d ", cfg->query_period) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "ttl=%d ", cfg->time_to_live) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "filter_flag=%d ", cfg->match_filter_flag) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "dw_int=%d ", cfg->awake_dw_interval) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "cs_id=%p,%d ", cfg->security_cfg.cipher_suite_id, cfg->security_cfg.cipher_suite_id_count) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pmkid=%p,%d ", cfg->security_cfg.pmkid, cfg->security_cfg.pmkid_count) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "group_data_prot=%d ", cfg->security_cfg.group_data_frame_protection) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "group_mgmt_prot=%d ", cfg->security_cfg.group_mgmt_frame_protection) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_setup=%d ", cfg->pairing_cfg.pairing_setup) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nik_cache=%d ", cfg->pairing_cfg.npk_nik_caching) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_verify=%d ", cfg->pairing_cfg.pairing_verify) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_bp_method=%d ", cfg->pairing_cfg.pairing_bootstrapping_method) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pairing_bp_cbd=%d ", cfg->pairing_cfg.pairing_bootstrapping_comeback_delay) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    pos = strstr(res, "sub_id=");
    if (pos) {
        pos += strlen("sub_id=");
        *sub_id = atoi(pos);
        TRACE(0, "%s sub_id %d", __func__, *sub_id);
    }

    free(cmd_buf);
    free(res);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    if (res) {
        free(res);
    }
    return -1;
}

int wifi_hal_nan_subscribe_cancel(int sub_id)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_SUBSCRIBE_CANCEL ") < 0)
        goto exit;

    if (append_snprintf(&cmd_pos, &cmd_remain, "sub_id=%d ", sub_id) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_transmit(struct bwifi_nan_transmit_cfg *cfg)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_TRANSMIT ") < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_update_publish(struct bwifi_nan_update_publish_cfg *cfg)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_UPDATE_PUBLISH ") < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_bootstrapping_req(struct bwifi_nan_bootstrapping_req_cfg *cfg, int *bp_id)
{
    char *res = NULL;
    int res_len;
    char *pos;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (bp_id) {
        *bp_id = -1;
    } else {
        TRACE(0, "%s bp_id NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_BP_REQ ") < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "lid=%d ", cfg->local_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pid=%d ", cfg->peer_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nmi=" MACSTR " ", MAC2STR(cfg->peer_nmi)) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "method=%d ", cfg->bp_method) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "sdea_ssi=%p,%d ", cfg->ssi.sdea_ssi, cfg->ssi.sdea_ssi_len) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    pos = strstr(res, "bp_id=");
    if (pos) {
        pos += strlen("bp_id=");
        *bp_id = atoi(pos);
        TRACE(0, "%s bp_id %d", __func__, *bp_id);
    }

    free(cmd_buf);
    free(res);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    if (res) {
        free(res);
    }
    return -1;
}

int wifi_hal_nan_bootstrapping_resp(struct bwifi_nan_bootstrapping_resp_cfg *cfg)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_BP_RESP ") < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "lid=%d ", cfg->local_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pid=%d ", cfg->peer_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nmi=" MACSTR " ", MAC2STR(cfg->peer_nmi)) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "bp_id=%d ", cfg->bp_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "status=%d ", cfg->status) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "method=%d ", cfg->bp_method) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "sda_ssi=%p,%d ", cfg->ssi.sda_ssi, cfg->ssi.sda_ssi_len) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "sdea_ssi=%p,%d ", cfg->ssi.sdea_ssi, cfg->ssi.sdea_ssi_len) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_pairing_req(struct bwifi_nan_pairing_req_cfg *cfg, int *pairing_id)
{
    char *res = NULL;
    int res_len;
    char *pos;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (!cfg) {
        TRACE(0, "%s cfg NULL error", __func__);
        return -1;
    }

    if (cfg->type != BWIFI_NAN_PAIRING_SETUP && cfg->type != BWIFI_NAN_PAIRING_VERIFICATION) {
        TRACE(0, "%s type %d error", __func__, cfg->type);
        return -1;
    }

    if (pairing_id) {
        *pairing_id = -1;
    } else {
        TRACE(0, "%s pairing_id NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (cfg->type == BWIFI_NAN_PAIRING_SETUP) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_PAIRING_SETUP_REQ ") < 0)
            goto exit;
    }
    if (cfg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_PAIRING_VERIFY_REQ ") < 0)
            goto exit;
    }
    if (append_snprintf(&cmd_pos, &cmd_remain, "lid=%d ", cfg->local_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pid=%d ", cfg->peer_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nmi=" MACSTR " ", MAC2STR(cfg->peer_nmi)) < 0)
        goto exit;
    if (cfg->key_info.key_type == BWIFI_NAN_SECURITY_KEY_INPUT_PASSPHRASE) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "pwd=%p,%d ", cfg->key_info.key, cfg->key_info.key_len) < 0)
            goto exit;
    }
    if (cfg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "nira_nonce=%p ", cfg->nira.nonce) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "nira_tag=%p ", cfg->nira.tag) < 0)
            goto exit;
    }

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    pos = strstr(res, "pairing_id=");
    if (pos) {
        pos += strlen("pairing_id=");
        *pairing_id = atoi(pos);
        TRACE(0, "%s pairing_id %d", __func__, *pairing_id);
    }

    free(cmd_buf);
    free(res);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    if (res) {
        free(res);
    }
    return -1;
}

int wifi_hal_nan_pairing_resp(struct bwifi_nan_pairing_resp_cfg *cfg)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (cfg->type != BWIFI_NAN_PAIRING_SETUP && cfg->type != BWIFI_NAN_PAIRING_VERIFICATION) {
        TRACE(0, "%s type %d error", __func__, cfg->type);
        return -1;
    }

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;
    if (cfg->type == BWIFI_NAN_PAIRING_SETUP) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_PAIRING_SETUP_RESP ") < 0)
            goto exit;
    }
    if (cfg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_PAIRING_VERIFY_RESP ") < 0)
            goto exit;
    }
    if (append_snprintf(&cmd_pos, &cmd_remain, "ins_id=%d ", cfg->pairing_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "resp_code=%d ", cfg->resp_code) < 0)
        goto exit;
    if (cfg->type == BWIFI_NAN_PAIRING_SETUP) {
        if (cfg->key_info.key_type == BWIFI_NAN_SECURITY_KEY_INPUT_PASSPHRASE) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "pwd=%p,%d ", cfg->key_info.key, cfg->key_info.key_len) < 0)
                goto exit;
        }
    }
    if (cfg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "nira_nonce=%p ", cfg->nira.nonce) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "nira_tag=%p ", cfg->nira.tag) < 0)
            goto exit;
    }

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_datapath_req(struct bwifi_nan_datapath_req_cfg *cfg, int *ndp_id)
{
    char *res = NULL;
    int res_len;
    char *pos;
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    if (ndp_id) {
        *ndp_id = -1;
    } else {
        TRACE(0, "%s ndp_id NULL error", __func__);
        return -1;
    }

    res = malloc(ALLOC_REPLY_SIZE);
    if (res == NULL) {
        TRACE(0, "%s: Failed to malloc reply buffer", __func__);
        goto exit;
    }
    res_len = ALLOC_REPLY_SIZE - 1;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_DATAPATH_REQ ") < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "lid=%d ", cfg->local_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pid=%d ", cfg->peer_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nmi=" MACSTR " ", MAC2STR(cfg->peer_nmi)) < 0)
        goto exit;
    if (cfg->sec_cfg.security) {
        if (cfg->sec_cfg.security & BWIFI_NDP_TKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "security=%d ", cfg->sec_cfg.tksa_csid) < 0)
                goto exit;
        }
        if (cfg->sec_cfg.security & BWIFI_NDP_GTKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "gtksa=%d ", cfg->sec_cfg.gtksa_csid) < 0)
                goto exit;
        }
        if (cfg->sec_cfg.security & BWIFI_NDP_IGTKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "igtksa=%d ", cfg->sec_cfg.igtksa_csid) < 0)
                goto exit;
        }
        if (cfg->sec_cfg.security & BWIFI_NDP_BIGTKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "bigtksa=%d ", cfg->sec_cfg.bigtksa_csid) < 0)
                goto exit;
        }
        if (cfg->key_info.key_type == BWIFI_NAN_SECURITY_KEY_INPUT_PMK) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "pmk=%p,%d ", cfg->key_info.key, cfg->key_info.key_len) < 0)
                goto exit;
        }
        if (cfg->key_info.key_type == BWIFI_NAN_SECURITY_KEY_INPUT_PMKID) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "pmkid=%p,%d ", cfg->key_info.key, cfg->key_info.key_len) < 0)
                goto exit;
        }
    }
    if (append_snprintf(&cmd_pos, &cmd_remain, "qos=%d ", cfg->qos_required) < 0)
        goto exit;
    if (cfg->qos_required) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "tid=%d ", cfg->qos_cfg.tid) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "pkg_size=%d ", cfg->qos_cfg.service_data_packet_size) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "data_rate=%d ", cfg->qos_cfg.mean_data_rate) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "srv_int=%d ", cfg->qos_cfg.max_service_interval) < 0)
            goto exit;
    }
    if (cfg->transport_protocol == BWIFI_NAN_TRANSPORT_PROTO_TCP) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "tcp=%d ", cfg->transport_port) < 0)
            goto exit;
    }
    if (cfg->transport_protocol == BWIFI_NAN_TRANSPORT_PROTO_UDP) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "udp=%d ", cfg->transport_port) < 0)
            goto exit;
    }

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, res, &res_len, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    pos = strstr(res, "ndp_id=");
    if (pos) {
        pos += strlen("ndp_id=");
        *ndp_id = atoi(pos);
        TRACE(0, "%s ndp_id %d", __func__, *ndp_id);
    }

    free(cmd_buf);
    free(res);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    if (res) {
        free(res);
    }
    return -1;
}

int wifi_hal_nan_datapath_resp(struct bwifi_nan_datapath_resp_cfg *cfg)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_DATAPATH_RESP ") < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "pid=%d ", cfg->peer_srv_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "nmi=" MACSTR " ", MAC2STR(cfg->peer_nmi)) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "ins_id=%d ", cfg->ndp_ins_id) < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "resp_code=%d ", cfg->resp_code) < 0)
        goto exit;
    if (cfg->sec_cfg.security) {
        if (cfg->sec_cfg.security & BWIFI_NDP_TKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "security=%d ", cfg->sec_cfg.tksa_csid) < 0)
                goto exit;
        }
        if (cfg->sec_cfg.security & BWIFI_NDP_GTKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "gtksa=%d ", cfg->sec_cfg.gtksa_csid) < 0)
                goto exit;
        }
        if (cfg->sec_cfg.security & BWIFI_NDP_IGTKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "igtksa=%d ", cfg->sec_cfg.igtksa_csid) < 0)
                goto exit;
        }
        if (cfg->sec_cfg.security & BWIFI_NDP_BIGTKSA_SUPPORT) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "bigtksa=%d ", cfg->sec_cfg.bigtksa_csid) < 0)
                goto exit;
        }
        if (cfg->key_info.key_type == BWIFI_NAN_SECURITY_KEY_INPUT_PMK) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "pmk=%p,%d ", cfg->key_info.key, cfg->key_info.key_len) < 0)
                goto exit;
        }
        if (cfg->key_info.key_type == BWIFI_NAN_SECURITY_KEY_INPUT_PMKID) {
            if (append_snprintf(&cmd_pos, &cmd_remain, "pmkid=%p,%d ", cfg->key_info.key, cfg->key_info.key_len) < 0)
                goto exit;
        }
    }
    if (append_snprintf(&cmd_pos, &cmd_remain, "qos=%d ", cfg->qos_required) < 0)
        goto exit;
    if (cfg->qos_required) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "tid=%d ", cfg->qos_cfg.tid) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "pkg_size=%d ", cfg->qos_cfg.service_data_packet_size) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "data_rate=%d ", cfg->qos_cfg.mean_data_rate) < 0)
            goto exit;
        if (append_snprintf(&cmd_pos, &cmd_remain, "srv_int=%d ", cfg->qos_cfg.max_service_interval) < 0)
            goto exit;
    }
    if (cfg->transport_protocol == BWIFI_NAN_TRANSPORT_PROTO_TCP) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "tcp=%d ", cfg->transport_port) < 0)
            goto exit;
    }
    if (cfg->transport_protocol == BWIFI_NAN_TRANSPORT_PROTO_UDP) {
        if (append_snprintf(&cmd_pos, &cmd_remain, "udp=%d ", cfg->transport_port) < 0)
            goto exit;
    }

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}

int wifi_hal_nan_datapath_end(struct bwifi_nan_datapath_end_cfg *cfg)
{
    char *cmd_buf = NULL;
    const size_t cmd_buf_size = 1024;
    size_t cmd_remain = cmd_buf_size;
    char *cmd_pos;

    cmd_buf = malloc(cmd_buf_size);
    if (cmd_buf == NULL) {
        TRACE(0, "%s: Failed to malloc cmd buffer", __func__);
        goto exit;
    }
    cmd_pos = cmd_buf;

    if (append_snprintf(&cmd_pos, &cmd_remain, "NAN_DATAPATH_END ") < 0)
        goto exit;
    if (append_snprintf(&cmd_pos, &cmd_remain, "ins_id=%d ", cfg->ndp_ins_id) < 0)
        goto exit;

    nan_cmd_dump(cmd_buf, strlen(cmd_buf));

    if (wpa_agent_execute_cmd(NAN_VIF, NULL, NULL, 1000, cmd_buf)) {
        TRACE(0, "%s cmd execute error", __func__);
        goto exit;
    }

    free(cmd_buf);
    return 0;

exit:
    if (cmd_buf) {
        free(cmd_buf);
    }
    return -1;
}
#endif /* __AWARE_MODE_SUPPORT__ */

struct bwifi_hal_ops whops = {
    .add_network = wifi_hal_add_network,
    .modify_network = wifi_hal_modify_network,
    .get_networks = wifi_hal_get_networks,
    .del_network = wifi_hal_del_network,
    .enable_network = wifi_hal_enable_network,
    .disable_network = wifi_hal_disable_network,
    .start_scan = wifi_hal_scan,
    .config_scan = wifi_hal_config_scan,
    .abort_scan = wifi_hal_abort_scan,
    .get_scan_result = wifi_hal_get_scan_result,
    .flush_scan_result = wifi_hal_flush_scan_result,
#ifdef WIFI_SCHED_SCAN
    .set_sched_scan = wifi_hal_set_sched_scan,
#endif /* WIFI_SCHED_SCAN */
    .start_connect = wifi_hal_connect,
    .wps_bss_find = wifi_hal_wps_bss_find,
    .wps_connect = wifi_hal_wps_connect,
    .disconnect = wifi_hal_disconnect,
    .get_current_ssid = wifi_hal_get_current_ssid,
    .get_current_bssid = wifi_hal_get_current_bssid,
    .get_current_bss_capa = wifi_hal_get_current_bss_capa,
    .get_dev_mac = wifi_hal_get_dev_mac,
    .get_current_rate = wifi_hal_get_current_rate,
    .get_station_linkinfo = wifi_hal_get_station_linkinfo,
    .set_ifa_ip = wifi_hal_set_ifa_ip,
    .work_channel_notify = wifi_hal_work_channel_notify,
    .init = wifi_hal_init,
    .deinit = wifi_hal_deinit,
    .add_if = wifi_hal_add_if,
    .del_if = wifi_hal_del_if,
    .power_on = wifi_hal_power_on,
    .ps_mode_set = wifi_hal_ps_mode_set,
#ifdef __AP_MODE__
    .softap_start = wifi_hal_softap_start,
    .softap_stop = wifi_hal_softap_stop,
    .softap_config_set = wifi_hal_softap_config_set,
    .softap_peer_num_set = wifi_hal_softap_peer_num_set,
    .softap_vendor_elements_set = wifi_hal_softap_vendor_elements_set,
    .softap_peer_query = wifi_hal_softap_peer_query,
    .softap_disconnect_sta = wifi_hal_softap_disconnect_sta,
#endif
    .channel_switch = wifi_hal_channel_switch,
    .set_country_code = wifi_hal_set_country_code,
    .get_country_code = wifi_hal_get_country_code,
    .get_supported_chan_list = wifi_hal_get_supported_chan_list,
    .set_wpa_log_level = wifi_hal_set_wpa_log_level,
    .set_probe_req_filter = wifi_hal_probe_req_filter,
    .send_mgmt_frame = wifi_hal_send_mgmt_frame,
    .data_rate_set = wifi_hal_data_rate_set,
    .noa_request = wifi_hal_noa_request,
    .twt_setup = wifi_hal_twt_setup,
    .twt_teardown = wifi_hal_twt_teardown,
#ifdef __RXF_HELPER__
    .rxf_enable = wifi_hal_rxf_enable,
    .rxf_update = wifi_hal_rxf_update,
#endif
#ifdef __SET_ARP_OFFLOAD__
    .set_arp_offload = wifi_hal_set_arp_offload,
#endif
#ifdef __SET_ARP_KEEP_ALIVE__
    .set_arp_keepalive = wifi_hal_set_arp_keepalive,
#endif
#ifdef __SET_BEACON_FILTER__
    .set_beacon_filter = wifi_hal_set_beacon_filter,
#endif
#ifdef WIFI_BT_COEX_SUPPORT
    .coex_cmd = wifi_hal_coex_cmd,
#endif
    .reset = wifi_hal_reset,
    .mgmt_recv_cb_set = wifi_hal_mgmt_frame_recv_cb_set,
#ifdef CSI_REPORT
    .csi_recv_cb_set = wifi_hal_csi_recv_cb_set,
    .csi_cap_req = wifi_hal_csi_cap_req,
#endif
    .event_cb_set = wifi_hal_event_cb_set,
    .str_cmd = wifi_hal_str_cmd,
    .dat_cmd = wifi_hal_dat_cmd,
#ifdef __P2P_MODE_SUPPORT__
    .p2p_cmd = wifi_hal_p2p_cmd,
    .p2p_persistent_connect = wifi_hal_p2p_persistent_connect,
#endif
#ifdef IEEE8021X_SUPPORT
    .eap_config_set = wifi_hal_eap_config_set,
#endif
    .ext_vendor_cmd = wifi_hal_ext_vendor_cmd,
    .trigger_send = wifi_hal_trigger_send,
    .burst_tx_send = wifi_hal_burst_tx_send,
    .bcn_q_tx_done_cb_set = wifi_hal_bcn_q_tx_done_cb_set,
#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
    .spurious_frame_recv_cb_set = wifi_hal_spurious_frame_recv_cb_set,
#endif
    .radar_detected_recv_cb_set = wifi_hal_radar_detected_recv_cb_set,
#ifdef __WIFI_RM_EXTEND__
    .rm_result_cb_set = wifi_hal_rm_result_recv_cb_set,
#endif
    .bcn_prefin = wifi_hal_bcn_prefin,
#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
    .tx_data_frame_ack_cb_set = wifi_hal_tx_data_frame_ack_cb_set,
#endif
#ifdef WIFI_TX_PKTLOSS_IND
    .tx_pktloss_cb_set = wifi_hal_tx_pktloss_cb_set,
#endif
    .get_tp_dbg_stats = wifi_hal_get_tp_dbg_stats,
    .get_lp_dbg_info = wifi_hal_get_lp_dbg_info,
    .rate_stats_en = wifi_hal_enable_rate_stats,
#ifdef __AWARE_MODE_SUPPORT__
    .nan_add_vif = wifi_hal_nan_add_vif,
    .nan_del_vif = wifi_hal_nan_del_vif,
    .nan_get_local_nmi = wifi_hal_nan_get_local_nmi,
    .nan_storage_init = wifi_hal_nan_storage_init,
    .nan_storage_deinit = wifi_hal_nan_storage_deinit,
    .nan_storage_get = wifi_hal_nan_storage_get,
    .nan_storage_set = wifi_hal_nan_storage_set,
    .nan_get_paired_dev_count = wifi_hal_nan_get_paired_dev_count,
    .nan_delete_all_paired_dev = wifi_hal_nan_delete_all_paired_dev,
    .nan_start = wifi_hal_nan_start,
    .nan_stop = wifi_hal_nan_stop,
    .nan_publish = wifi_hal_nan_publish,
    .nan_publish_cancel = wifi_hal_nan_publish_cancel,
    .nan_subscribe = wifi_hal_nan_subscribe,
    .nan_subscribe_cancel = wifi_hal_nan_subscribe_cancel,
    .nan_transmit = wifi_hal_nan_transmit,
    .nan_update_publish = wifi_hal_nan_update_publish,
    .nan_bootstrapping_req = wifi_hal_nan_bootstrapping_req,
    .nan_bootstrapping_resp = wifi_hal_nan_bootstrapping_resp,
    .nan_pairing_req = wifi_hal_nan_pairing_req,
    .nan_pairing_resp = wifi_hal_nan_pairing_resp,
    .nan_datapath_req = wifi_hal_nan_datapath_req,
    .nan_datapath_resp = wifi_hal_nan_datapath_resp,
    .nan_datapath_end = wifi_hal_nan_datapath_end,
#endif /* __AWARE_MODE_SUPPORT__ */
};
