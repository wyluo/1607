#ifndef _ERABUD_RPC_IMPL_H_
#define _ERABUD_RPC_IMPL_H_

#include "WifiAudioRpc_Earbud_interface.hpp"

namespace erpcShim{

typedef int32_t (*api_callback_t)(
    void *user_data, const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output);

class EarbudRpc_server: public EarbudRpc_interface
{
public:
    EarbudRpc_server(api_callback_t cb, void *user_data):_cb(cb),_user_data(user_data) {

    }
    virtual ~EarbudRpc_server();
    int32_t StreamCmd(const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output);
private:
    api_callback_t _cb;
    void *_user_data;
};

}; // namespace erpcShim

#endif // _ERABUD_RPC_IMPL_H_