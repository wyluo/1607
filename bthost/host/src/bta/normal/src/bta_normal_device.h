#pragma once

#include "bta_normal_internal.h"

void device_init();

void device_handle_bt_acl_incoming(const bt_bdaddr_t *addr, const uint8_t *cod);
void device_handle_bt_acl_connect_fail(const bt_bdaddr_t *addr);
void device_handle_bt_acl_connected(const bt_bdaddr_t *addr);
void device_handle_bt_acl_disconnected(const bt_bdaddr_t *addr);

void device_handle_lea_acl_connect_fail(const bt_bdaddr_t *addr);
void device_handle_lea_acl_connected(const bt_bdaddr_t *addr);
void device_handle_lea_acl_disconnected(const bt_bdaddr_t *addr);

void device_handle_le_acl_disconnected();
void device_handle_smp_completed();

void device_remove_bt_device(const bt_bdaddr_t *addr);
void device_remove_lea_device(const bt_bdaddr_t *addr);
void device_remove_device(const bt_bdaddr_t *addr);
void device_remove_bond(const bt_bdaddr_t *addr);
void device_remove_all_devices();

uint8_t device_get_device_num_max();
void device_set_device_num_max(uint8_t device_num_max, const bt_bdaddr_t reserved_hint[], uint8_t reserved_hint_count);
void device_remove_lowest_priority(uint8_t count, const bt_bdaddr_t *reserved_hint, uint8_t reserved_hint_count);
uint8_t device_get_priority(const bt_bdaddr_t *addr);

uint8_t device_count_bt_activity();

bool device_check_bt_disconnected(const bt_bdaddr_t *addr);
bool device_check_bt_connected(const bt_bdaddr_t *addr);

uint8_t device_find_all_connected_bt_devices(bt_bdaddr_t out_addrs[BT_LINK_NUM_MAX]);
uint8_t device_find_all_connected_lea_devices(bt_bdaddr_t out_addrs[LE_LINK_NUM_MAX]);

bool device_check_bt_device_num_max_reached();
bool device_check_lea_device_num_max_reached();

bool device_check_any_connected(const bt_bdaddr_t *addr);
bool device_check_bt_initiator(const bt_bdaddr_t *addr);
