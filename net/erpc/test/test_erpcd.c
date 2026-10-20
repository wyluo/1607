#include "erpc_debug.h"
#include "func_map_env.h"
#include "erpcd.h"
#include "time_utils.h"
#include <stdlib.h>

struct conn_s {
    void *ctx;
};
typedef struct conn_s conn_t;

static void* conn_init(void *opaque) {
    conn_t* conn = calloc(1, sizeof(conn_t));
    conn->ctx = opaque;
    return conn;
}

static void conn_request(void *ptr, const char* cmd, int seq, uint8_t* req, uint32_t req_len,  uint8_t** rsp, uint32_t* rsp_len) {
    dprt("%s:%d", cmd, seq);
    dprt("%d:%s", req_len, (char*)req);
    *rsp = (uint8_t*)strdup("response:hello");
    *rsp_len = strlen("response:hello");
}

static void conn_destroy(void *ptr) {
    free(ptr);
}

static int conn_is_alive(void *ptr) {
    return 1;
}

int test_erpcd(int argc, char* argv[]) {
    int port = 5188;

    erpcd_callbacks_t cbs;
    memset(&cbs, 0, sizeof(cbs));
    cbs.opaque = NULL;
    cbs.conn_init = &conn_init;
    cbs.conn_request = &conn_request;
    cbs.conn_destroy = &conn_destroy;
    cbs.conn_is_alive = &conn_is_alive;

    void* handle = erpcd_open();
    CHECK_RET_RETURN(!handle, -1, "erpcd_open");

    erpcd_set_callback(handle, cbs);

    int ret = erpcd_start(handle, port);
    CHECK_RET_RETURN(ret < 0, -1, "erpcd_open");

    while(func_map_env_is_running()) { delay_ms(100); } 

    erpcd_close(handle);

    return 0;
}