#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "websvr_api.h"

int test_websvr_api(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc < 2, -1, "please input command");

    char* cmd = argv[1];
    int err = -1;
    do {
        int ret = -1;
        if (0) {
        } else if (strcmp(cmd, "run") == 0) {
            ret = websvr_api_run();
            CHECK_RET_BREAK(ret != 0, "websvr_api_run error");
        } else if (strcmp(cmd, "release") == 0) {
            websvr_api_release();
        } else if (strcmp(cmd, "set") == 0) {
            CHECK_RET_BREAK(argc < 3, "please input set type");
            ret = websvr_api_set(argv[2], argv[3], argv[4]);
            CHECK_RET_BREAK(ret != 0, "websvr_api_set error");
        }
        err = 0;
    } while (0);

    return err;
}
