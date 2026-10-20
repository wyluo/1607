#ifndef _WEBSVR_WIFICONFIG_H_
#define _WEBSVR_WIFICONFIG_H_

int websvr_register_wificonfig();
int websvr_unregister_wificonfig();

int websvr_wificonfig_is_ready();
void* websvr_wificonfig_get_info();
char* websvr_wificonfig_get_ssid(void* info_in);
char* websvr_wificonfig_get_pwd(void* info_in);
char* websvr_wificonfig_get_channel(void* info_in);
char* websvr_wificonfig_get_conn_type(void* info_in);
char* websvr_wificonfig_get_group_id(void* info_in);

#endif // _WEBSVR_WIFICONFIG_H_
