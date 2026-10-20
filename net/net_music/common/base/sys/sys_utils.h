#ifndef _SYS_UTILS_H_
#define _SYS_UTILS_H_

#include "net_system.h"

#ifdef __cplusplus
extern "C" {
#endif

enum NET_MUSIC_SYS_UTILS_FREQ_T {
    NM_SYS_FREQ_48,
    NM_SYS_FREQ_96,
    NM_SYS_FREQ_208,
    NM_SYS_FREQ_390,
    NM_SYS_FREQ_NET_HIGHEST,
    NM_SYS_FREQ_QTY
};

int sys_utils_freq_req(enum NET_MUSIC_SYS_UTILS_FREQ_T freq);
void sys_utils_reboot();
void sys_utils_shutdown();

#ifdef __cplusplus
}
#endif

#endif //_SYS_UTILS_H_
