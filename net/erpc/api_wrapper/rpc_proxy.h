#ifndef _RPC_PROXY_H_
#define _RPC_PROXY_H_

#include <stdio.h>
#include <unistd.h>

#include "erpc_client_setup.h"
#include <erpc_port.h>
#include "erpc_transport_setup.h"
#include "erpc_arbitrated_client_setup.h"
#include "erpc_arbitrated_client_manager.hpp"
#include "erpc_basic_codec.hpp"
#include "erpc_simple_server.hpp"
#include "erpc_tcp_transport.hpp"
#include "erpc_transport_arbitrator.hpp"
// #include "log.h"
#include "cmsis_pthread.h"

using namespace std;
using namespace erpc;

class MyMessageBufferFactory : public MessageBufferFactory
{
public:
    virtual MessageBuffer create()
    {
        uint8_t *buf = new uint8_t[1024];
        return MessageBuffer(buf, 1024);
    }

    virtual void dispose(MessageBuffer *buf)
    {
        erpc_assert(buf);
        if (*buf)
        {
            delete[] buf->get();
        }
    }
};

class RpcProxy {
public:
    RpcProxy(const char *ip, uint32_t port, bool isServer);
    virtual ~RpcProxy();
    virtual int32_t setup();
    virtual void teardown();
    virtual int set_client_error_handler(client_error_handler_t cb);
    virtual erpc_status_t get_server_error();
    virtual int is_connected();
    static void *server_thread(void *arg) ;

protected:
    TCPTransport mTransport;
    MyMessageBufferFactory mMsgFactory;
    BasicCodecFactory mBasicCodecFactory;
    ArbitratedClientManager *mClient;
    TransportArbitrator mArbitrator;
    SimpleServer mServer;
    cpthread_t thread_id;
    Crc16 mCrc; //using DEFAULT CRC factor
    Codec *codec;

private:
    static erpc_status_t server_run_error;
    static bool run_server;
};

#endif // _RPC_PROXY_H_