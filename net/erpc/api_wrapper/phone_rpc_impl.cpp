#include "phone_rpc_impl.h"
// #include <stdio.h>
// #include "log.h"

// implement all the server function in WifiAudioRpc_interface.hpp
namespace erpcShim
{

PhoneRpc_server::~PhoneRpc_server() {}

int32_t PhoneRpc_server::AvrcpCmd(const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output)
{
    // printf("receive AvrcpCmd: %s, %d\n", cmd_type, seq);
    if(this->_cb) {
        return this->_cb(this->_user_data, cmd_type, seq, input, output);
    }
    return 0;
}

} // erpcShim