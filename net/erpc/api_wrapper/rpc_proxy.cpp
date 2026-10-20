#include "rpc_proxy.h"

// implement all the server function in rpc_proxy.h

erpc_status_t RpcProxy::server_run_error = kErpcStatus_Success;
bool RpcProxy::run_server = true;

RpcProxy::RpcProxy(const char *ip, uint32_t port, bool isServer):
    mTransport(ip, port, isServer), mClient(nullptr), codec(nullptr)
{
    mClient = new ArbitratedClientManager();
    printf("RpcProxy constructor\n");
}

RpcProxy::~RpcProxy() {
    if(mClient) { delete mClient; mClient = nullptr; }
    printf("RpcProxy destructor\n");
}

int32_t RpcProxy::setup() {
    printf("RpcProxy setup\n");
    erpc_status_t err;
    int retryCount = 100;
    while (retryCount--) {
        err = mTransport.open();
        if (err)
        {
            printf("tcp connection establish failed, retry\n");
            usleep(10 * 1000); // sleep 10ms
        } else {
            break;
        }
    }
    if (err) {
        printf("mTransport.open failed\n");
        return -1;
    }
    printf("tcp connection established\n");
    mArbitrator.setSharedTransport(&mTransport);
    codec = mBasicCodecFactory.create();
    mArbitrator.setCodec(codec);

    if(!mClient) {
        printf("mClient is null\n");
        return -1;
    }
    mClient->setArbitrator(&mArbitrator);
    mClient->setCodecFactory(&mBasicCodecFactory);
    mClient->setMessageBufferFactory(&mMsgFactory);

    mArbitrator.setCrc16(&mCrc);

    mServer.setTransport(&mArbitrator);
    mServer.setCodecFactory(&mBasicCodecFactory);
    mServer.setMessageBufferFactory(&mMsgFactory);

    run_server = true;

    return 0;
}

void RpcProxy::teardown() {
    run_server = false;
    mServer.stop();
    if(codec) { mBasicCodecFactory.dispose(codec); }
    mTransport.close();
}

int RpcProxy::set_client_error_handler(client_error_handler_t cb) {
    if(!mClient) {
        printf("error: setup firstly\n");
        return -1;
    }
    mClient->setErrorHandler(cb);
    return 0;
}

erpc_status_t RpcProxy::get_server_error() {
    return server_run_error;
}

int RpcProxy::is_connected() {
    return mTransport.hasConnected();
}

void *RpcProxy::server_thread(void *arg) {
    SimpleServer *server = (SimpleServer*)arg;
    if(!server) {
        printf("invalid server instance\n");
        return NULL;
    }

    while(server != NULL && run_server) {
        server_run_error = server->poll();
        // printf("server_thread end, err:%d\n", server_run_error);
    }
    printf("rpc thread is going to exit!\n");
    return NULL;
}
