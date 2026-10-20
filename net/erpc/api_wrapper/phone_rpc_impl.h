#ifndef _PHONE_RPC_IMPL_H_
#define _PHONE_RPC_IMPL_H_

#include "WifiAudioRpc_Phone_interface.hpp"

namespace erpcShim
{

typedef int32_t (*api_callback_t)(
    void *user_data, const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output);

// Abstract base class for PhoneRpc
class PhoneRpc_server: public PhoneRpc_interface
{
    public:
        PhoneRpc_server(api_callback_t cb, void *user_data):_cb(cb),_user_data(user_data) {

        }
        virtual ~PhoneRpc_server();

        int32_t AvrcpCmd(const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output);
    private:
        api_callback_t _cb;
        void *_user_data;
};
} // erpcShim

#endif // _PHONE_RPC_IMPL_H_