#ifndef _PORT_H_
#define _PORT_H_

#include <stdint.h>
#include "debug.h"

typedef long long int time_t;
#define time(tloc) port_time(tloc) 

time_t port_time(time_t *tloc);

#endif // _PORT_H_