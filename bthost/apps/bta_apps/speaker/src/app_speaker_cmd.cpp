#include "app_speaker_cmd.h"
#include "app_speaker.h"

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "hal_trace.h"
#include "app_trace_rx.h"

#include "bta_normal_ux_api.h"

typedef struct
{
    const char* string;
    void (*cmd_function)(const char* p, uint32_t p_len);
} cmd_table_item_t;

static bool str2bdaddr(const char* p, uint32_t len, struct bdaddr_t *out_addr)
{
    int bytes[BT_BD_ADDR_LEN] = {0};

    if (len < 17)
    {
        TRACE(0, "speaker: %s unexpected len %d", p ? p : "NULL", len);
        return false;
    }

    if (BT_BD_ADDR_LEN != sscanf(p, "%x:%x:%x:%x:%x:%x", bytes + 0, bytes + 1, bytes + 2, bytes + 3, bytes + 4, bytes + 5))
    {
        TRACE(0, "speaker: %s parse fail", p);
        return false;
    }

    bt_bdaddr_t addr =
    {{
        (uint8_t)(bytes[0] & 0xff),
        (uint8_t)(bytes[1] & 0xff),
        (uint8_t)(bytes[2] & 0xff),
        (uint8_t)(bytes[3] & 0xff),
        (uint8_t)(bytes[4] & 0xff),
        (uint8_t)(bytes[5] & 0xff),
    }};

    *out_addr = addr;

    return true;
}

static void cmd_open(const char* p, uint32_t p_len)
{
    app_bta_box_event_entry(APP_SPEAKER_OPEN);
}

static void cmd_close(const char* p, uint32_t p_len)
{
    app_bta_box_event_entry(APP_SPEAKER_CLOSE);
}

static void cmd_enter_pairing(const char* p, uint32_t p_len)
{
    bta_enable_pairing_mode(true);
}

static void cmd_exit_pairing(const char* p, uint32_t p_len)
{
    bta_enable_pairing_mode(false);
}

static void cmd_enable_multipoint(const char* p, uint32_t p_len)
{
    bta_set_device_num_max(2, NULL, 0);
}

static void cmd_disable_multipoint(const char* p, uint32_t p_len)
{
    bt_bdaddr_t addr = {};

    if (str2bdaddr(p, p_len, &addr))
    {
        bta_set_device_num_max(1, &addr, 1);
    }
    else
    {
        bta_set_device_num_max(1, NULL, 0);
    }
}

static void cmd_connect_bt_device(const char* p, uint32_t p_len)
{
    bt_bdaddr_t addr = {};

    if (str2bdaddr(p, p_len, &addr))
    {
        bta_connect_bt_device(&addr, 4, 0);
    }
}

static void cmd_connect_lea_device(const char* p, uint32_t p_len)
{
    bt_bdaddr_t addr = {};

    if (str2bdaddr(p, p_len, &addr))
    {
        bta_connect_lea_device(&addr, 8000);
    }
}

static void cmd_remove_bt_device(const char* p, uint32_t p_len)
{
    bt_bdaddr_t addr = {};

    if (str2bdaddr(p, p_len, &addr))
    {
        bta_remove_bt_device(&addr);
    }
}

static void cmd_remove_lea_device(const char* p, uint32_t p_len)
{
    bt_bdaddr_t addr = {};

    if (str2bdaddr(p, p_len, &addr))
    {
        bta_remove_lea_device(&addr);
    }
}

static void cmd_remove_bond(const char* p, uint32_t p_len)
{
    bt_bdaddr_t addr = {};

    if (str2bdaddr(p, p_len, &addr))
    {
        bta_remove_bond(&addr);
    }
}

static void cmd_enable_lea_advertiser(const char* p, uint32_t p_len)
{
    bool enable = atoi(p);
    bta_ux_enable_lea_advertiser(enable);
}

static void cmd_enable_br_edr_supported(const char* p, uint32_t p_len)
{
    bool enable = atoi(p);
    bta_ux_enable_br_edr_supported(enable);
}

static void cmd_block_page_when_streaming(const char* p, uint32_t p_len)
{
    bool block = atoi(p);
    bta_block_page_when_streaming(block);
}

static const cmd_table_item_t cmd_table[] =
{
    { "open", cmd_open },
    { "close", cmd_close },
    { "enter_pairing", cmd_enter_pairing },
    { "exit_pairing", cmd_exit_pairing },
    { "enable_multipoint", cmd_enable_multipoint },
    { "disable_multipoint", cmd_disable_multipoint },
    { "connect_bt", cmd_connect_bt_device },
    { "connect_lea", cmd_connect_lea_device },
    { "remove_bt", cmd_remove_bt_device },
    { "remove_lea", cmd_remove_lea_device },
    { "remove_bond", cmd_remove_bond },
    { "enable_lea_advertiser", cmd_enable_lea_advertiser },
    { "enable_br_edr_supported", cmd_enable_br_edr_supported },
    { "block_page_when_streaming", cmd_block_page_when_streaming },
};

static unsigned int cmd_callback(unsigned char *buf, unsigned int len)
{
    TRACE(0, "speaker: %s", buf);

    constexpr uint8_t ITEM_NUM = sizeof(cmd_table) / sizeof(cmd_table_item_t);
    int index = 0;

    for (; index < ITEM_NUM; ++index)
    {
        if ((strncmp((char*)buf, cmd_table[index].string, strlen(cmd_table[index].string)) == 0) ||
             strstr(cmd_table[index].string, (char*)buf))
        {
            unsigned int p_len = 0;
            char *p = strstr((char*)buf, "|");
            if(p != NULL)
            {
                ++p;
                p_len = len - (p - (char *)buf);
            }

            cmd_table[index].cmd_function(p, p_len);
            break;
        }
    }

    if (ITEM_NUM == index)
    {
        TRACE(0, "speaker: %s not found", __func__);
    }

    return 0;
}

void app_speaker_cmd_init()
{
    app_trace_rx_register("speaker", cmd_callback);
}
