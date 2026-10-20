#include "debug.h"
#include "func_map_env.h"
#include "time_utils.h"
#include "websvr_api.h"

int test_websvr_api(int argc, char* argv[]) {
    int ret = websvr_api_run();
    CHECK_RET_RETURN(ret != 0, -1, "websvr_api_run error");
    while (func_map_env_is_running()) {
        delay_ms(1 * 1000);
    }
    websvr_api_release();

    return ret;
}
