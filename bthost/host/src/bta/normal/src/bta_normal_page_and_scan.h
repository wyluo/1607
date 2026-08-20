#pragma once

#include "bta_normal_internal.h"

#define PAGE_ENTRY_NUM_MAX DEVICE_NUM_MAX

typedef enum
{
    SCAN_DISABLED,
    SCAN_CONNECTABLE_ONLY,
    SCAN_DISCOVERABLE_CONNECTABLE,
    SCAN_LIMITED,
} scan_enable_t;

typedef struct
{
    scan_enable_t scan_enable;
    bt_bdaddr_t addrs[PAGE_ENTRY_NUM_MAX];
} page_and_scan_policy_t;

void page_and_scan_init(uint16_t delay_page_after_page_timeout);

void page_and_scan_set_policy(const page_and_scan_policy_t *policy);

void page_and_scan_run();

void page_update_state_on_bt_acl_connect_fail(const bt_bdaddr_t *addr, uint8_t reason);
void page_update_state_on_bt_acl_connected(const bt_bdaddr_t *addr);
void page_update_state_on_bt_acl_incoming(const bt_bdaddr_t *addr);

void page_set_count(const bt_bdaddr_t *addr, uint8_t reason, uint16_t count, uint16_t timeout);
void page_set_all_count(uint8_t reason, uint16_t count, uint16_t timeout);
void page_clear_all_count();

bool page_idle();
bool page_exist();
bool page_exist_by_reason(uint8_t reason);

void page_block_page(bool block);
void page_block_page_when_streaming(bool block);

void scan_set_iscan_type_and_activity(uint8_t type, uint16_t interval, uint16_t window);
void scan_set_pscan_type_and_activity(uint8_t type, uint16_t interval, uint16_t window);
