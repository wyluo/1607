#define LOG_TAG "scanner"
#include <stdio.h>
#include <string.h>
#include <bt_adapter.h>
#include <bt_le_scan.h>
#include <advertiser_data.h>
#include "scanner.h"
#include "bt_utils/bt_logger.h"

typedef struct
{
    bt_instance_t* inst;
    char filter_name[100];
} scanner_manager_t;

static scanner_manager_t g_scanner;

static void on_scan_result_callback(bt_scanner_t* scanner, ble_scan_result_t* result)
{
    scanner_manager_t* scan_mgr = &g_scanner;
    uint16_t offset = 0;
    uint8_t* addr = NULL;
    while (offset < result->length)
    {
        adv_data_t* ad = (adv_data_t*)&result->adv_data[offset];

        if (ad->type == BT_AD_NAME_COMPLETE ||
            ad->type == BT_AD_NAME_SHORT)
        {
            if (memcmp(ad->data, scan_mgr->filter_name, strlen(scan_mgr->filter_name)) == 0)
            {
                addr = result->addr.addr;
                bt_le_stop_scan(scan_mgr->inst, scanner);
                LOG_D("Found mached device: %s type: %d addr: %02X:%02X:%02X:%02X:%02X:%02X",
                      scan_mgr->filter_name, result->addr_type,
                      addr[5], addr[4], addr[3], addr[2], addr[1], addr[0]);
            }
        }
        offset += ad->len + 1;
    };

}

static void on_scan_status_callback(bt_scanner_t* scanner, uint8_t status)
{
    LOG_D("scan start status %d", status);
}

static void on_scan_stopped_callback(bt_scanner_t* scanner)
{
    LOG_D("scan stop");
}

static scanner_callbacks_t g_callbacks =
{
    .on_scan_result = on_scan_result_callback,
    .on_scan_start_status = on_scan_status_callback,
    .on_scan_stopped = on_scan_stopped_callback,
};

bool scanner_init(bt_instance_t* inst)
{
    scanner_manager_t* scan_mgr = &g_scanner;
    if (scan_mgr->inst != NULL)
    {
        LOG_E("Already init");
    }
    scan_mgr->inst = inst;
    memset(scan_mgr->filter_name, 0, sizeof(scan_mgr->filter_name));
    return true;
}

void scanner_filter_name(const char* name)
{
    scanner_manager_t* scanner = &g_scanner;
    snprintf(scanner->filter_name, sizeof(scanner->filter_name), "%s", name);
    bt_le_start_scan(scanner->inst, &g_callbacks);
    LOG_D("start scan for name %s", name);
}