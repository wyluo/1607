#ifndef __SCANNER_H__
#define __SCANNER_H__
#include <bt.h>

#ifdef __cplusplus
extern "C" {
#endif
bool scanner_init(bt_instance_t* inst);

void scanner_filter_name(const char* name);

#ifdef __cplusplus
    }
#endif

#endif //__SCANNER_H__;