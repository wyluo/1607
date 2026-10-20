#include "debug.h"
#include "websvr_wificonfig.h"

int test_websvr_wificonfig(int argc, char* argv[]) {
    int ret = websvr_register_wificonfig();
    return ret;
}