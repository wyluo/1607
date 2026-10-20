#ifndef _PHONE_RPC_SETUP_H_
#define _PHONE_RPC_SETUP_H_

// #include <pthread.h>
#include "cmsis_pthread.h"
#include "rpc_proxy.h"
#include "phone_rpc_impl.h"

#include "WifiAudioRpc_Phone_interface.hpp"
#include "WifiAudioRpc_Phone_server.hpp"
#include "WifiAudioRpc_Earbud_client.hpp"
// #include "log.h"

#include <stdio.h>

using namespace erpcShim;
class RpcPhoneProxy: public RpcProxy{
public:
    RpcPhoneProxy(const char *ip, uint32_t port):RpcProxy(ip, port, false),
        pCallerInterface(nullptr), pCallerService(nullptr), pCallerClient(nullptr)
    {
        printf("phone RPC handle created\n");
        // setup();
    }

    virtual ~RpcPhoneProxy() {
        if(pCallerService) {
            mServer.removeService(pCallerService);
            delete pCallerService;
        }
        if(pCallerInterface) {
            delete pCallerInterface;
        }
        if(pCallerClient) {
            delete pCallerClient;
        }
        printf("phone RPC handle destroyed\n");
    }

    virtual int32_t setup(api_callback_t api_callback, void *user_data) {
        int ret = RpcProxy::setup();
        if(0!=ret) {
            printf("setup fail\n");
            return -1;
        }

        // replace Your RPC service
        pCallerInterface = new PhoneRpc_server(api_callback, user_data);
        pCallerService = new PhoneRpc_service(pCallerInterface);
        mServer.addService(pCallerService);

        mClient->setServer(&mServer);
        erpc_client_t client = reinterpret_cast<erpc_client_t>(mClient);
        // replace Your RPC client
        pCallerClient = new EarbudRpc_client(reinterpret_cast<ClientManager *>(client));

        cpthread_attr_t attr = {0};
        attr.name = (char *)"rpc_thread";
        attr.detached = 0;
        attr.stacksize = 8*1024;
        if (cpthread_create(&thread_id, &attr, RpcProxy::server_thread, (void *)&mServer)) {
            printf("Failed to create thread\n");
        }

        mClient->setServerThreadId((Thread::thread_id_t)thread_id);

        return 0;
    }

    virtual void teardown() {
        RpcProxy::teardown();
        printf("waiting rpc thread to exit\n");
        cpthread_join(thread_id, NULL);
        printf("rpc thread is exited\n");
    }

    int32_t StreamCmd(const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output) {
        return pCallerClient->StreamCmd(cmd_type, seq, input, output);
    }

private:
    PhoneRpc_interface *pCallerInterface;
    PhoneRpc_service   *pCallerService;
    EarbudRpc_client   *pCallerClient;
};

#endif // _PHONE_RPC_SETUP_H_