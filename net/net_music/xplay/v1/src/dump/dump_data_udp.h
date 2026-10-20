#ifndef _DUMP_DATA_UDP_H
#define _DUMP_DATA_UDP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void* dump_data_udp_open(char* ip, int port);
void dump_data_udp_close(void* handle);
int dump_data_udp_write(uint8_t* buf, uint32_t len);
int dump_data_udp_set(char* key, void* value);

#ifdef __cplusplus
}
#endif

#endif /* _DUMP_DATA_UDP_H */
