#ifndef _WIFI_LINKINFO_H_
#define _WIFI_LINKINFO_H_

#if (NET_TX_HEAP_LIMIT > 0)
#define HEAP_INFO    "[HEAP INFO][free_size=%d tx_limit=%d rx_limit=%d]\n"
#endif

#if defined(__AP_MODE__) || defined(__P2P_MODE_SUPPORT__)
#define MAX_LINK_NUM        LINKINFO_STA_MAX
#define LINKINFO_STACK_SZIE (1024 * 8)
#else
#ifdef __STA_AUX_SUPPORT__
#define MAX_LINK_NUM        2
#else
#define MAX_LINK_NUM        1
#endif
#define LINKINFO_STACK_SZIE 5120
#endif

/* x < y means wifi reconnected, just use x */
#define SAFE_SUBTRACT(x, y) ((x >= y) ? (x - y) : x)

int print_wifi_linkinfo(void);
int kill_linkinfo_thread(void);

#endif /* _WIFI_LINKINFO_H_ */
