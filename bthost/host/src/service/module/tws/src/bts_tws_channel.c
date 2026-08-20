#include "bthost_logger.h"
#include "cmsis_os.h"
#include "string.h"
#include "l2cap_i.h"
#include "bts_tws_channel.h"
#include "bt_if.h"
#include "bt_service_buf.h"

#define BESAUD_PACKET_COUNT (5)

typedef struct _BesaudCallbackParms BesaudCallbackParms;
typedef struct _BesaudChannel   BesaudChannel;

typedef struct _BesaudConn BesaudConn;
typedef struct _BesaudConnCallbackParms BesaudConnCallbackParms;

typedef void (*BesaudConnCallback)(BesaudConn *Conn, BesaudConnCallbackParms *Parms);
struct co_list_node *Besaud_get_channel_list(void);

typedef struct _BtBesaudContext {
    struct co_list_node channelList;
    uint16 besaudcpsm;
} BtBesaudContext;

/* Connection State */
struct _BesaudConn {
    uint32 l2cap_handle;
    uint8                state;
    BesaudConnCallback callback;
};

struct _BesaudConnCallbackParms {
    uint8         event;
    int8          status;
    uint16        dataLen;
    union {
        struct btm_conn_item_t *remDev;
        uint8             *data;
    } ptrs;
};

int8 BesaudDisconnect(struct btm_conn_item_t *RemDev);
BOOL BesaudIsConnected(BesaudConn *Conn);
int8 BesaudConnect(BesaudChannel *chnl, struct btm_conn_item_t *RemDev);

typedef uint16 BesaudEvent;

typedef struct
{
    struct co_list_node node;
	uint8* 		pBuf;
	uint16		pDataLength;
} BesaudPacket;

struct _BesaudCallbackParms{
    BesaudEvent    event;

    int8    status;
    int8    errCode;
    BesaudChannel *chnl;
    union{
        struct btm_conn_item_t *remDev;
        BesaudPacket   Packet;
    }p;
};

/*--------------------------------------------------------------------------
 * BESAUDChannelStates type
 *
 *     This type enumerates the possible BESAUD channel connection
 *     states.
 */
typedef uint8 BesaudChannelStates;

/* End of HfChannelStates */

typedef void (*BesaudCallback)(BesaudChannel *Chan, BesaudCallbackParms *Info);


struct _BesaudChannel{
    struct co_list_node node;
    struct btm_conn_item_t *remDev;
    BesaudCallback          callback;         /* Application callback*/
    BesaudConn          besaudc_conn;
    BesaudChannelStates     state;           /* Current connection state      */
    uint16                 flags;           /* Current connection flags      */
    struct co_list_node freeTxPacketList;
    struct co_list_node pendingTxPacketList;
    uint8    initiator;
    uint8    tx_state;
    BesaudPacket *curr_tx_packet;
};

////besaud channel state
#define BESAUD_STATE_DISCONNECTED   0
#define BESAUD_STATE_CONN_PENDING   1
#define BESAUD_STATE_CONN_INCOMING  2
#define BESAUD_STATE_DISC_PENDING   3
#define BESAUD_STATE_DISC_INCOMING  4
#define BESAUD_STATE_CONNECTED      5

////channel tx state
#define BESAUD_TX_STATE_IDLE 0
#define BESAUD_TX_STATE_IN_TX 1

#define BESAUD_REPORT_TYPE_INPUT     1
#define BESAUD_REPORT_TYPE_OUTPUT     2
#define BESAUD_REPORT_TYPE_FEATURE     3



#define BESAUD_TRANS_TYPE_HANDSHAKE    0
#define BESAUD_TRANS_TYPE_CONTROL        1
#define BESAUD_TRANS_TYPE_GET_REPORT        4
#define BESAUD_TRANS_TYPE_SET_REPORT        5
#define BESAUD_TRANS_TYPE_GET_PROTOCAL        6
#define BESAUD_TRANS_TYPE_SET_PROTOCAL        7
#define BESAUD_TRANS_TYPE_GET_IDLE        8
#define BESAUD_TRANS_TYPE_SET_IDLE        9
#define BESAUD_TRANS_TYPE_DATA        10
#define BESAUD_TRANS_TYPE_DATAC        11


#define BESAUD_HANDSHAKE_SUCCESS    0
#define BESAUD_HANDSHAKE_NOT_READY    1
#define BESAUD_HANDSHAKE_INVALID_REPORTID    2
#define BESAUD_HANDSHAKE_UNSUPPORT_REQUEST    3
#define BESAUD_HANDSHAKE_INVALID_PARAM   4
#define BESAUD_HANDSHAKE_ERROR_UNKNOWN    0xe
#define BESAUD_HANDSHAKE_ERROR_FATAL   0xF


#define BESAUD_CONTROL_NOP        0
#define BESAUD_CONTROL_HARD_RESET   1
#define BESAUD_CONTROL_SOFT_RESET   2
#define BESAUD_CONTROL_SUSPEND   3
#define BESAUD_CONTROL_EXIT_SUSPEND   4
#define BESAUD_CONTROL_VIRTUAL_CABLE_UNPLUG   5

#define BESAUD_CHANNEL_TYPE_INTERRUPT     0
#define BESAUD_CHANNEL_TYPE_CONTROL     1

#define BESAUD_DATA_TXSTATE_IDLE            0
#define BESAUD_DATA_TXSTATE_SEND            1

#define BESAUD_DATA_BUF_SIZE (L2CAP_CFG_MTU - sizeof(BESAUD_DATA_PACKET_HEAD)) 

typedef enum
{
    BESAUD_PACKET_CMD = 0x80,
    BESAUD_PACKET_RSP,
    BESAUD_PACKET_EVENT,
    BESAUD_PACKET_A2DP_DATA,
}BESAUD_DATA_TYPE;

typedef struct
{
    uint8_t dataType;
}__attribute__((packed))  BESAUD_DATA_PACKET_HEAD;

typedef struct
{
    uint8_t dataType;
    uint8_t data[0];
}__attribute__((packed)) BESAUD_DATA_PACKET_T;

typedef struct _BESAUD_MEDIA_HEAD{
    U8 audio_dma_count;  //for dma count to adjust pll
    U8 pll_cfg;                    //pll config para
    U8 frameNum;
    U16 frameCount;
    U16 sequenceNumber; /* Incremented by one for each packet sent */
    U32 timestamp;           /* Time stamp of the sample */
    U32 crc_count;
}__attribute__((packed)) BESAUD_MEDIA_HEAD;


#define PAYLOAD_HEAD_SIZE (sizeof(BESAUD_DATA_PACKET_HEAD))

static void bts_tws_audio_link_create_guard_timer_cb(void const *param);
void bts_tws_audio_callback(BesaudChannel *Chan, BesaudCallbackParms *Info);

POSSIBLY_UNUSED static osTimerId bts_tws_audio_create_link_guard_timer_id = NULL;
osTimerDef(BESAUD_CREATE_LINK_GUARD_TIMER, bts_tws_audio_link_create_guard_timer_cb);

POSSIBLY_UNUSED static BesaudChannel besaud_channel;
POSSIBLY_UNUSED static bool besaud_cmd_sending;
struct btm_conn_item_t* bts_tws_audio_rem_dev = NULL;
POSSIBLY_UNUSED static BESAUD_DATA_PACKET_T* besaud_tx_packet;

POSSIBLY_UNUSED static void (*bts_tws_audio_status_change_cb)(uint16_t event) = NULL;

POSSIBLY_UNUSED static void (*bts_tws_audio_data_received_cb)(uint8_t*, uint16_t) = NULL;

static void bts_tws_audio_link_create_guard_timer_cb(void const *param)
{
    DEBUG_INFO(1,"%s", __func__);
#if 0
    if(bts_tws_audio_rem_dev){
        app_bt_MeDisconnectLink(bts_tws_audio_rem_dev);
    }
#endif
}

void bts_tws_audio_callback(BesaudChannel *Chan, BesaudCallbackParms *Info)
{
    if (bts_tws_audio_status_change_cb){
        bts_tws_audio_status_change_cb(Info->event);
    }
    switch (Info->event)
    {
        case BTS_TWS_CHANNEL_EVENT_CONNECTED:
            DEBUG_VERBOSE(1,"%s connected", __func__);
            osTimerStop(bts_tws_audio_create_link_guard_timer_id);
            break;
        case BTS_TWS_CHANNEL_EVENT_DISCONNECTED:
            DEBUG_VERBOSE(1,"%s disconnected", __func__);
            bts_tws_audio_rem_dev = NULL;
            break;
        case BTS_TWS_CHANNEL_EVENT_DATA_SENT:
            {
                BesaudPacket *txDone = NULL;
                BESAUD_DATA_PACKET_HEAD * p_head = NULL;
                txDone = &Info->p.Packet;
                p_head = (BESAUD_DATA_PACKET_HEAD *)txDone->pBuf;
                if(p_head->dataType == BESAUD_PACKET_CMD)
                {
                    besaud_cmd_sending = false;
                    btif_osapi_notify_evm();
                }
                else if(p_head->dataType == BESAUD_PACKET_A2DP_DATA)
                {
                    DEBUG_VERBOSE(0,"besaud ignore data");
                }
                else if(p_head->dataType == BESAUD_PACKET_RSP)
                {
                    DEBUG_VERBOSE(0,"besaud ignore data");
                }
            }
            break;

        case BTS_TWS_CHANNEL_EVENT_DATA_IND:
            {
                BESAUD_DATA_PACKET_HEAD* head;
                BesaudPacket *packet = NULL;

                uint8_t * payload = NULL;
                uint16_t payload_len = 0;
                packet = &Info->p.Packet;

                head = (BESAUD_DATA_PACKET_HEAD*)packet->pBuf;
                payload_len = packet->pDataLength - sizeof(BESAUD_DATA_PACKET_HEAD);
                payload = (uint8_t *)packet->pBuf + sizeof(BESAUD_DATA_PACKET_HEAD);

                if (head->dataType == BESAUD_PACKET_CMD)
                {
                    if (bts_tws_audio_data_received_cb)
                    {
                        bts_tws_audio_data_received_cb(payload, payload_len);
                    }
                }
                else if(head->dataType == BESAUD_PACKET_RSP)
                {
                    DEBUG_VERBOSE(0,"besaud ignore data");
                }
                else if(head->dataType == BESAUD_PACKET_A2DP_DATA)
                {
                    DEBUG_VERBOSE(0,"besaud ignore data");
                }
            }
            break;

        default:
            break;
    }
}


void bts_tws_channel_send_cmd(uint8_t* cmd, uint16_t len)
{
     RUNTIME_ASSERT(0, "%s don't use it %d", __func__, besaud_cmd_sending);
}

#define BESAUD_GET(s) (besaudContext.s)
BtBesaudContext besaudContext;
static BesaudPacket besaud_packet[BESAUD_PACKET_COUNT];

int8 BesaudConnSendPacket(BesaudChannel *chnl, char *buffer, uint16 nBytes);
int8 BesaudConnSendCmdPacket(BesaudChannel *chnl, char *buffer, uint16 nBytes);
int besaud_l2cap_callback(uintptr_t connhdl, bt_l2cap_event_t event, bt_l2cap_callback_param_t param);

bool bts_tws_channel_init(void)
{
    INIT_LIST_HEAD(&BESAUD_GET(channelList));

    if (!besaud_tx_packet)
    {
        besaud_tx_packet = (BESAUD_DATA_PACKET_T*)bt_svc_base_buf_malloc(BESAUD_DATA_BUF_SIZE);
        if (!besaud_tx_packet)
        {
            return false;
        }
    }

    return true;
}

bool bts_tws_channel_deinit(void)
{
    if (besaud_tx_packet)
    {
        bt_svc_base_buf_free((uint8_t*)besaud_tx_packet);
        besaud_tx_packet = NULL;
    }

    return true;
}

struct co_list_node *Besaud_get_channel_list(void)
{
    return &BESAUD_GET(channelList);
}

int8 _BESAUD_Reset(BesaudChannel *chnl)
{
    INIT_LIST_HEAD(&chnl->freeTxPacketList);
    INIT_LIST_HEAD(&chnl->pendingTxPacketList);

    for (int i = 0; i < BESAUD_PACKET_COUNT; ++i) {
        colist_addto_tail(&besaud_packet[i].node, &chnl->freeTxPacketList);
    }

    return SUCCESS;
}

int8 Besaud_Register(BesaudChannel *chnl, BesaudCallback callback)
{
    int8   status = SUCCESS;
    DEBUG_VERBOSE(1,"Besaud_Register chnl=%p\n",chnl);

    osapi_lock_stack();

    INIT_LIST_HEAD(&chnl->freeTxPacketList);
    INIT_LIST_HEAD(&chnl->pendingTxPacketList);

    for (int i = 0; i < BESAUD_PACKET_COUNT; ++i) {
        colist_addto_tail(&besaud_packet[i].node, &chnl->freeTxPacketList);
    }

    if (!colist_is_node_on_list(&(BESAUD_GET(channelList)), &chnl->node)) {
        colist_addto_tail(&chnl->node, &(BESAUD_GET(channelList)));
        chnl->callback = callback;
        if (bt_l2cap_create_port(PSM_BESAUD, besaud_l2cap_callback) != BT_STS_SUCCESS)
        {
            DEBUG_VERBOSE(1,"%s:Register l2cap error!\n", __func__);
            status = 1;
        }
        else
        {
            bt_l2cap_channel_listen(PSM_BESAUD);
            status = 0;
        }
    }
    else {
        status = 1;
        DEBUG_VERBOSE(0,"Besaud_Register : chnl already on list!");
    }

    osapi_unlock_stack();

    return status;
}

int8 Besaud_Deregister(BesaudChannel *chnl)
{
    int8   status = SUCCESS;
    osapi_lock_stack();

    INIT_LIST_HEAD(&chnl->freeTxPacketList);
    INIT_LIST_HEAD(&chnl->pendingTxPacketList);

    if (colist_is_node_on_list(&(BESAUD_GET(channelList)), &chnl->node)) {
        colist_delete(&chnl->node);
    }

    osapi_unlock_stack();

    return status;
}

int8 Besaud_Connect(BesaudChannel *chnl, struct btm_conn_item_t *RemDev)
{
    int8 status = SUCCESS;

    DEBUG_VERBOSE(0,"Besaud_Connect\n");
    DUMP8_D(&RemDev->remote, BT_ADDR_OUTPUT_PRINT_NUM);

    osapi_lock_stack();
    status = BesaudConnect(chnl, RemDev);
    DEBUG_VERBOSE(1,"Besaud_Connect  status=%x\n", status);

    chnl->initiator = TRUE;

    osapi_unlock_stack();

    return status;
}

int8 Besaud_Disconnect(BesaudChannel *chnl)
{
    int8 status = SUCCESS;

    if (chnl == NULL)
        return FAILURE;

    osapi_lock_stack();

    status = BesaudDisconnect(chnl->remDev);

    INIT_LIST_HEAD(&chnl->freeTxPacketList);
    INIT_LIST_HEAD(&chnl->pendingTxPacketList);

    osapi_unlock_stack();

    return status;
}

int8 Besaud_Send_packet(BesaudChannel *chnl, char *buffer, uint16 nBytes)
{
    int8 status = SUCCESS;
    if (chnl == NULL)
        return FAILURE;

    osapi_lock_stack();

    status = BesaudConnSendPacket(chnl, buffer, nBytes);

    osapi_unlock_stack();
    return status;
}

int8 Besaud_Send_cmd_packet(BesaudChannel *chnl, char *buffer, uint16 nBytes)
{
    int8 status = SUCCESS;
    if (chnl == NULL)
        return FAILURE;

    osapi_lock_stack();
    status = BesaudConnSendCmdPacket(chnl, buffer, nBytes);
    osapi_unlock_stack();
    return status;
}

/*---------------------------------------------------------------------------
 *            besaudConnFindChannel()
 *---------------------------------------------------------------------------
 *
 * Synopsis:  Find the Besaud channel matching the remote device.
 *
 */
static BesaudChannel * BesaudConnFindChannel(struct btm_conn_item_t *remDev)
{
    BesaudChannel    *chnl;
    struct co_list_node *node = NULL, *head = NULL;

    chnl = NULL;
    head = Besaud_get_channel_list();
    colist_iterate(node, head)
    {
        if (node == NULL)
            break;
        chnl = CONTAINER_OF(node, BesaudChannel, node);
        if (chnl != NULL && (chnl->remDev == remDev))
            break;
        chnl = NULL;
    }

    return chnl;
}

/*---------------------------------------------------------------------------
 *            besaudConnFindChannel()
 *---------------------------------------------------------------------------
 *
 * Synopsis:  Find the Besaud channel matching the remote device.
 *
 */
POSSIBLY_UNUSED static BesaudChannel * BesaudConnFindChannelById(uint32 locid)
{
    BesaudChannel    *chnl;
    struct co_list_node *node = NULL, *head = NULL;

    chnl = NULL;
    head = Besaud_get_channel_list();
    colist_iterate(node, head)
    {
        if (node == NULL)
            break;
        chnl = CONTAINER_OF(node, BesaudChannel, node);
        if (chnl != NULL && (chnl->besaudc_conn.l2cap_handle == locid))
            break;
        chnl = NULL;
    }

    return chnl;
}

static BesaudChannel *BesaudConnFindFreeChannel(void)
{
    BesaudChannel    *chnl;
    struct co_list_node *node = NULL, *head = NULL;

    chnl = NULL;
    head = Besaud_get_channel_list();
    colist_iterate(node, head)
    {
        if (node == NULL)
            break;
        chnl = CONTAINER_OF(node, BesaudChannel, node);
        if (chnl != NULL && (chnl->remDev == NULL))
            break;
        chnl = NULL;
    }

    return chnl;
}

static int8 _BesaudSendNextPacket(BesaudChannel *chnl)
{
    BesaudPacket *packet = NULL;
    struct co_list_node *node = NULL;

    if (chnl == NULL) {
        DEBUG_VERBOSE(1,"%s chnl is NULL", __func__);
        return FAILURE;
    }

    if (colist_is_list_empty(&chnl->pendingTxPacketList)) {
        return FAILURE;
    }


    node = colist_get_head(&chnl->pendingTxPacketList);
    packet = CONTAINER_OF(node, BesaudPacket, node);

    chnl->tx_state = BESAUD_TX_STATE_IN_TX;
    chnl->curr_tx_packet = packet;

    //DEBUG_INFO(2,"%s:chnl=0x%p", __func__, chnl);
    //DUMP8_I(packet->pBuf, packet->pDataLength);

    if (FAILURE == l2cap_send_data(chnl->besaudc_conn.l2cap_handle, packet->pBuf, packet->pDataLength, packet)) {
        chnl->tx_state = BESAUD_TX_STATE_IDLE;
        return FAILURE;
    }

    return SUCCESS;
}

int besaud_l2cap_callback(uintptr_t connhdl, bt_l2cap_event_t event, bt_l2cap_callback_param_t param)
{
    BesaudChannel *chnl = NULL;
    BesaudCallbackParms info;
    struct btm_conn_item_t *conn = NULL;
    bt_l2cap_param_t *l2cap = (bt_l2cap_param_t *)param.param_ptr;

    if (event == BT_L2CAP_EVENT_ACCEPT)
    {
        return BT_L2CAP_ACCEPT_REQ;
    }

    chnl = BesaudConnFindChannelById(l2cap->l2cap_handle);

    DEBUG_INFO(4, "%s : event %d handle %x chnl %p", __func__, event, l2cap->l2cap_handle, chnl);
    switch (event)
    {
        case BT_L2CAP_EVENT_OPENED:
        {
            if (chnl == NULL)
            {
                if (l2cap->is_initiator)
                {
                    DEBUG_VERBOSE(0,"besaud_l2cap_nofity:no chnl found!");
                    return 0;
                }
                else
                {
                    chnl = BesaudConnFindFreeChannel();
                    if (chnl == NULL) {
                        DEBUG_VERBOSE(0,"besaud_l2cap_nofity:no chnl found!");
                        return 0;
                    }
                }
            }
            conn = btm_conn_search(&l2cap->peer_addr);
            RUNTIME_ASSERT(conn != NULL, "Btgatt_l2cap_callback conn NULL");
            DEBUG_VERBOSE(2,"besaud_l2cap_notify:L2CAP_CHANNEL_OPEN, chnl %p, remDev %p", chnl, conn);
            chnl->tx_state = BESAUD_TX_STATE_IDLE;
            chnl->besaudc_conn.l2cap_handle = l2cap->l2cap_handle;
            chnl->remDev = conn;
            chnl->besaudc_conn.state = BESAUD_STATE_CONNECTED;

            info.event = BTS_TWS_CHANNEL_EVENT_CONNECTED;
            info.chnl= chnl;
            info.p.remDev = chnl->remDev;
            chnl->callback(chnl, &info);
            break;
        }
        case BT_L2CAP_EVENT_CLOSED:
        {
            DEBUG_VERBOSE(1,"besaud_l2cap_notify:L2CAP_CHANNEL_CLOSED, chnl %p", chnl);
            if (chnl == NULL) {
                DEBUG_VERBOSE(0,"besaud_l2cap_nofity:no chnl found!");
                return 0;
            }
            chnl->besaudc_conn.state = BESAUD_STATE_DISCONNECTED;
            chnl->besaudc_conn.l2cap_handle = 0;
            chnl->state = BESAUD_STATE_DISCONNECTED;

            info.event = BTS_TWS_CHANNEL_EVENT_DISCONNECTED;
            info.chnl = chnl;
            info.p.remDev = chnl->remDev;
            chnl->callback(chnl, &info);

            _BESAUD_Reset(chnl);

            chnl->tx_state = BESAUD_TX_STATE_IDLE;
            chnl->remDev = NULL;
            chnl->initiator = FALSE;
            break;
        }
        case BT_L2CAP_EVENT_TX_DONE:
        {
            //DEBUG_INFO(2,"besaud_l2cap_notify:l2cap sent, chnl 0x%x,curr_tx_packet=0x%x", chnl, chnl->curr_tx_packet);
            BesaudPacket* pkt = &info.p.Packet;
            if (chnl == NULL) {
                DEBUG_VERBOSE(1,"besaud_tx_done:no chnl found, for l2cap_handle 0x%x", l2cap->l2cap_handle);
                return 0;
            }

            // remove from pending tx list
            colist_delete(&chnl->curr_tx_packet->node);
            // add to free tx list
            colist_addto_tail(&chnl->curr_tx_packet->node, &chnl->freeTxPacketList);

            pkt->pBuf = chnl->curr_tx_packet->pBuf;
            pkt->pDataLength = chnl->curr_tx_packet->pDataLength;
            info.event = BTS_TWS_CHANNEL_EVENT_DATA_SENT;
            chnl->callback(chnl, &info);

            if (FAILURE == _BesaudSendNextPacket(chnl)) {
                chnl->tx_state = BESAUD_TX_STATE_IDLE;
            }
            break;
        }
        case BT_L2CAP_EVENT_RX_DATA:
        {
            BesaudPacket* pkt = &info.p.Packet;
            struct pp_buff *ppb = (struct pp_buff *)l2cap->tx_priv_rx_ppb;
            if (chnl == NULL) {
                DEBUG_VERBOSE(1,"besaud_data_recv:no chnl found, for l2cap_handle 0x%x", l2cap->l2cap_handle);
                return 0;
            }

            // DEBUG_INFO(3,"besaud_data_recv:l2cap_handle 0x%x, buff 0x%x, len 0x%x", l2cap_handle, ppb->data, ppb->len);

            pkt->pBuf = ppb_get_data(ppb);
            pkt->pDataLength = ppb->len;
            info.event = BTS_TWS_CHANNEL_EVENT_DATA_IND;
            chnl->callback(chnl, &info);
            break;
        }
        default:
        {
            DEBUG_VERBOSE(2,"%s: Unknown Event %d.", __func__, event);
            break;
        }
    }

    return 0;
}

int8 BesaudConnect(BesaudChannel *chnl, struct btm_conn_item_t *RemDev)
{
    int8 status = 0;

    if (chnl == NULL)
        return FAILURE;

    DEBUG_VERBOSE(2,"BesaudConnect chnl=%p,RemDev=%p", chnl,RemDev);

    chnl->tx_state = BESAUD_TX_STATE_IDLE;
    chnl->remDev = RemDev;
    chnl->besaudc_conn.state = BESAUD_STATE_CONN_PENDING;
    chnl->besaudc_conn.l2cap_handle = bt_l2cap_basic_connect(&RemDev->remote, PSM_BESAUD, 0);

    DEBUG_VERBOSE(1,"BesaudConnect l2cap_handle=0x%x", chnl->besaudc_conn.l2cap_handle);

    return status;
}

/*---------------------------------------------------------------------------
 *            BesaudDisconnect()
 *---------------------------------------------------------------------------
 *
 * Synopsis:  Disconnect the L2CAP channel.
 *
 */
int8 BesaudDisconnect(struct btm_conn_item_t *RemDev)
{
    int8 status = SUCCESS;
    BesaudChannel *chnl = NULL;

    chnl = BesaudConnFindChannel(RemDev);
    if (chnl == NULL) {
        DEBUG_VERBOSE(1,"%s:BesaudConnFindChannel failed", __func__);
        return FAILURE;
    }

    DEBUG_VERBOSE(3,"BesaudDisconnect chnl->state: %d, chnl=%p, RemDev=%p",
            chnl->besaudc_conn.state, chnl, RemDev);

    switch(chnl->besaudc_conn.state) {
        case BESAUD_STATE_DISCONNECTED:
            break;

        case BESAUD_STATE_CONN_PENDING:
            chnl->state = BESAUD_STATE_DISC_PENDING;
            l2cap_close(chnl->besaudc_conn.l2cap_handle);
            break;

        case BESAUD_STATE_CONNECTED:
            l2cap_close(chnl->besaudc_conn.l2cap_handle);
            break;

        default:
            DEBUG_VERBOSE(1,"%s:invalid state", __func__);
            return FAILURE;
            break;
    }

    return status;
}

BOOL BesaudIsConnected(BesaudConn *Conn)
{
    if (Conn->state == BESAUD_STATE_CONNECTED) {
        return TRUE;
    }

    return FALSE;
}

int8 BesaudConnSendPacket(BesaudChannel *chnl, char *buffer, uint16 nBytes)
{
    BesaudPacket *packet = NULL;
    struct co_list_node *node = NULL;
    if (colist_is_list_empty(&chnl->freeTxPacketList)) {
        RUNTIME_ASSERT(0, "%s:free tx packet list is empty, error!", __func__);
        DEBUG_VERBOSE(1,"%s:free tx packet list is empty, error!", __func__);
        return FAILURE;
    }

    //DEBUG_INFO(5,"%s:chnl=0x%x,buff=0x%x,len=%d,tx_state=%d", __func__, chnl, buffer, nBytes, chnl->tx_state);

    node = colist_get_head(&chnl->freeTxPacketList);
    colist_delete(node);
    packet = CONTAINER_OF(node, BesaudPacket, node);

    packet->pBuf = (uint8 *)buffer;
    packet->pDataLength = nBytes;

    colist_addto_tail(node, &chnl->pendingTxPacketList);
    if (chnl->tx_state == BESAUD_TX_STATE_IDLE) {
        _BesaudSendNextPacket(chnl);
    }

    return SUCCESS;
}

int8 BesaudConnSendCmdPacket(BesaudChannel *chnl, char *buffer, uint16 nBytes)
{
    return BesaudConnSendPacket(chnl, buffer, nBytes);
}


void bts_tws_channel_client_create(uint16_t conn_handle)
{
    DEBUG_VERBOSE(1,"%s", __func__);
    btif_remote_device_t *dev = btif_me_get_remote_device_by_handle(conn_handle);
    osapi_lock_stack();
    if(bts_tws_audio_create_link_guard_timer_id)
        osTimerStart(bts_tws_audio_create_link_guard_timer_id, 4000);
    bts_tws_audio_rem_dev = (struct btm_conn_item_t *)dev;
    osapi_unlock_stack();
    Besaud_Connect(&besaud_channel, bts_tws_audio_rem_dev);
}

void bts_tws_channel_server_create(void (*callback)(uint16_t event))
{
    Besaud_Register(&besaud_channel, bts_tws_audio_callback);

    osapi_lock_stack();
    bts_tws_audio_status_change_cb = callback;

    if (!bts_tws_audio_create_link_guard_timer_id){
        bts_tws_audio_create_link_guard_timer_id = osTimerCreate (osTimer(BESAUD_CREATE_LINK_GUARD_TIMER), 
                                                                                    osTimerOnce, NULL);
    }
    osapi_unlock_stack();
}

void bts_tws_channel_data_received_register(void (*callback)(uint8_t*, uint16_t))
{
    bts_tws_audio_data_received_cb = callback;
}

bool bts_tws_channel_is_connected(void)
{
    return BesaudIsConnected(&besaud_channel.besaudc_conn);
}

bool bts_tws_channel_sending(void)
{
    return besaud_cmd_sending;
}

void bts_tws_channel_clear_sending(void)
{
    besaud_cmd_sending = false;
}

bool bts_tws_channel_send_cmd_no_wait(uint8_t* cmd, uint16_t len)
{
    //uint32_t send_index = 0;
    uint8_t status = SUCCESS;
    uint8_t *payload = NULL;
    //int32_t time_left = 0;
    uint16_t  cmd_len = PAYLOAD_HEAD_SIZE + len;

    if(!bts_tws_channel_is_connected()){
        DEBUG_ERROR(1,"%s failed, no besaud connection",__func__);
        return false;
    }

    if (!besaud_tx_packet)
    {
        DEBUG_ERROR(1,"%s: not tx buf",__func__);
        return false;
    }

    if (len > BESAUD_DATA_BUF_SIZE)
    {
        DEBUG_ERROR(1,"%s: cmd_len=%d, max_len=%d",__func__, len, BESAUD_DATA_BUF_SIZE);
        return false;
    }

    //RUNTIME_ASSERT(besaud_cmd_sending == false, "%s sending:%d in use", __func__, besaud_cmd_sending);

    besaud_tx_packet->dataType = BESAUD_PACKET_CMD;
    payload = besaud_tx_packet->data;
    memcpy(payload,  cmd,  len);
    besaud_cmd_sending  = true;
    status = Besaud_Send_cmd_packet(&besaud_channel,
                                (char *)besaud_tx_packet,
                                cmd_len);

    return status == SUCCESS? true: false;
}
