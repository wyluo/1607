#ifndef _WIFI_CH_OPT_
#define  _WIFI_CH_OPT_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    band_type_unknown,
    band_type_1, // 36 40 44 48
    band_type_2, // 149 153 157 161 165
} band_type_e;

typedef struct {
    uint8_t bssid[6];
    uint8_t channel;
    int8_t rssi;
    int8_t used;
} nm_wifi_info_t;

void wifi_ch_opt_api_init(int dfs_support);

void wifi_ch_opt_api_release();

int wifi_ch_opt_api_get_best_ch();

int wifi_ch_opt_api_get_ch_by_ssid(char* ssid);

int wifi_ch_opt_api_get_ch_by_ssid2(const uint8_t* ch_map, int count, char* ssid, uint8_t* mac);

int wifi_ch_opt_api_get_info_by_ssid(const uint8_t* ch_map, int ch_count, char* ssid,
                                      nm_wifi_info_t* info_map, int info_map_count, int* used);

int wifi_ch_opt_api_sta2_get_info_by_ssid(const uint8_t* ch_map, int ch_count, char* ssid,
                                      nm_wifi_info_t* info_map, int info_map_count, int* used);

uint8_t wifi_ch_opt_api_get_next_valid_channel();
void wifi_ch_opt_api_debug();

band_type_e wifi_ch_opt_api_convert_band_type(int ch);
uint32_t wifi_ch_opt_api_get_last_traverse_duration(uint32_t* last_traverse_index);

#ifdef __cplusplus
}
#endif

#endif //_WIFI_CH_OPT_
