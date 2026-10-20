#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "websvr_api.h"
#include "websvr_fw_upload.h"
#include "cmsis_os.h"

static int end_flags = 0;
static int recv_len = 0;
int fw_upload_recv_callback(void *userdata, fw_upload_event_type_e type, void* arg1, void* arg2, void* arg3){
    // uint8_t *data = NULL;
    // int data_len = 0;
    switch(type){
    case fw_upload_event_type_data_length:
        dprt("all_data_length %d", *((uint32_t *)arg1) );
        break;
    case fw_upload_event_type_data:
        // data = (uint8_t *)arg1;
        // data_len = *((int *)arg2);
        // HEX_CHAR_DUMP("recv", data, data_len);
        recv_len += *((int *)arg2);
        break;
    case fw_upload_event_type_eof:
        end_flags = 1;
        break;
    case fw_upload_event_type_error:
        end_flags = 1;
        if(arg1) {eprt("%s", (char *)arg1);}
        break;
    default:
        eprt("unknow type");
        break;
    }
    return 0;
}

int test_websvr_fw_upload(int argc, char* argv[]) {
    end_flags = 0;
    void* handle = websvr_register_fw_upload(fw_upload_recv_callback, NULL);
    CHECK_RET_RETURN(!handle, -1, "!handle");

    while(!end_flags){ osDelay(200); }
    printf("recv_len %d\n", recv_len);
    websvr_unregister_fw_upload(handle);

    return 0;
}
