#ifndef _NET_UTILS_ADHOC_H_
#define _NET_UTILS_ADHOC_H_

#include <stdint.h>

typedef enum  {
    ADHOC_BW_20M,
    ADHOC_BW_40M,
    ADHOC_BW_80M,
    ADHOC_BW_MAX,       /* invalid */
} ADHOC_BW_E;

int net_utils_adhoc_start(int ch, ADHOC_BW_E bw, int bcn, char* security, char* pwd);
int net_utils_adhoc_start2(int ch, ADHOC_BW_E bw, int bcn, char* security, char* pwd, char* ssid);
void net_utils_adhoc_stop();

int net_utils_adhoc_add(char* mac);
int net_utils_adhoc_add_hex(uint8_t* mac);
int net_utils_adhoc_remove(char* mac);
int net_utils_adhoc_update(char* mac, int type, int value);

int net_utils_adhoc_sendto(char* from, char* to, uint8_t* data, uint32_t len);
int net_utils_adhoc_sendto2(uint8_t* from, uint8_t* to, uint8_t* data, uint32_t len);

int net_utils_set_ip(char* ip, char* mask, char* gw);
int net_utils_adhoc_switch_ch(int channel);
int net_utils_adhoc_get_status();
int net_utils_adhoc_is_running();

int net_utils_adhoc_get_mac_hex(uint8_t* mac, uint32_t len);
int net_utils_adhoc_get_mac_str(char* mac, uint32_t len);

typedef int (*net_utils_adhoc_evt_cb_t)(void *userdata, char* evt, void* arg1, void* arg2, void* arg3);
typedef void (*net_utils_adhoc_bcn_recv_cb_t)(void *bssid, uint8_t *data, uint32_t length, void *arg);
typedef void (*net_utils_adhoc_cca_result_cb_t)(uint16_t channel, uint32_t busy_time, uint32_t detect_time, int average_rssi, void *arg);

int net_utils_adhoc_add_evt_cb(net_utils_adhoc_evt_cb_t cb, void* userdata);
void net_utils_adhoc_remove_evt_cb(net_utils_adhoc_evt_cb_t cb, void* userdata);

int net_utils_adhoc_tsf_sync_enable(char* mac);
int net_utils_adhoc_tsf_sync_enable_hex(uint8_t* mac);

int net_utils_adhoc_update_ie(uint8_t* ie_data, int data_len);
int net_utils_adhoc_set_bcn_recv_cb(net_utils_adhoc_bcn_recv_cb_t cb, void* userdata);
int net_utils_adhoc_find_ie_info(const uint8_t *buf, uint32_t len, const uint8_t **ie_buf, uint8_t *ie_len);
int net_utils_adhoc_get_link_rssi(uint8_t* mac);
void net_utils_adhoc_stop_beaconing();
void net_utils_adhoc_start_beaconing();

void net_utils_adhoc_wifi_config_vif_num_on_ap_mode(void);
int net_utils_adhoc_get_current_channel();

int net_utils_adhoc_set_cca_detect_cb(net_utils_adhoc_cca_result_cb_t cb, void* userdata);
int net_utils_adhoc_detect_channel_cca(uint16_t channel, uint64_t start_time, uint32_t detect_time);

int net_utils_adhoc_get_wifi_crush_status();
void net_utils_adhoc_reset_wifi_crush_status();

#endif // _NET_UTILS_ADHOC_H_
