#ifndef _WEBSVR_FW_UPLOAD_H_
#define _WEBSVR_FW_UPLOAD_H_

typedef enum{
    fw_upload_event_type_data_length = 0,
    fw_upload_event_type_data,
    fw_upload_event_type_eof,
    fw_upload_event_type_error,
}fw_upload_event_type_e;

typedef int (*fw_upload_event_callback_t)(void *userdata, fw_upload_event_type_e type, void* arg1, void* arg2, void* arg3);

void *websvr_register_fw_upload(fw_upload_event_callback_t cb, void* param);
int websvr_unregister_fw_upload(void *handle);

#endif // _WEBSVR_FW_UPLOAD_H_
