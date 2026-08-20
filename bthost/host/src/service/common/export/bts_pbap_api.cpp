#include "adapter_service.h"
#include "app_pbap.h"
#include "bts_pbap_api.h"
#include "bthost_logger.h"


static bt_pbap_callbacks_t* pbap_callbacks[BT_PBAP_CB_USER_MAX];

#define PBAP_CBACK(P_CBACK, ...)                              \
    do                                                          \
    {                                                           \
        for (uint8_t i = 0; i < BT_PBAP_CB_USER_MAX; i++)    \
        {                                                       \
            if (pbap_callbacks[i] && pbap_callbacks[i]->P_CBACK)    \
            {                                                   \
                pbap_callbacks[i]->P_CBACK(__VA_ARGS__);          \
            }                                                   \
        }                                                       \
    } while(0)

static int pbap_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);
#ifdef BT_PBAP_SUPPORT
    switch (event)
    {
        case BT_EVENT_PBAP_OBEX_OPENED:
            {
                bt_pbap_report_param_t report_param = {0,};
                PBAP_CBACK(connection_state_cb, address, BT_PBAP_CONN_STATE_OBEX_CONNECTED, &report_param);
            } break;
        case BT_EVENT_PBAP_OPENED:
            {
                bt_pbap_report_param_t report_param = {0,};
                PBAP_CBACK(connection_state_cb, address, BT_PBAP_CONN_STATE_CONNECTED, &report_param);
            } break;
        case BT_EVENT_PBAP_CLOSED:
            {
                bt_pbap_report_param_t report_param = {0,};
                report_param.error_code = param.pbap.com_params->error_code;
                PBAP_CBACK(connection_state_cb, address, BT_PBAP_CONN_STATE_DISCONNECTED, &report_param);
            } break;
        case BT_EVENT_PBAP_PHONEBOOK_SIZE_RSP:
            {
                bt_pbap_report_param_t report_param = {0,};
                report_param.error_code = param.pbap.com_params->error_code;
                report_param.phonebook_size = param.pbap.com_params->phonebook_size;
                PBAP_CBACK(search_result_cb, address, BT_PBAP_PHONEBOOK_SIZE_RSP, &report_param);
            } break;
        case BT_EVENT_PBAP_LIST_ITEM_RSP:
            {
                bt_pbap_report_param_t report_param = {0,};
                report_param.list_rsp_item = (bt_pbap_vcard_listing_item_t*)param.pbap.list_params->listing_item;
                PBAP_CBACK(search_result_cb, address, BT_PBAP_LIST_STATE_ITEM_RSP, &report_param);
            } break;
        case BT_EVENT_PBAP_PULL_ITEM_RSP:
            {
                bt_pbap_report_param_t report_param = {0,};
                report_param.pull_rsp_item = (bt_pbap_vcard_pulling_item_t*)param.pbap.pull_params->entry_item;
                PBAP_CBACK(search_result_cb, address, BT_PBAP_PULL_STATE_ENTRY_RSP, &report_param);
            } break;
        case BT_EVENT_PBAP_LISTING_DONE:
            {
                bt_pbap_report_param_t report_param = {0,};
                PBAP_CBACK(search_result_cb, address, BT_PBAP_LIST_STATE_DONE, &report_param);
            } break;
        case BT_EVENT_PBAP_PULLING_DONE:
            {
                bt_pbap_report_param_t report_param = {0,};
                PBAP_CBACK(search_result_cb, address, BT_PBAP_PULL_STATE_DONE, &report_param);
            }break;
        case BT_EVENT_PBAP_PULLING_FINISHED:
            {
                bt_pbap_report_param_t report_param = {0,};
                PBAP_CBACK(search_result_cb, address, BT_PBAP_PULL_STATE_FINISHED, &report_param);
            } break;
        default:
            break;
    }
#endif
    return 0;
}

void bts_pbap_register_callbacks(bt_pbap_callback_user_t user, bt_pbap_callbacks_t *callbacks)
{
    static bool pbap_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_PBAP_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    pbap_callbacks[user] = callbacks;

    if (pbap_init == false)
    {
        bt_add_event_callback(pbap_event_callback, BT_EVENT_MASK_PBAP_GROUP);
        pbap_init = true;
    }
}

void bts_pbap_deregister_callbacks(bt_pbap_callback_user_t user)
{
    if (user >= BT_PBAP_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    pbap_callbacks[user] = NULL;
}

void bts_pbap_client_get_phonebook_size(const bt_bdaddr_t *remote, const bt_pbap_request_search_param_t *search_param)
{
#ifdef BT_PBAP_SUPPORT
    uint8_t device_id = btif_me_get_device_id_from_addr(remote);
    struct btif_pbap_channel_t *pbap_channel = btif_get_pbap_channel(device_id);
    if(!pbap_channel)
    {
        DEBUG_INFO(0, "%s:invalid pbap channel!", __func__);
        return;
    }

    DEBUG_INFO(0, "%s:%s", __func__, search_param->child_path_name);

    // Initialize PBAP pull phonebook parameter structure and clear to default values
    struct pbap_pull_phonebook_parameters param = {0};
    // Disable the use of default maximum list count limit (use custom max_list_count instead)
    param.dont_use_default_max_list_count = true;
    param.max_list_count = 0;

    // Switch PBAP phonebook directory to root directory (reset directory path)
    btif_pbap_set_phonebook_to_root(pbap_channel);
    // Switch PBAP directory to the child path specified by search parameters
    btif_pbap_set_phonebook_to_child(pbap_channel, search_param->child_path_name);
    // Pull phonebook data from the main phonebook folder on the specified PBAP channel with custom parameters
    btif_pbap_pull_phonebook(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, &param);
    // After pulling, switch PBAP directory back to the main phonebook folder (restore default directory)
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
#endif
}

void bts_pbap_client_get_phonebook_pb(const bt_bdaddr_t *remote, const bt_pbap_request_search_param_t *search_param)
{
#ifdef BT_PBAP_SUPPORT
    uint8_t device_id = btif_me_get_device_id_from_addr(remote);
    struct btif_pbap_channel_t *pbap_channel = btif_get_pbap_channel(device_id);
    if(!pbap_channel)
    {
        DEBUG_INFO(0, "%s:invalid pbap channel!", __func__);
        return;
    }

    DEBUG_INFO(0, "%s:%s", __func__, search_param->child_path_name);

    struct pbap_pull_phonebook_parameters param = {0};
    param.dont_use_default_max_list_count = true;
    param.max_list_count = search_param->pb_max_return_count;
    param.list_start_offset = search_param->start_pb_index;

    btif_pbap_set_phonebook_to_root(pbap_channel);
    btif_pbap_set_phonebook_to_child(pbap_channel, search_param->child_path_name);
    btif_pbap_pull_phonebook(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME, &param);
    btif_pbap_set_phonebook_to_child(pbap_channel, PBAP_MAIN_PHONEBOOK_FOLDER_NAME);
#endif
}

bool bts_pbap_client_list_search_vcard_by_telephone(const bt_bdaddr_t *remote, const bt_pbap_request_search_param_t *search_param)
{
#ifdef BT_PBAP_SUPPORT
    if(search_param->search_tel_len == 0)
    {
        DEBUG_INFO(0, "%s:search_tel is invalid!", __func__);
        return false;
    }

    bool ret = false;
    uint8_t device_id = btif_me_get_device_id_from_addr(remote);
    struct btif_pbap_channel_t *pbap_channel = btif_get_pbap_channel(device_id);
    if(!pbap_channel)
    {
        DEBUG_INFO(0, "%s:invalid pbap channel!", __func__);
        return false;
    }

    DEBUG_INFO(0, "%s:%s", __func__, search_param->child_path_name);
    ret = app_bt_pbap_list_search_single_vcard_by_telephone(pbap_channel, search_param->search_tel_num, search_param->child_path_name, search_param->start_pb_index);

    return ret;
#else
    return 0;
#endif
}