#ifndef _NET_UTILS_P2P_H_
#define _NET_UTILS_P2P_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    char* ssid;
    char* pwd;
    uint32_t channel;
} net_utils_p2p_conn_config_t;

int net_utils_p2p_init();
int net_utils_p2p_deinit();
int net_utils_p2p_is_enabled();
int net_utils_p2p_getip(char* buffer, int bufferlen);
int net_utils_p2p_get_rssi();
int net_utils_p2p_mac_str(char* mac, int len);
int net_utils_p2p_is_connected();
int net_utils_p2p_connect_sync(char *ssid, char *pwd, int timeout_ms, int* running);
int net_utils_p2p_connect_with_config(net_utils_p2p_conn_config_t config, int timeout_ms, int* running);
void net_utils_p2p_disconnect();
int net_utils_p2p_gc_get_bssid(uint8_t* bssid, uint32_t bssid_len);
int net_utils_p2p_vendor_set_hw_bssid(uint8_t* bssid, uint32_t bssid_len);

#ifdef __cplusplus
}
#endif

#endif //_NET_UTILS_P2P_H_
