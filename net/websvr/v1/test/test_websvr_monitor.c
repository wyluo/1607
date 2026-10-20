#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "time_utils.h"
#include "websvr_monitor.h"

void* websvr_monitor_handle = NULL;

static int websvr_monitor_event_callback(char* event, void* event_param1, void* event_param2, void* cb_param) {
    CHECK_RET_RETURN(!event, -1, "!event");

    dprt("event: %s", event);
    return 0;
}

int test_websvr_monitor(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc < 2, -1, "please input cmd (start/stop/set)");

    char* cmd = argv[1];
    int err = -1;
    do {
        int ret = -1;
        if (strcmp(cmd, "start") == 0) {
            websvr_monitor_handle = websvr_monitor_open();
            CHECK_RET_BREAK(!websvr_monitor_handle, "websvr_monitor_open error");
            ret = websvr_monitor_set_event_callback(websvr_monitor_handle, websvr_monitor_event_callback, NULL);
            CHECK_RET_BREAK(ret != 0, "websvr_monitor_set_event_callback error");
            ret = websvr_monitor_start(websvr_monitor_handle);
            CHECK_RET_BREAK(ret != 0, "websvr_monitor_start error");
        } else if (strcmp(cmd, "stop") == 0) {
            if (websvr_monitor_handle) {
                websvr_monitor_stop(websvr_monitor_handle);
                websvr_monitor_close(websvr_monitor_handle);
                websvr_monitor_handle = NULL;
            }
        } else {
            dprt("unknown cmd: %s", cmd);
            break;
        }
        err = 0;
    } while (0);
    return err;
}