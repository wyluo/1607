#include <stdio.h>
#include <stdlib.h>

#include "ecomm.h"
#include "eplatform_log.h"

ecomm_t ecomm;

#define RX_PACK_NUM 6
#define TX_PACK_NUM 6

#define RX_PACK_SIZE (1024)
#define TX_PACK_SIZE (1024)

unsigned char internal_recv_pack_buff[RX_PACK_NUM*(RX_PACK_SIZE+ECOMM_CFG_RECV_BUFF_RESV_SIZE)];
ecomm_pack_t internal_recv_packs[RX_PACK_NUM];
unsigned char internal_send_pack_buff[TX_PACK_NUM*(TX_PACK_SIZE)];
ecomm_pack_t internal_send_packs[TX_PACK_NUM];

void _ecomm_callback(ecomm_event_t event, ecomm_event_param_t *param)
{
    ecomm_t *ecomm = param->ecomm;
    (void)ecomm;
    eplatform_logd("ecomm_callback:event=0x%x %s, param=%p", event, ecomm_event_2_str(event), param);
    switch (event) {
    default:
        break;
    }
}

void _ecomm_channel_callback(ecomm_channel_event_t event, ecomm_channel_event_param_t *param)
{
    ecomm_t *ecomm = param->ecomm;
    eplatform_logd("ecomm_channel_callback:event=0x%x %s, param=%p", event, ecomm_channel_event_2_str(event), param);
    switch (event) {
    case ECOMM_CHANNEL_EVENT_RECV_INDICATE:
        ecomm_free_pack(ecomm, param->p.recv_indicate.pack, ECOMM_PACK_RECV);
        break;
    case ECOMM_CHANNEL_EVENT_SEND_DONE:
        ecomm_free_pack(ecomm, param->p.send_done.pack, ECOMM_PACK_SEND);
        break;
    default:
        break;
    }
}

int main()
{
    ecomm_open(&ecomm, _ecomm_callback);
    ecomm_setup_pack(&ecomm, 1, ECOMM_PACK_RECV, internal_recv_packs,
        internal_recv_pack_buff, sizeof(internal_recv_pack_buff), RX_PACK_NUM);
    ecomm_setup_pack(&ecomm, 1, ECOMM_PACK_SEND, internal_send_packs,
        internal_send_pack_buff, sizeof(internal_send_pack_buff), TX_PACK_NUM);

    ecomm_register_channel(&ecomm, 1, _ecomm_channel_callback, NULL);

    getch();
    return 0;
}
