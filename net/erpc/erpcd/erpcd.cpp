#include "easy_thread.h"
#include "erpcd.h"
#include "erpc_debug.h"
#include "time_utils.h"
#include <stdlib.h>

#include "earbud_rpc_setup.h"


#if defined(__cplusplus)
extern "C"
{
#endif

using namespace erpcShim;

struct erpcd_conn_s {
    int connected;
    void *user_data;
};
typedef struct erpcd_conn_s erpcd_conn_t;

struct erpcd_ctx_s {
    easy_thread_ctx_t* thread_handle;

    erpcd_callbacks_t cbs;

    uint32_t cseq_index;
    RpcEarbudProxy *server_proxy;

    erpcd_conn_t conn;
};

static int add_conn(erpcd_ctx_t* ctx) {
    ctx->conn.connected = 1;
    void* user_data = ctx->cbs.conn_init(ctx->cbs.opaque);
    CHECK_RET_RETURN(!user_data, -1, "conn_init");
    ctx->conn.user_data = user_data;
    dprt("success");
    return 0;
}

static void remove_conn(erpcd_ctx_t *ctx) {
    if (ctx->conn.connected == 0) { return; }
    ctx->cbs.conn_destroy(ctx->conn.user_data);
    ctx->conn.connected = 0;
    dprt("success");
}

static int32_t api_callback(void *user_data, const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output) {
    erpcd_ctx_t* ctx = (erpcd_ctx_t*)user_data;

    uint8_t* rsp_data = NULL;
    uint32_t rsp_data_len = 0;
    ctx->cbs.conn_request(ctx->conn.user_data, cmd_type, seq, input->data, input->dataLength, &rsp_data, &rsp_data_len);

    if(!rsp_data) {
        eprt("!rsp_data"); //TODO
    }

    if(output) {
        output->data = rsp_data;
        output->dataLength = rsp_data_len;
    }
    return 0;

}

static void client_err_callback(erpc_status_t err, uint32_t functionID) {
    if(err != kErpcStatus_Success) { eprt("%d", err); }
}

static void erpc_server_release(erpcd_ctx_t* ctx) {
    if(ctx->server_proxy) {
        ctx->server_proxy->teardown();
        delete ctx->server_proxy;
        ctx->server_proxy = nullptr;
    }
}

static int eprc_sever_init(erpcd_ctx_t* ctx, int port) {
    do {
        ctx->server_proxy = new RpcEarbudProxy("", port);
        CHECK_RET_BREAK(!ctx->server_proxy , "!ctx->server_proxy");
        int ret = ctx->server_proxy->setup(api_callback, ctx);
        ctx->server_proxy->set_client_error_handler(client_err_callback);
        CHECK_RET_BREAK(ret<0 , "ctx->server_proxy->setup()");

        dprt("success");
        return 0;
    } while(0);
    erpc_server_release(ctx);
    return -1;
}

static void erpcd_thread(void* thread_handle, void *user_data) { // arg2: user data
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");

    erpcd_ctx_t* ctx = (erpcd_ctx_t*)user_data;
    (void)ctx;
    erpc_status_t last_err = kErpcStatus_Success;
    while(easy_thread_is_running((easy_thread_ctx_t*)thread_handle)) {
        if (ctx->conn.connected == 0) {
            int ret = ctx->server_proxy->is_connected();
            if (ret == 1) {
                add_conn(ctx);
            } else {
                delay_ms(10);
                continue;
            }
        }

        erpc_status_t err = ctx->server_proxy->get_server_error();
        if (err != last_err) {
            printf("%s(%d) err:%d -> %d\n", __func__, __LINE__, last_err, err);
            last_err = err;
            if (last_err == kErpcStatus_ConnectionClosed) {
                remove_conn(ctx);
            }
        }
        delay_ms(1);
    }
    remove_conn(ctx);
}

void erpcd_close(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*) handle;

    if (ctx->thread_handle) { easy_thread_close(ctx->thread_handle); ctx->thread_handle = NULL; }
    erpcd_stop(ctx);

    if (ctx) { free(ctx);  ctx = NULL; }
}

void* erpcd_open() {
    erpcd_ctx_t* ctx = NULL;
    do {
        ctx = (erpcd_ctx_t *)malloc(sizeof(erpcd_ctx_t));
        CHECK_RET_BREAK(!ctx, "XPLAY_MALLOC");
        memset(ctx, 0, sizeof(erpcd_ctx_t));

        easy_thread_attr_t attr = easy_thread_get_attr((char *)"erpcd_thread", 32 * 1024, erpcd_thread, ctx);
        ctx->thread_handle = easy_thread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "easy_thread_open");

        return ctx;
    } while(0);

    erpcd_close(ctx);
    return NULL;
}

int erpcd_start(void* handle, int port) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*) handle;
    CHECK_RET_RETURN(!ctx->thread_handle, -1, "thread_handle == NULL\n");
    iprt("erpcd_start\n");
    do {
        int ret = eprc_sever_init(ctx, port);
        CHECK_RET_BREAK(ret < 0, "eprc_sever_init");

        ret = easy_thread_start(ctx->thread_handle);
        CHECK_RET_BREAK(ret < 0, "easy_thread_start");

        return 0;
    } while(0);
    erpcd_stop(ctx);
    return -1;
}

void erpcd_stop(void* handle) {
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*) handle;
    // iprt("erpcd_stop\n");
    if(ctx->thread_handle) {
        easy_thread_stop(ctx->thread_handle);
        ctx->thread_handle = nullptr;
    }
    erpc_server_release(ctx);
}

int erpcd_set_callback(void *handle, erpcd_callbacks_t cbs) {
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*)handle;
    ctx->cbs = cbs;
    return 0;
}

int erpcd_get_conn_count(void* handle) {
    CHECK_RET_RETURN(!handle, 0, "!handle");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*)handle;
    if (ctx->conn.connected == 1) {
        return 1;
    }
    return 0;
}

void* erpcd_get_conn_user_data_by_index(void* handle, int index) {
    CHECK_RET_RETURN(!handle, NULL, "!handle");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*)handle;
    if (ctx->conn.connected) {
        return ctx->conn.user_data;
    }
    return NULL;
}

int erpcd_send_cmd(void* handle, const char * cmd_type, uint8_t *data, uint32_t len) {
    CHECK_RET_RETURN(!handle, -1, "!handle");
    erpcd_ctx_t* ctx = (erpcd_ctx_t*)handle;
    CHECK_RET_RETURN(0 == ctx->conn.connected, -1, "0 == ctx->conn.connected");
    binary_t input = {
        .data = data,
        .dataLength = len
    };

    binary_t output = {0};
    dprt("call AvrcpCmd");
    ctx->server_proxy->AvrcpCmd(cmd_type, ctx->cseq_index, &input, &output);
    if(output.data) {
        HEX_CHAR_DUMP("AvrcpCmd response", output.data, output.dataLength);
        erpc_free(output.data);
    }

    ctx->cseq_index++;
    return 0;
}

#if defined(__cplusplus)
}
#endif
