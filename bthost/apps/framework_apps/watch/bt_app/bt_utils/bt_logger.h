
#ifndef LOG_TAG
#define LOG_TAG "[BT_APP]"
#endif

#define STRMAC "%02X:XX:XX:XX:%02X:%02X"
#define MAC2STR(a) a[0], a[4], a[5]

#define CONFIG_BLUETOOTH_GATTC_MAX_CONNECTIONS 2
#define CONFIG_BLUETOOTH_GATTS_MAX_CONNECTIONS 2

#define BTTOOL_PRINT_USE_SYSLOG 1

#if BTTOOL_PRINT_USE_SYSLOG
#define PRIx16 "02X"
#define PRIu32 "d"
#define PRIu16 "d"
#define PRIi32 "d"
#define PRIx32 "X"

/* use syslog */
#include "hal_trace.h"
#define LOG_D(fmt, args...) TRACE(3, LOG_TAG " " fmt "\n", ##args)
#define LOG_I(fmt, args...) TRACE(2, LOG_TAG " " fmt "\n", ##args)
#define LOG_W(fmt, args...) TRACE(1, LOG_TAG " " fmt "\n", ##args)
#define LOG_E(fmt, args...) TRACE(0, LOG_TAG " " fmt "\n", ##args)
#else
/* use printf */
// #define PRINT(fmt, args...) printf(LOG_TAG, LOG_TAG " " fmt "\n", ##args)
#define LOG_D(fmt, args...) printf(LOG_TAG ":" fmt "\n", ##args)
#define LOG_I(fmt, args...) printf(LOG_TAG ":" fmt "\n", ##args)
#define LOG_W(fmt, args...) printf(LOG_TAG ":" fmt "\n", ##args)
#define LOG_E(fmt, args...) printf(LOG_TAG ":" fmt "\n", ##args)
#endif


#define CBACK(cb, ...)                                                         \
  do {                                                                         \
    if (cb) {                                                                  \
      cb(__VA_ARGS__);                                                         \
    }                                                                          \
  } while (0)
