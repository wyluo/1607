#ifndef _NET_UTILS_H_
#define _NET_UTILS_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int net_utils_getip(char* buffer, int bufferlen);
int net_utils_is_ap_mode();
int net_utils_get_mac_hex(unsigned char* buff, int buff_len);
int net_utils_mac_str(char* mac, int len);
int net_utils_is_connected();
int net_utils_get_mac_by_interface(const char* ifName, uint8_t* outMAC);
int net_utils_connect(char* ssid, char* pwd);
int net_utils_hidden_connect(char* ssid, char* pwd);
void net_utils_disconnect();
void net_utils_set_reconnect_retries(uint8_t retry_cnt);
uint8_t net_utils_get_channel();
int net_utils_get_current_rssi(void);

#ifdef __cplusplus
}
#endif

#endif //_NET_UTILS_H_
