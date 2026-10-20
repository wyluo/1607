#ifndef _PAIRING_SET_H_
#define _PAIRING_SET_H_

#include <stdint.h>

#define PAIRING_DEVICE_MAX 12

typedef enum {
    PAIRING_ROLE_SLAVE,
    PAIRING_ROLE_MASTER,
    PAIRING_ROLE_MASTER_SLAVE,
    PAIRING_ROLE_MAX
} PAIRING_ROLE_E;

typedef struct {
    int role;
    int ch_type;
    uint8_t mac[6];
} pairing_dev_info_t;

typedef struct {
    pairing_dev_info_t dev_info[PAIRING_DEVICE_MAX];
    uint8_t dev_count;
    uint8_t master_index;
} pairing_set_param_t;

typedef struct {
    uint8_t value[6];
} pairing_dev_mac_t;

int pairing_set_remote(uint8_t* dst_mac, pairing_set_param_t* param, int timeout_ms);
int pairing_set_local(pairing_set_param_t* param);
int pairing_reset_local();
int pairing_set(pairing_set_param_t* param, int timeout_ms);
int pairing_set_remote(uint8_t* dst_mac, pairing_set_param_t* param, int timeout_ms);
int pairing_set_master_index_by_mac(char* master_mac);
int pairing_set_change_master_index_to_my();
int pairing_set_master_index_is_my();
int pairing_set_release_master_index_from_my();
int pairing_get_from_local(pairing_set_param_t* param);

int pairing_debug(pairing_set_param_t* param);
int pairing_update_local(pairing_set_param_t* param);
int pairing_update(pairing_set_param_t* param, int timeout_ms);
int pairing_update_remote(uint8_t* dst_mac, pairing_set_param_t* param, int timeout_ms);
int pairing_find_local_info_from_param(pairing_set_param_t* param, pairing_dev_info_t* out);
int pairing_find_master_info_from_param(pairing_set_param_t* param, pairing_dev_info_t* out);
int pairing_find_master_slave_info_from_param_except_me(pairing_set_param_t* param, pairing_dev_info_t* out, int* index);
int pairing_find_index_from_param_by_mac(pairing_set_param_t* param, uint8_t* mac, uint8_t* index);
int pairing_find_info_from_param_by_role(pairing_set_param_t* param, pairing_dev_info_t* out, int role);
int pairing_find_info_from_param_by_index(pairing_set_param_t* param, pairing_dev_info_t* out, int index);
int pairing_find_info_from_param_by_mac(pairing_set_param_t* param, pairing_dev_info_t* out, uint8_t* mac, uint8_t* index);
int pairing_find_info_from_param_is_exist(pairing_set_param_t* param, uint8_t* mac);
int pairing_info_is_valid();

int pairing_info_convert_to_str(pairing_set_param_t* param, char* buf, uint32_t capacity, uint32_t* used);
int pairing_info_convert_from_str(char* buf, uint32_t len, pairing_set_param_t* param);

int pairing_add_new_item(pairing_set_param_t* param, uint8_t* mac, int ch, int role);
int pairing_compare_find_new(pairing_set_param_t* old, pairing_set_param_t* new, pairing_dev_mac_t* mac,  uint32_t count, uint32_t* used);

#endif // _PAIRING_SET_H_

