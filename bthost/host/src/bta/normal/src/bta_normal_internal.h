#pragma once

#include "bta_normal_ux_api.h"

#include "bthost_logger.h"
#include "ble_aob_common.h"

#define PAGE_REASON_NUM_MAX 4

#define BT_LINK_NUM_MAX BT_DEVICE_NUM
#if BLE_AUDIO_ENABLED
#define LE_LINK_NUM_MAX (AOB_COMMON_MOBILE_CONNECTION_MAX - 1)
#else
#define LE_LINK_NUM_MAX 1
#endif

#define DEVICE_NUM_MAX MAX(BT_LINK_NUM_MAX, LE_LINK_NUM_MAX)

bool bdaddrcmp(const bt_bdaddr_t *a, const bt_bdaddr_t *b);
#define SSTR_MAX 6

struct _sstr_t
{
    char data[SSTR_MAX];
};

struct _sstr_t _bdaddr2sstr(const bt_bdaddr_t *addr);

#define bdaddr2sstr(p) _bdaddr2sstr(p).data



void report_bt_subsys_state_changed(bta_subsys_state_t state);
void report_pairing_mode_changed(bool enabled);
void report_page_state_change(const bt_bdaddr_t *addr, bool page_started);
