#include "erpc_transport_setup.h"
#include "time_utils.h"
#include "func_map_env.h"
#include "erpc_debug.h"
#include <string.h>

#define ERPC_HOSTNAME "192.168.1.22"
#define ERPC_PORT 8811

int test_transport_svr(int argc, char* argv[]) {
    erpc_transport_t transport;
    transport = erpc_transport_tcp_init(ERPC_HOSTNAME, ERPC_PORT, true);
    dprt("start");
    char buffer[5];
    while(func_map_env_is_running()) {
        int has_message = erpc_transport_has_message(transport);
        if (has_message) {
            memset(buffer, 0, sizeof(buffer));
            int ret = erpc_transport_tcp_recv(transport, (uint8_t*)buffer, sizeof(buffer));
            if (ret == 0) {
                dprt("recv: %s", buffer);
            }
        }
        delay_ms(10); 
    }

    erpc_transport_tcp_close(transport);
    erpc_transport_tcp_deinit(transport);
    return 0;
}

int test_transport_cli(int argc, char* argv[]) {
    erpc_transport_t transport;
    transport = erpc_transport_tcp_init(ERPC_HOSTNAME, ERPC_PORT, false);
    dprt("start");
    while(func_map_env_is_running()) { 
        int ret = erpc_transport_tcp_send(transport, (uint8_t*)"hello", strlen("hello"));
        CHECK_RET_BREAK(ret != 0, "erpc_transport_tcp_send");
        delay_ms(1000);
    }

    erpc_transport_tcp_close(transport);
    erpc_transport_tcp_deinit(transport);

    return 0;
}