#include "adapter_service.h"
#include "dip_api.h"
#include "btapp.h"
#include "app_bt.h"
#include "app_dip.h"
#include "bts_dip_api.h"
#include "bthost_logger.h"

#include "bluetooth_bt_api.h"


static bts_dip_callbacks_t *dip_cbs[BTS_DIP_CB_USER_MAX];

#define DIP_CBACK(P_CBACK, ...)                             \
    do                                                      \
    {                                                       \
        for (uint8_t i = 0; i < BTS_DIP_CB_USER_MAX; i++)   \
        {                                                   \
            if (dip_cbs[i] && dip_cbs[i]->P_CBACK)          \
            {                                               \
                dip_cbs[i]->P_CBACK(__VA_ARGS__);           \
            }                                               \
        }                                                   \
    } while(0)

static int dip_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);
#ifdef BT_DIP_SUPPORT
    switch (event)
    {
        case BT_EVENT_DIP_START:
        {  
            bt_dip_queried_state_t *res = param.dip.res;
            DIP_CBACK(query_state_cb, address, BTS_DIP_QUERY_STATE_STARTED, res->error_code);
        } break;
        case BT_EVENT_DIP_QUIRED_SUCCESS:
        {
            bt_dip_queried_state_t *res = param.dip.res;
            DIP_CBACK(query_state_cb, address, BTS_DIP_QUERY_STATE_SUCCEED, res->error_code);
        } break;
        case BT_EVENT_DIP_QUIRED_FAIL:
        {
            bt_dip_queried_state_t *res = param.dip.res;
            DIP_CBACK(query_state_cb, address, BTS_DIP_QUERY_STATE_FAILED, res->error_code);
        } break;
        default:
        {
            DEBUG_WARNING(0, "%s unknow event=%d", __func__, event);
        } break;
    }
#endif
    return 0;
}

void bts_dip_register_callbacks(BTS_DIP_CALLBACK_USER_E user, bts_dip_callbacks_t *callbacks)
{
    static bool dip_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BTS_DIP_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    dip_cbs[user] = callbacks;

    if (dip_init == false)
    {
        bt_add_event_callback(dip_event_callback, BT_EVENT_MASK_DIP_GROUP);
        dip_init = true;
    }
}

void bts_dip_deregister_callbacks(BTS_DIP_CALLBACK_USER_E user)
{
    if (user >= BTS_DIP_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    dip_cbs[user] = NULL;
}

void bts_dip_init(const bt_dip_pnp_info_t *info)
{
    if (info == NULL)
    {
        DEBUG_WARNING(0, "%s invalid info!", __func__);
        return;
    }

    app_dip_init(info);
}

bts_status_t bts_dip_start_query_pnp_info(const bt_bdaddr_t *address)
{
#ifdef BT_DIP_SUPPORT
    app_dip_query_remote_info(address);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_dip_get_pnp_info(const bt_bdaddr_t *address, bt_dip_pnp_info_t *info)
{
#ifdef BT_DIP_SUPPORT
    if (info == NULL)
    {
        return BTS_ST_INVALID_PARAMS;
    }

    dip_pnp_info_t *dip_info = btif_dip_get_device_info(address);
    if (dip_info == NULL)
    {
        return BTS_ST_FAILED;
    }

    info->spec_id = dip_info->spec_id;
    info->vend_id = dip_info->vend_id;
    info->prod_id = dip_info->prod_id;
    info->prod_ver = dip_info->prod_ver;
    info->prim_rec = dip_info->prim_rec;
    info->vend_id_source = dip_info->vend_id_source;
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bool bts_dip_check_is_ios_device(const bt_bdaddr_t *address)
{
    return app_bt_check_is_ios_device(address);
}

bool bts_dip_check_is_ios_device_by_vend_id(uint16_t vend_id, uint16_t vend_id_source)
{
#ifdef BT_DIP_SUPPORT
    return btif_dip_check_is_ios_by_vend_id(vend_id_source, vend_id);
#else
    return false;
#endif
}

void bts_register_dip_info_queried_callback(bt_dip_info_queried_callback func)
{
#ifdef BT_DIP_SUPPORT
    app_dip_register_dip_info_queried_callback((app_dip_info_queried_callback_func_t)func);
#endif
}
