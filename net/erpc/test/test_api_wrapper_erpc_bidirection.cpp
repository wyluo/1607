#include "phone_rpc_setup.h"
#include "earbud_rpc_setup.h"
#include <unistd.h>
#include <signal.h>
#include <stdlib.h>
#include "erpc_debug.h"

#if defined(__cplusplus)
extern "C"
{
#endif

using namespace erpcShim;
#define ERPC_HOSTNAME "localhost"
#define ERPC_PORT 8811

static int32_t api_callback(void *user_data, const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output) {
    printf("receive AvrcpCmd: %s, %d\n", cmd_type, seq);
    if(output) {
        const char *resp_msg = "OK";
        output->data = (uint8_t *)strdup(resp_msg); // Must allocate space on the heap for output->data
        output->dataLength = strlen(resp_msg);
    }
    return 0;
}

static void client_err_callback(erpc_status_t err, uint32_t functionID) {
    if(err != kErpcStatus_Success) { eprt("%d", err); }
}

int test_api_client_dual(int argc, char* argv[]) {
    RpcPhoneProxy *client_proxy = NULL;

    do {
        client_proxy = new RpcPhoneProxy(ERPC_HOSTNAME, ERPC_PORT);
        CHECK_RET_BREAK(!client_proxy, "!client_proxy");
        int32_t ret = client_proxy->setup(api_callback, NULL);
        CHECK_RET_BREAK(ret<0, "client_proxy->setup");
        client_proxy->set_client_error_handler(client_err_callback);

        uint32_t seq = 0;
        const char *msg = "http://172.0.0.1/test.wav";
        binary_t input = {(uint8_t*)msg, strlen(msg)};
        binary_t output = {0};
        int count = 10;
        do {
            client_proxy->StreamCmd("PLAY", ++seq, &input, &output);
            if(output.data) {
                HEX_CHAR_DUMP("AvrcpCmd response", output.data, output.dataLength);
                erpc_free(output.data);
            }
            usleep(1000*1000);
        } while(--count);

    } while(0);

    if(client_proxy) {
        client_proxy->teardown();
        delete client_proxy;
    }
    return 0;
}

int test_api_server_dual(int argc, char* argv[]) {
    RpcEarbudProxy *server_proxy = NULL;

    do {
        server_proxy = new RpcEarbudProxy(ERPC_HOSTNAME, ERPC_PORT);
        CHECK_RET_BREAK(!server_proxy, "!server_proxy");
        int32_t ret = server_proxy->setup(api_callback, NULL);
        CHECK_RET_BREAK(ret<0, "server_proxy->setup");
        server_proxy->set_client_error_handler(client_err_callback);

        uint32_t seq = 0;
        const char *msg = "10";
        binary_t input = {(uint8_t*)msg, strlen(msg)};
        binary_t output = {0};
        int count = 10;
        do {
            server_proxy->AvrcpCmd("VOL_UP", ++seq, &input, &output);
            if(output.data) {
                HEX_CHAR_DUMP("AvrcpCmd response", output.data, output.dataLength);
                erpc_free(output.data);
            }
            usleep(1000*1000);
        } while(--count);

    } while(0);

    if(server_proxy) {
        server_proxy->teardown();
        delete server_proxy;
    }

    return 0;
}

#if defined(__cplusplus)
}
#endif
