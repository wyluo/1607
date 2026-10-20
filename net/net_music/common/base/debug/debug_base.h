#ifndef _NM_COMMON_BASE_DEBUG_BASE_H_
#define _NM_COMMON_BASE_DEBUG_BASE_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include <stdio.h>
#include <string.h>

#ifndef COLOR_LOG_ENABLE
#define COLOR_LOG_ENABLE

// #define SHOWTIME
#define COLOR_LOG

#ifdef COLOR_LOG
#define ESC_START    "\033[1;"
#define ESC_END      "\033[0m"
#define COLOR_FATAL  "31;40;5m"
#define COLOR_ALERT  "31;40;1m"
#define COLOR_CRIT   "31;40;1m"
#define COLOR_ERROR  "35;40;1m"
#define COLOR_WARN   "33;40;1m"
#define COLOR_NOTICE "34;40;1m"
#define COLOR_INFO   "32;40;1m"
#define COLOR_DEBUG  "36;40;1m"
#define COLOR_TRACE  "37;40;1m"
#define CD           ESC_START COLOR_DEBUG
#define CI           ESC_START COLOR_INFO
#define CW           ESC_START COLOR_WARN
#define CE           ESC_START COLOR_ERROR
#define CF           ESC_START COLOR_FATAL
#define CEND         ESC_END
#else
#define CD
#define CI
#define CW
#define CE
#define CF
#define CEND
#endif

typedef enum {
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_OFF,
} LOG_LEVEL_E;

int debug_base_set_allow_log_level(LOG_LEVEL_E level);
LOG_LEVEL_E debug_base_get_allow_log_level();

#ifdef RTOS
#include "hal_trace.h"
#define LOG(level, fmt, args...)                         \
    do {                                                 \
        if (level >= debug_base_get_allow_log_level()) { \
            TRACE(0, fmt, ##args);                       \
        }                                                \
    } while (0)
#define PRE_FMT  "BASE|%5d-%s|"
#define POST_FMT ""
#else
#define LOG(level, fmt, args...)                         \
    do {                                                 \
        if (level >= debug_base_get_allow_log_level()) { \
            printf(fmt, ##args);                         \
        }                                                \
    } while (0)
#define PRE_FMT  "BASE|%5d-%s|"
#define POST_FMT "\n"
#endif

#define PRE_CONTENT __LINE__, __func__
#define FILENAME(x) (strrchr(x, '/') ? strrchr(x, '/') + 1 : x)

#define timeprt(level, color, fmt, args...)                                                                                      \
    do {                                                                                                                         \
        struct timeval _now;                                                                                                     \
        gettimeofday(&_now, NULL);                                                                                               \
        LOG(level, "%ld:%03ld" color PRE_FMT fmt CEND POST_FMT, _now.tv_sec % 100000, _now.tv_usec / 1000, PRE_CONTENT, ##args); \
    } while (0)

#define timefprt(level, color, fmt, args...)                                                            \
    do {                                                                                                \
        struct timeval _now;                                                                            \
        gettimeofday(&_now, NULL);                                                                      \
        LOG(level, "%ld:%03ld" color "%5d-%s-%s|" fmt CEND POST_FMT,                                    \
            _now.tv_sec % 100000, _now.tv_usec / 1000, __LINE__, FILENAME(__FILE__), __func__, ##args); \
    } while (0)

#define prt(level, color, fmt, args...)  LOG(level, color PRE_FMT fmt CEND POST_FMT, PRE_CONTENT, ##args)
#define fprt(level, color, fmt, args...) LOG(level, color "%5d-%s-%s|" fmt CEND POST_FMT, __LINE__, FILENAME(__FILE__), __func__, ##args)

#define dfprt(fmt, args...) fprt(LOG_LEVEL_DEBUG, CD, fmt, ##args);
#define dprt(fmt, args...)  prt(LOG_LEVEL_DEBUG, CD, fmt, ##args);
#define iprt(fmt, args...)  prt(LOG_LEVEL_INFO, CI, fmt, ##args);
#define wprt(fmt, args...)  prt(LOG_LEVEL_WARN, CW, fmt, ##args);
#define eprt(fmt, args...)  prt(LOG_LEVEL_ERROR, CE, "Err:" fmt, ##args);
#define rprt(fmt, args...)  prt(log_level_relay, CI, fmt, ##args);
#define erprt(fmt, args...) prt(log_level_relay, CE, fmt, ##args);

#ifndef HEX_DUMP
#define HEX_DUMP(t, s, l)                      \
    do {                                       \
        printf("%s", t);                       \
        for (unsigned int n = 0; n < l; ++n) { \
            if ((n % 16) == 0) {               \
                printf("\n%04x", n);           \
            }                                  \
            printf(" %02x", *(s + n));         \
        }                                      \
        printf("\n");                          \
    } while (0);
#endif

#ifndef HEX_CHAR_DUMP
#define HEX_CHAR_DUMP(tag, ptr, len)                                                      \
    do {                                                                                  \
        printf("%s\n", tag);                                                              \
        uint8_t* c = ptr;                                                                 \
        unsigned int remain = len;                                                        \
        unsigned i;                                                                       \
        while (remain > 0) {                                                              \
            for (i = 0; i < 16; i++) {                                                    \
                if (i < remain) {                                                         \
                    printf("%02x ", c[i]);                                                \
                } else {                                                                  \
                    printf("   ");                                                        \
                }                                                                         \
            }                                                                             \
            for (i = 0; i < 16; i++) {                                                    \
                if (i < remain) {                                                         \
                    printf("%c", ((unsigned int)(c[i] - ' ') < 127u - ' ') ? c[i] : '.'); \
                } else {                                                                  \
                    printf(" ");                                                          \
                }                                                                         \
            }                                                                             \
            printf("\n");                                                                 \
            if (remain <= 16) {                                                           \
                break;                                                                    \
            }                                                                             \
            remain -= 16;                                                                 \
            c += 16;                                                                      \
        }                                                                                 \
    } while (0);
#endif

#ifndef prt_long_str
#define prt_long_str(s, l)       \
    do {                         \
        int n = 0;               \
        for (; n < l; ++n) {     \
            if ((n % 70) == 0) { \
                printf("\n");    \
            }                    \
            printf("%c", s[n]);  \
        }                        \
        printf("\n");            \
    } while (0);
#endif

#ifndef prt_ls
#define prt_ls(t, s, l)                                \
    do {                                               \
        int n = 0;                                     \
        int last_n = 0;                                \
        printf("%s", t);                               \
        for (; n < l; ++n) {                           \
            if (s[n] == '\n') {                        \
                last_n = n;                            \
            }                                          \
            if ((n % 70) == 0 && (n - last_n >= 70)) { \
                printf("\n");                          \
            }                                          \
            printf("%c", s[n]);                        \
        }                                              \
        printf("\n");                                  \
    } while (0);
#endif

#ifndef CHECK_RET_BREAK
#define CHECK_RET_BREAK(cond, fmt, args...)        if (cond) { eprt(fmt, ##args); break; }
#define CHECK_RET_BREAK_I(cond, fmt, args...)      if (cond) { iprt(fmt, ##args); break; }
#define CHECK_RET_RETURN(cond, ret, fmt, args...)  if (cond) { eprt(fmt, ##args); return ret; }
#define CHECK_RET_RETURN_NULL(cond, fmt, args...)  if (cond) { eprt(fmt, ##args); return; }
#define CHECK_RET_LABEL(cond, label, fmt, args...) if (cond) { eprt(fmt, ##args); goto label; }
#endif

#endif

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif  //_NM_COMMON_BASE_DEBUG_BASE_H_
