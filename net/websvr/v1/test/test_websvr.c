#include "debug.h"
#include "hal_sysfreq.h"
#include "net_system.h"
#include "websvr.h"

static void* websvr_handle = NULL;

int test_websvr(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc < 2, -1, "please input cmd (start/stop)");

    char* cmd = argv[1];
    int err = -1;
    net_sysfreq_req(NET_SYSFREQ_USER_NET, HAL_CMU_FREQ_208M);
    do {
        int ret = -1;
        if (strcmp(cmd, "start") == 0) {
            websvr_handle = websvr_open();
            CHECK_RET_BREAK(!websvr_handle, "websvr_open error");
            ret = websvr_start(websvr_handle);
            CHECK_RET_BREAK(ret != 0, "websvr_start error");
        } else if (strcmp(cmd, "stop") == 0) {
            if (websvr_handle) {
                websvr_stop(websvr_handle);
                websvr_close(websvr_handle);
                websvr_handle = NULL;
            }
        } else {
            dprt("unknown cmd: %s", cmd);
            break;
        }
        err = 0;
    } while (0);
    return err;
}
