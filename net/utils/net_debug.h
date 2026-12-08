#ifndef __NET_DEBUG_H
#define __NET_DEBUG_H

#include "hal_trace.h"
#include "net_misc.h"
#include <string.h>

#define __INCLUDE_NUTTX_NET_NET_H

enum {
    DUMP_PREFIX_NONE,
    DUMP_PREFIX_ADDRESS,
    DUMP_PREFIX_OFFSET
};

#ifdef __WIFI_METRICS_LOG__
#define WIFI_METRICS_PREFIX     "[METRICS]"
#else
#define WIFI_METRICS_PREFIX     ""
#endif

#define LOG_NET(str, ...)       TRACE(TR_MOD(NET), str, ##__VA_ARGS__)
#define LOG_NET_M(str, ...)     TRACE(TR_MOD(NET), WIFI_METRICS_PREFIX str, ##__VA_ARGS__)

//TODO: remove later
#define wlan_debug(fmt, ...)    TRACE(0, fmt, ##__VA_ARGS__)

#define KERN_ALERT		0
#define KERN_CRIT		1
#define KERN_ERR		2
#define KERN_WARN		3
#define KERN_INFO		4
#define KERN_DEBUG		5
#define KERN_LOUD		6

extern int g_wifi_log_level;
//#define printk TRACE
#define printk(level, str, ...)                  \
({                                               \
    if ((level) <= g_wifi_log_level)             \
        TRACE(TR_MOD(WIFI), str, ##__VA_ARGS__); \
})
#define printk_m(level, str, ...)                                    \
({                                                                   \
    if ((level) <= g_wifi_log_level)                                 \
        TRACE(TR_MOD(WIFI), WIFI_METRICS_PREFIX str, ##__VA_ARGS__); \
})


#define WARN_ON(condition)                  \
({                                          \
    int __ret_warn_on = !!(condition);      \
    if (unlikely(__ret_warn_on))            \
        TR_WARN(0, "WARN_ON:%s %d\n", __func__, __LINE__); \
    unlikely(__ret_warn_on);                \
})

#ifndef WARN
#define WARN(condition, format...)          \
({                                          \
    int __ret_warn_on = !!(condition);      \
    if (unlikely(__ret_warn_on))            \
        TR_WARN(0, format);                 \
    unlikely(__ret_warn_on);                \
})
#endif

#ifndef WARN_ON_ONCE
#define WARN_ON_ONCE(condition)             \
({                                          \
    static bool  __warned;                  \
    int __ret_warn_once = !!(condition);    \
                                            \
    if (unlikely(__ret_warn_once))          \
        if (WARN_ON(!__warned))             \
            __warned = true;                \
    unlikely(__ret_warn_once);              \
})
#endif

#ifndef WARN_ONCE
#define WARN_ONCE(condition, format...)     \
({                                          \
    static int __warned;                    \
    int __ret_warn_once = !!(condition);    \
                                            \
    if (unlikely(__ret_warn_once))          \
        if (WARN(!__warned, format))        \
            __warned = 1;                   \
    unlikely(__ret_warn_once);              \
})
#endif

#define BUILD_BUG_ON(condition)

#define BUG_ON(cond)  ASSERT(!(cond), "ASSERT:%s line:%d", __func__, __LINE__)

#define BUG() BUG_ON(1)

#define NET_ASSERT(cond, ...)  ASSERT(cond, "NET ASSERT:%s %d", __func__, __LINE__)

#ifndef MAC2STR
#define MAC2STR(a) ((uint8_t *)(a))[0], ((uint8_t *)(a))[1], ((uint8_t *)(a))[2], ((uint8_t *)(a))[3], ((uint8_t *)(a))[4], ((uint8_t *)(a))[5]
#define MACSTR     "%02x:%02x:%02x:%02x:%02x:%02x"
#endif

//#define SENSITIVE_LOG_HIDE

#ifdef SENSITIVE_LOG_HIDE
#define TR_MAC2STR(a) ((uint8_t *)(a))[0], ((uint8_t *)(a))[1], ((uint8_t *)(a))[2], ((uint8_t *)(a))[3]
#define TR_MACSTR     "%02x:%02x:%02x:%02x:*:*"
#define TR_PASSWD(k)  "***"
static inline const char *TR_SSID(const uint8_t *k, uint8_t len)
{
    static char sec_ssid_buf[6] = {0};
    if (len > 4) {
        sec_ssid_buf[0] = *k;
        sec_ssid_buf[1] = *(k + 1);
        sec_ssid_buf[2] = '*';
        sec_ssid_buf[3] = '*';
        sec_ssid_buf[4] = *(k + len - 1);
        sec_ssid_buf[5] = '\0';
        return sec_ssid_buf;
    }
    return k;
}

static inline const char *TR_IPV4(uint32_t addr)
{
    static char addr_str[16];
    int n = 0, len = 0;

    for (; n < 3; n++) {
        uint8_t temp = ((uint8_t *)(&addr))[n];
        char num_str[3] = {0};
        uint8_t num_len = 0;

        do {
            uint8_t rem = temp % (uint8_t)10;
            temp /= (uint8_t)10;
            num_str[num_len++] = '0' + rem;
        } while (temp != 0);

        while (num_len--) {
            addr_str[len++] = num_str[num_len];
        }

        addr_str[len++] = '.';
    }

    addr_str[len++] = 'x';
    addr_str[len++] = '\0';

    return addr_str;
}

static inline const char *TR_IPV6(const uint8_t *addr)
{
    static char addr_str[25];

    snprintf(addr_str, sizeof(addr_str), "%x:%x:%x:x:x:x:x:x",
             (addr[0] << 8) | addr[1], (addr[2] << 8) | addr[3],
             (addr[4] << 8) | addr[5]);

    return addr_str;
}

#else /* !SENSITIVE_LOG_HIDE */

#define TR_MAC2STR(a)  MAC2STR(a)
#define TR_MACSTR      MACSTR
#define TR_PASSWD(k)   k

static inline const char *TR_SSID(const uint8_t *k, uint8_t len)
{
    static char ssid_buf[SSID_MAX_LEN + 1] = {0};
    len = (len > SSID_MAX_LEN) ? SSID_MAX_LEN : len;
    memcpy(ssid_buf, k, len);
    ssid_buf[len] = '\0';
    return ssid_buf;
}

static inline const char *TR_IPV4(uint32_t addr)
{
    static char addr_str[16];
    int n = 0, len = 0;

    for (; n < 4; n++) {
        uint8_t temp = ((uint8_t *)(&addr))[n];
        char num_str[4] = {0};
        uint8_t num_len = 0;

        do {
            uint8_t rem = temp % (uint8_t)10;
            temp /= (uint8_t)10;
            num_str[num_len++] = '0' + rem;
        } while (temp != 0);

        while (num_len--) {
            addr_str[len++] = num_str[num_len];
        }
        if (n != 3) {
            addr_str[len++] = '.';
        }
    }

    addr_str[len++] = '\0';

    return addr_str;
}

static inline const char *TR_IPV6(const uint8_t *addr)
{
    static char addr_str[40];

    snprintf(addr_str, sizeof(addr_str), "%x:%x:%x:%x:%x:%x:%x:%x",
             (addr[0] << 8) | addr[1], (addr[2] << 8) | addr[3],
             (addr[4] << 8) | addr[5], (addr[6] << 8) | addr[7],
             (addr[8] << 8) | addr[9], (addr[10] << 8) | addr[11],
             (addr[12] << 8) | addr[13], (addr[14] << 8) | addr[15]);

    return addr_str;
}

#endif /* SENSITIVE_LOG_HIDE */

//TODO: remove later
#define ENTER()
#define LEAVE()

extern void print_hex_dump_bytes(const char *prefix_str, int prefix_type,
                                 const void *buf, size_t len);
extern void print_hex_dump_bytes_imm(const char *prefix_str, int prefix_type,
                                     const void *buf, size_t len);

//TODO: remove later
extern int printf(const char *fmt, ...);

int net_set_drv_log_level(int log_level);

const char *net_build_commit(void);

const char *net_build_time(void);

#endif /* __NET_DEBUG_H */
