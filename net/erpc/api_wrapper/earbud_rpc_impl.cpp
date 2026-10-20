#include "earbud_rpc_impl.h"
// #include <stdio.h>
// #include "log.h"
// #include "defines.h"
// #include "message_helper.h"

namespace erpcShim {


EarbudRpc_server::~EarbudRpc_server() {};


int32_t EarbudRpc_server::StreamCmd(const char * cmd_type, int32_t seq, const binary_t * input, binary_t * output)
{
    // printf("receive StreamCmd: %s, %d\n", cmd_type, seq);
    if(this->_cb) {
        return this->_cb(this->_user_data, cmd_type, seq, input, output);
    }
    return 0;
}

};