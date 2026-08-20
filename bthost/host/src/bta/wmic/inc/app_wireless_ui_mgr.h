#ifndef __APP_WIRELESS_UI_MGR_H__
#define __APP_WIRELESS_UI_MGR_H__

typedef struct
{
    bool always_interlaced_scan;
} app_wireless_config_t;

void app_wireless_mgr_pairing_mode_entry_hook();
void app_wireless_mgr_pairing_mode_exit_hook();
app_wireless_config_t *app_wireless_get_config();
bool app_wireless_accept_conn_req_ongoing();
#endif /* #ifndef __APP_WIRELESS_UI_MGR_H__ */
