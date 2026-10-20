#include "port.h"
#include "time_utils.h"

time_t port_time(time_t *tloc) {
    return time_utils_now_ms() / 1000;
}