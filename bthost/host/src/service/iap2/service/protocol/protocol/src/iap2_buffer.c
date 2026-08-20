#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "iap2_buffer.h"
#include "iap2_link.h"
#include "bthost_logger.h"

#define IAP2_REC_POOL_BUFFER_BASIC_TOTAL_ITEM_NUMBER     (BT_IAP2_SPP_RECV_CREDITS * BT_DEVICE_NUM)
#define IAP2_REC_BUFFER_POOL_NUM                         (IAP2_REC_POOL_BUFFER_BASIC_TOTAL_ITEM_NUMBER + BT_DEVICE_NUM)

IAP2_REC_PCK *iap2_rec_pck = NULL;
IAP2_REC_PCK *iap2_rec_pck_s = NULL;   // start of iap2_rec_pck_data
IAP2_REC_PCK *iap2_rec_pck_e = NULL;   // end of iap2_rec_pck_data
IAP2_REC_PCK *iap2_rec_pck_push = NULL;
IAP2_REC_PCK *iap2_rec_pck_pull = NULL;

IAP2_REC_PCK iap2_rec_pck_data[IAP2_REC_BUFFER_POOL_NUM];

osMutexId iap2_recv_mutex_id = NULL;
osMutexDef(iap2_recv_mutex);

int iap2_receive_buffer_init() {
    int i = 0;
    iap2_rec_pck = (IAP2_REC_PCK *)&iap2_rec_pck_data;

    iap2_rec_pck_s      = iap2_rec_pck;
    iap2_rec_pck_e      = iap2_rec_pck + IAP2_REC_BUFFER_POOL_NUM - 1;
    iap2_rec_pck_push   = iap2_rec_pck;
    iap2_rec_pck_pull   = iap2_rec_pck;

    for(i = 0; i < IAP2_REC_BUFFER_POOL_NUM; i++)
    {
        (iap2_rec_pck + i)->pckValid  = FALSE;
        (iap2_rec_pck + i)->pckLength = 0;
    }

    if(iap2_recv_mutex_id == NULL)
    {
        iap2_recv_mutex_id = osMutexCreate((osMutex(iap2_recv_mutex)));
    }

    LOG_I( "[IAP2]recive buffer(max free packet number-%d) init", IAP2_REC_BUFFER_POOL_NUM);
    return 0;
}

POSSIBLY_UNUSED static void dump_iap2_recv_link_info(uint8_t *pckData)
{
    iap2_link_callback_param_t *param = {0};
    iap2_link_info_t *link_info = NULL;
    param = (iap2_link_callback_param_t *)pckData;
    link_info = &param->link_info;

    LOG_I("[IAP2]MFI_IAP2_LINK_DUMP[RECV]: type %d", link_info->type);
    LOG_I("[IAP2]MFI_IAP2_LINK_DUMP[RECV]: type %d 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                    link_info->type,
                                    link_info->addr.addr.address[0],
                                    link_info->addr.addr.address[1],
                                    link_info->addr.addr.address[2],
                                    link_info->addr.addr.address[3],
                                    link_info->addr.addr.address[4],
                                    link_info->addr.addr.address[5]);
}

int iap2_push_data_to_rec_pool(uint8_t *buf, uint16_t len)
{
    int ret = -1;
    int i = 0;
    if ((buf == NULL) || (len > IAP2_TRANS_TOTAL_LEN) || (iap2_rec_pck_push == NULL))
    {
        LOG_I("[IAP2]buf %p len(limit: %d) %d rec_pck %p", buf, IAP2_TRANS_TOTAL_LEN, len, iap2_rec_pck_push);
        return ret;
    }

    if(iap2_recv_mutex_id)
    {
        osMutexWait(iap2_recv_mutex_id, osWaitForever);
    }
    LOG_I("[IAP2]push iap2_rec_pck_push->pckValid = %d len = %d addr = %p", iap2_rec_pck_push->pckValid, len,iap2_rec_pck_push);

    if (!(iap2_rec_pck_push->pckValid))
    {
        memcpy(iap2_rec_pck_push->pckData, buf, len);
        iap2_rec_pck_push->pckValid = TRUE;
        iap2_rec_pck_push->pckLength = len;
        // dump_iap2_recv_link_info(iap2_rec_pck_push->pckData);
        if (iap2_rec_pck_push != iap2_rec_pck_e)
        {
            iap2_rec_pck_push++;
        }
        else
        {
            iap2_rec_pck_push = iap2_rec_pck_s;
        }
        ret = 0;
        if(iap2_recv_mutex_id)
        {
            osMutexRelease(iap2_recv_mutex_id);
        }
        wake_up_recv_process();
        return ret;
    }

    for (i = 0; i < IAP2_REC_BUFFER_POOL_NUM; i++)
    {
        if (iap2_rec_pck_push != iap2_rec_pck_e)
        {
            iap2_rec_pck_push++;
        }
        else
        {
            iap2_rec_pck_push = iap2_rec_pck_s;
        }

        if (!(iap2_rec_pck_push->pckValid))
        {
            memcpy(iap2_rec_pck_push->pckData, buf, len);
            iap2_rec_pck_push->pckValid = TRUE;
            iap2_rec_pck_push->pckLength = len;
            // dump_iap2_recv_link_info(iap2_rec_pck_push->pckData);
            if (iap2_rec_pck_push != iap2_rec_pck_e)
            {
                iap2_rec_pck_push++;
            }
            else
            {
                iap2_rec_pck_push = iap2_rec_pck_s;
            }
            ret = 0;
            if(iap2_recv_mutex_id)
            {
                osMutexRelease(iap2_recv_mutex_id);
            }
            wake_up_recv_process();
            return ret;
        }
    }

    LOG_I("[IAP2]cant fine valid rec_pck");
    if(iap2_recv_mutex_id)
    {
        osMutexRelease(iap2_recv_mutex_id);
    }
    return ret;
}

IAP2_REC_PCK * iap2_pull_data_from_rec_pool(void)
{
    IAP2_REC_PCK *pRet = NULL;
    int i = 0;

    if (iap2_rec_pck_pull == NULL)
    {
        LOG_I("[IAP2]iap2_rec_pck_pull == null");
        return pRet;
    }

    if(iap2_recv_mutex_id)
    {
        osMutexWait(iap2_recv_mutex_id, osWaitForever);
    }

    //LOG_I( "begin pull iap2_rec_pck_pull->pckValid = %d len = %d , %p\n", iap2_rec_pck_pull->pckValid, iap2_rec_pck_pull->pckLength,iap2_rec_pck_pull);

    if (iap2_rec_pck_pull->pckValid)
    {
        pRet = iap2_rec_pck_pull;
        if (iap2_rec_pck_pull != iap2_rec_pck_e)
        {
            iap2_rec_pck_pull++;
        }
        else
        {
            iap2_rec_pck_pull = iap2_rec_pck_s;
        }
    }
    else
    {
        for (i = 0; i < IAP2_REC_BUFFER_POOL_NUM; i++)
        {
            if (iap2_rec_pck_pull != iap2_rec_pck_e)
            {
                iap2_rec_pck_pull++;
            }
            else
            {
                iap2_rec_pck_pull = iap2_rec_pck_s;
            }
            if (iap2_rec_pck_pull->pckValid)
            {
                pRet = iap2_rec_pck_pull;
                if (iap2_rec_pck_pull != iap2_rec_pck_e)
                {
                    iap2_rec_pck_pull++;
                }
                else
                {
                    iap2_rec_pck_pull = iap2_rec_pck_s;
                }
                break;
            }
        }
    }

    if(iap2_recv_mutex_id)
    {
        osMutexRelease(iap2_recv_mutex_id);
    }

    if (pRet != NULL)
    {
        //LOG_I( "end pull pRet->pckValid = %d len = %d\n", pRet->pckValid, pRet->pckLength);
    }
    else
    {
        LOG_I("[IAP2]iap2_rec_pck_pull is empty");
    }
    //LOG_I( "end pull iap2_rec_pck_pull->pckValid = %d len = %d\n", iap2_rec_pck_pull->pckValid, iap2_rec_pck_pull->pckLength);

    return pRet;
}

void iap2_clear_rec_pool_by_link(iap2_link_info_t* curr_iap2_link_info)
{
    int i = 0;
    int clear_cnt = 0;
    iap2_link_callback_param_t *param = NULL;
    IAP2_REC_PCK *rec_pck = NULL;

    if(iap2_recv_mutex_id)
    {
        osMutexWait(iap2_recv_mutex_id, osWaitForever);
    }
    for(i = 0; i < IAP2_REC_BUFFER_POOL_NUM; i++)
    {
        rec_pck = iap2_rec_pck + i;
        if(rec_pck && rec_pck->pckValid)
        {
            param = (iap2_link_callback_param_t *)rec_pck->pckData;
            if(param == NULL) continue;

            if(param->link_info.type == curr_iap2_link_info->type &&
                memcmp(&(param->link_info.addr), &curr_iap2_link_info->addr, sizeof(iap2_link_addr_t)) == 0 \
                && param->event != IAP2_TRANS_EVENT_OPEN) // keep the data of iap2 link open event
            {
                LOG_I("[IAP2]iap2_clear_rec_pool_by_link addr 0x%x:0x%x:0x%x:0x%x:0x%x:0x%x",
                                    curr_iap2_link_info->addr.addr.address[0],
                                    curr_iap2_link_info->addr.addr.address[1],
                                    curr_iap2_link_info->addr.addr.address[2],
                                    curr_iap2_link_info->addr.addr.address[3],
                                    curr_iap2_link_info->addr.addr.address[4],
                                    curr_iap2_link_info->addr.addr.address[5]);
                LOG_I("[IAP2]iap2_clear_rec_pool_by_link event: %s", iap2_link_parse_event_to_str(param->event));
                iap2_free_packet(rec_pck);
                clear_cnt++;
            }
        }
    }
    if(iap2_recv_mutex_id)
    {
        osMutexRelease(iap2_recv_mutex_id);
    }
    LOG_I("[IAP2]iap2_clear_rec_pool_by_link free %d recv packet", clear_cnt);
}

void iap2_set_all_receive_packet_invalid() {
    LOG_I( "[IAP2]restart receive packet init");
    iap2_receive_buffer_init();
}


void iap2_free_packet(IAP2_REC_PCK *iap2_rec_pck_buf)
{
    if(iap2_recv_mutex_id)
    {
        osMutexWait(iap2_recv_mutex_id, osWaitForever);
    }

    iap2_rec_pck_buf->pckValid = false;
    iap2_rec_pck_buf->pckLength = 0;

    if(iap2_recv_mutex_id)
    {
        osMutexRelease(iap2_recv_mutex_id);
    }
}
