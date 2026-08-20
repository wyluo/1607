#include "bta_normal_internal.h"

#include "string.h"
#include "stdio.h"

bool bdaddrcmp(const bt_bdaddr_t *a, const bt_bdaddr_t *b)
{
    return 0 == memcmp(a->address, b->address, sizeof(bt_bdaddr_t));
}

struct _sstr_t _bdaddr2sstr(const bt_bdaddr_t *addr)
{
    struct _sstr_t sstr = {0};

    if (addr)
    {
        snprintf(sstr.data, SSTR_MAX, "%02x:%02x", addr->address[0], addr->address[5]);
    }
    else
    {
        snprintf(sstr.data, SSTR_MAX, "(nil)");
    }

    return sstr;
}

static bta_ui_state_changed_t g_ui_state_changed_hooks[BTA_UX_USER_MAX];

void bta_register_ui_state_changed_hook(bta_ux_user_t user, const bta_ui_state_changed_t *hooks)
{
    if (NULL == hooks)
    {
        return;
    }

    g_ui_state_changed_hooks[user] = *hooks;
}

void report_bt_subsys_state_changed(bta_subsys_state_t state)
{
    for (uint8_t index = 0; index < BTA_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].bt_subsys_state_changed;
        if (f)
        {
            f(state);
        }
    }
}

void report_pairing_mode_changed(bool enabled)
{
    for (uint8_t index = 0; index < BTA_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].pairing_mode_changed;
        if (f)
        {
            f(enabled);
        }
    }
}

void report_page_state_change(const bt_bdaddr_t *addr, bool page_started)
{
    for (uint8_t index = 0; index < BTA_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].page_state_changed;
        if (f)
        {
            f(addr, page_started);
        }
    }
}
