#ifndef _MAC_UTILS_H_
#define _MAC_UTILS_H_

#include <stdint.h>

#define MAC_FORMAT "%02x:%02x:%02x:%02x:%02x:%02x"
#define MAC_FORMAT_VALUE(dst) dst[0],dst[1],dst[2],dst[3],dst[4],dst[5]  

int mac_utils_is_valid(uint8_t* mac, int len);
int mac_utils_mac_str2hex(const char* str_mac, uint8_t* hex_mac);
int mac_utils_mac_hex2str(uint8_t* hex_mac, uint32_t hex_mac_len, char* str_mac, int str_mac_len);
int mac_utils_is_same(uint8_t* mac1, uint8_t* mac2);
int mac_utils_str_is_same(char* mac1, uint32_t mac1_len, char* mac2, uint32_t mac2_len);
int mac_utils_is_broadcast(uint8_t* mac, uint32_t len);
/* printf-compatible helper (stack-allocated, thread-safe, reentrant)
 * Usage: dprt("mac:%s local:%s", mac_to_str(mac1), mac_to_str(mac2));
 */
typedef struct { char s[18]; } mac_str_t;  /* "xx:xx:xx:xx:xx:xx\0" */
mac_str_t mac_utils_mac_to_str(uint8_t* mac);
#define mac_to_str(mac) mac_utils_mac_to_str(mac).s

/* Convert MAC address to CRC32 hash value */
uint32_t mac_utils_mac_to_crc32_hash(uint8_t* mac);


#endif // _MAC_UTILS_H_