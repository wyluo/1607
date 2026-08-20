/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "stdbool.h"
#include "hal_intersys.h"
#include "hal_iomux.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "besbt_string.h"
#include "hal_chipid.h"
#include "heap_api.h"
#include "bt_drv.h"
#include "bt_drv_2500i_internal.h"
#include "bt_drv_interface.h"
#include "hal_sysfreq.h"
#include "cqueue.h"
#include "hal_gpio.h"
#include "bt_drv_reg_op.h"

#ifdef BES_ANDROID_SUPPORT

#ifdef __EBQ_TEST__
#define BT_UART_BRIDGE_BUF_LEN (1030)
#else
#define BT_UART_BRIDGE_BUF_LEN (1024)
#endif

static const struct HAL_UART_CFG_T uart_cfg = {
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_4,
    .baud = 921600,
    .dma_rx = true,
    .dma_tx = true,
    .dma_rx_stop_on_err = false,
};

#if (DEBUG_PORT == 1)
enum HAL_UART_ID_T btc_uart = HAL_UART_ID_1;
#else
enum HAL_UART_ID_T btc_uart = HAL_UART_ID_1;
#endif
enum HAL_INTERSYS_ID_T btc_intersys = HAL_INTERSYS_ID_0;

static volatile bool uart_rx_done = false;
static volatile bool uart_tx_done = false;
static volatile bool bt_rx_done = false;
static volatile bool bt_tx_done = false;

static unsigned char *uart_rx_data_p;
static unsigned char *uart_rx_data_p1;
static unsigned char *curr_uart_rx_p;
static volatile unsigned int uart_rx_len = 0;

static unsigned char *bt_rx_data_p;
static volatile unsigned int bt_rx_len = 0;

#define UART_RX_BUF_MAX (1024*40)
#define UART_TX_BUF_MAX (1024*40)

#define UART_RX_MSG_FLAG   0x80000000
#define UART_WAKEUP_FLAG   0x40000000


unsigned char uart_rx_queue_buf[UART_RX_BUF_MAX];
unsigned char uart_tx_queue_buf[UART_TX_BUF_MAX];
//unsigned char bt_tx_queue_buf[UART_RX_BUF_MAX];

CQueue uart_rx_queue;
CQueue uart_tx_queue;
//CQueue bt_tx_queue;


osThreadId uart_bridge_thread_id;
osMessageQDef(uart_queue_msg, 40, NULL);
osMessageQId uart_queue_msg_id;



volatile uint8_t bt_assert_send=false;
uint16_t bt_assert_send_len;
uint8_t *bt_assert_send_buf;
static uint32_t bt_tx_time=0;
static uint32_t uart_tx_time=0;



uint8_t uart_thread_sleep_en =false;


#define HCI_COMMAND_DATA_PACKET 0x01
#define HCI_ACL_DATA_PACKET     0x02
#define HCI_SCO_DATA_PACKET     0x03
#define HCI_EVENT_PACKET        0x04
#if BLE_AUDIO_ENABLED
#define HCI_ISO_DATA_PACKET     0x05
#define HCI_PACKET_TYPE_MAX     0x05
#endif

#define ACL_RX_PKT_START        2
#define HCI_CMD_PREAMBLE_SIZE   3
#define HCI_EVT_PREAMBLE_SIZE   2
#define HCI_SCO_PREAMBLE_SIZE   3
#define HCI_ACL_PREAMBLE_SIZE   4
#if BLE_AUDIO_ENABLED
#define HCI_ISO_PREAMBLE_SIZE   4
#endif

static const unsigned char hci_preamble_table[] =
{
    HCI_CMD_PREAMBLE_SIZE,
    HCI_ACL_PREAMBLE_SIZE,
    HCI_SCO_PREAMBLE_SIZE,
    HCI_EVT_PREAMBLE_SIZE,
#if BLE_AUDIO_ENABLED
    HCI_ISO_PREAMBLE_SIZE,
#endif
};

/* H4 Rx States */
typedef enum {
    H4_RX_MSGTYPE_ST,
    H4_RX_LEN_ST,
    H4_RX_DATA_ST,
    H4_RX_IGNORE_ST
} tHCI_H4_RCV_STATE;
typedef struct
{
    unsigned short          event;
    unsigned short          len;
    unsigned short          offset;
    unsigned short          layer_specific;
    unsigned char           data[];
} HC_BT_HDR;

#define BT_HC_HDR_SIZE (sizeof(HC_BT_HDR))

typedef struct
{
    HC_BT_HDR *p_rcv_msg;          /* Buffer to hold current rx HCI message */
    unsigned short rcv_len;               /* Size of current incoming message */
    unsigned char rcv_msg_type;           /* Current incoming message type */
    tHCI_H4_RCV_STATE rcv_state;    /* Receive state of current rx message */
    unsigned char preload_count;          /* Count numbers of preload bytes */
    unsigned char preload_buffer[6];      /* HCI_ACL_PREAMBLE_SIZE + 2 */
} tHCI_H4_CB;

static tHCI_H4_CB  h4_pcb = {0};
static tHCI_H4_CB  *p_cb;
uint8_t hci_data_buf[1024];

#define  BT_WAKEUP_PIN      HAL_IOMUX_PIN_P0_1

const struct HAL_IOMUX_PIN_FUNCTION_MAP bt_wakeup_pin_config = {
    BT_WAKEUP_PIN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE
};


int bt_notify_bridge_data(uint32_t msg)
{
    int nRet = 0;
    if(osMessageGetSpace(uart_queue_msg_id)>5)
    {
        nRet = osMessagePut(uart_queue_msg_id, msg, 0);
    }
    return nRet;

}


void bt_wakeup_irq_handler(enum HAL_GPIO_PIN_T pin)
{
    
    struct HAL_GPIO_IRQ_CFG_T gpiocfg;
    union HAL_UART_IRQ_T mask;
    mask.reg = 0;
    mask.BE = 1;
    mask.FE = 1;
    mask.OE = 1;
    mask.PE = 1;
    mask.RT = 1;    
    uint8_t io_val = hal_gpio_pin_get_val(pin);
    TRACE(1,"bt wake up irq  0x%x", io_val);
    if(io_val == 1)
    {
        uart_thread_sleep_en = false;
        hal_uart_dma_recv_mask(btc_uart, uart_rx_data_p, BT_UART_BRIDGE_BUF_LEN, NULL, NULL,&mask);
        
    }
    else
    {
        uart_thread_sleep_en = true;
        hal_uart_stop_dma_recv(btc_uart);
    }
    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = true;
    gpiocfg.irq_polarity = io_val?
        HAL_GPIO_IRQ_POLARITY_LOW_FALLING : HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpiocfg.irq_handler = bt_wakeup_irq_handler;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE;
    hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)bt_wakeup_pin_config.pin, &gpiocfg);
    bt_notify_bridge_data(0xfe);
}


void bt_wakeup_init(void)
{
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&bt_wakeup_pin_config, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)bt_wakeup_pin_config.pin, HAL_GPIO_DIR_IN, 1);

    struct HAL_GPIO_IRQ_CFG_T gpiocfg;

    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = true;
    gpiocfg.irq_polarity =  hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)bt_wakeup_pin_config.pin)?
        HAL_GPIO_IRQ_POLARITY_LOW_FALLING : HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpiocfg.irq_handler = bt_wakeup_irq_handler;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE;
    hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)bt_wakeup_pin_config.pin, &gpiocfg);

}






unsigned short  hci_h4_receive_data( const uint8_t *buf, uint32_t size)
{
  //  int8_t ret = 0;
  //  static unsigned short conn;
    static unsigned char *p_buf;
    static unsigned char temp_buf[64];

    uint32_t bytes_read = 0;
    unsigned short    msg_len = 0, len = 0;
    unsigned char     msg_received = 0, byte = 0;
    POSSIBLY_UNUSED unsigned char     donot_free = 0;
 //   uint32_t cnt = 0;

    msg_received = false;

    p_cb = &h4_pcb;

    bytes_read = 0;

    while (bytes_read < size)
    {

        msg_received = false;
        byte = buf[bytes_read];

        switch (p_cb->rcv_state)
        {
            case H4_RX_MSGTYPE_ST:
            #if BLE_AUDIO_ENABLED
                if(byte < HCI_COMMAND_DATA_PACKET || byte > HCI_PACKET_TYPE_MAX)
            #else
                if(byte < HCI_COMMAND_DATA_PACKET || byte > HCI_EVENT_PACKET)
            #endif
                {
                    TRACE(1,"wrong type 0x%x, Ignore", byte);
                    ++bytes_read;
                    return bytes_read;
                }

                /* Initialize rx parameters */
                p_cb->rcv_msg_type = byte;
                p_cb->rcv_len = hci_preamble_table[byte-1];
                memset(p_cb->preload_buffer, 0, 6);
                p_cb->preload_count = 0;
                p_cb->p_rcv_msg = NULL;
                p_cb->rcv_state = H4_RX_LEN_ST; /* Next, wait for length to come */
                p_cb->preload_buffer[p_cb->preload_count] = p_cb->rcv_msg_type;
                p_cb->preload_count++;
                ++bytes_read;
                break;

            case H4_RX_LEN_ST:
                /* Receiving preamble */
                p_cb->preload_buffer[p_cb->preload_count++] = byte;
                p_cb->rcv_len--;

                ++bytes_read;

                /* Check if we received entire preamble yet */
                if (p_cb->rcv_len == 0)
                {
                    if (p_cb->rcv_msg_type == HCI_ACL_DATA_PACKET)
                    {
                        /* ACL data lengths are 16-bits */
                        msg_len = p_cb->preload_buffer[4];
                        msg_len = (msg_len << 8) + p_cb->preload_buffer[3];
                    }
                    #if BLE_AUDIO_ENABLED
                    else if(p_cb->rcv_msg_type == HCI_ISO_DATA_PACKET)
                    {
                        /* iso data lengths are 14-bits */
                        msg_len = p_cb->preload_buffer[4] & 0x3f;
                        msg_len = (msg_len << 8) + p_cb->preload_buffer[3];
                    }
                    #endif
                    else
                    {
                        /* other type */
                        msg_len = byte;
                    }
#if 0                    
                    #if BLE_AUDIO_ENABLED
                    if (p_cb->rcv_msg_type == HCI_ACL_DATA_PACKET || p_cb->rcv_msg_type == HCI_SCO_DATA_PACKET
                        || p_cb->rcv_msg_type == HCI_ISO_DATA_PACKET)
                    #else
                    if (p_cb->rcv_msg_type == HCI_ACL_DATA_PACKET || p_cb->rcv_msg_type == HCI_SCO_DATA_PACKET)
                    #endif
                    {
                        conn = p_cb->preload_buffer[0] | (p_cb->preload_buffer[1] << 8);
                    }
                    else
                    {
                        conn = 0;
                    }
#endif
                    p_cb->rcv_len = msg_len;

                    p_cb->p_rcv_msg = (HC_BT_HDR*)&temp_buf;

                    if(1)// (p_cb->rcv_msg_type == HCI_EVENT_PACKET)
                    {
                        p_cb->p_rcv_msg->len = p_cb->preload_count;
                    }
                    else
                    {
                        p_cb->p_rcv_msg->len = 0;
                    }
                  //  len = msg_len + p_cb->p_rcv_msg->len;

                    /* Initialize buffer with preloaded data */
                    p_cb->p_rcv_msg->offset = 0;
                    p_cb->p_rcv_msg->layer_specific = 0;
#if 0                    
                    do
                    {
                        BESHCI_LOCK_TX();
                        p_buf = NULL;
                        hci_buff = NULL;
                        if(p_cb->rcv_msg_type == HCI_EVENT_PACKET) {
                            ret = hci_buff_alloc(HBT_EVENT, &hci_buff);
                        }
                        else if (p_cb->rcv_msg_type == HCI_ACL_PACKET) {
                            ret = hci_buff_alloc(HBT_RX_ACL, &hci_buff);
                        }
                        else if (p_cb->rcv_msg_type == HCI_SCO_PACKET) {
                            ret = hci_buff_alloc(HBT_RX_SCO, &hci_buff);
                        }
                        #if BLE_AUDIO_ENABLED
                        else if (p_cb->rcv_msg_type == HCI_ISO_PACKET) {
                            ret = hci_buff_alloc(HBT_RX_ISO, &hci_buff);
                        }
                        #endif
                        if (ret == SUCCESS) {
                            p_buf =hci_buff->data;
                        }
                        BESHCI_UNLOCK_TX();

                        if (p_buf == NULL)
                        {
                            osDelay(1);
                        }
                    }
                    while(p_buf == NULL && ++cnt<BT_THREAD_BUFFER_RETRY_CNT);
#endif
                    p_buf = hci_data_buf;
#if 0
                    if (p_buf == NULL)
                    {
                        hci_buff_print_statistic();
                        if(p_cb->rcv_msg_type == HCI_EVENT_PACKET)
                        {
                            TRACE(0,"NO EVENT BUFF");
                            ASSERT(0, "hci_h4_receive_msg type:%d cnt=%d len=%d", p_cb->rcv_msg_type, cnt, len);
                        }
                        else if(p_cb->rcv_msg_type == HCI_ACL_DATA_PACKET)
                        {
                            TRACE(0,"NO ACL BUFF");
                            ASSERT(0, "hci_h4_receive_msg type:%d cnt=%d len=%d", p_cb->rcv_msg_type, cnt, len);
                        }
                        else if(p_cb->rcv_msg_type == HCI_SCO_DATA_PACKET)
                        {
                            TRACE(0,"NO SCO BUFF");
                            //ASSERT(0, "hci_h4_receive_msg type:%d", p_cb->rcv_msg_type, cnt);
                            p_cb->p_rcv_msg = NULL;
                            //TRACE(3,"bytes_read=%x,size=%x,p_cb->rcv_len=%x\n",bytes_read,size,p_cb->rcv_len);
                        }
                        #if BLE_AUDIO_ENABLED
                        else if(p_cb->rcv_msg_type == HCI_ISO_DATA_PACKET)
                        {
                            TRACE(0,"NO ISO BUFF");
                            p_cb->p_rcv_msg = NULL;
                        }
                        #endif
                    }
                    else
#endif                        
                    {
                        if (p_cb->p_rcv_msg->len)
                        {
                            memcpy(p_buf, p_cb->preload_buffer, p_cb->p_rcv_msg->len);
                        }
                    }

                    if (p_cb->p_rcv_msg == NULL)
                    {
                        /* Unable to acquire message buffer. */
                        if (msg_len == 0)
                        {
                            /* Wait for next message */
                            p_cb->rcv_state = H4_RX_MSGTYPE_ST;
                        }
                        else
                        {
                            /* Ignore rest of the packet */
                            p_cb->rcv_state = H4_RX_IGNORE_ST;
                            TRACE(0," p_cb->rcv_state = H4_RX_IGNORE_ST\n");

                        }
                        break;
                    }

                    /* Message length is valid */
                    if (msg_len)
                    {
                        /* Read rest of message */
                        p_cb->rcv_state = H4_RX_DATA_ST;
                    }
                    else
                    {
                        msg_received = true;
                        /* Next, wait for next message */
                        p_cb->rcv_state = H4_RX_MSGTYPE_ST;
                    }
                }
                break;

            case H4_RX_DATA_ST:
                /* Read in the rest of the message */
                *(p_buf + p_cb->p_rcv_msg->len) = byte;
                p_cb->p_rcv_msg->len += 1;
                p_cb->rcv_len -= 1;
                ++bytes_read;

                if (p_cb->rcv_len > 0)
                {
                    /* Read in the rest of the message */
                    len = size - bytes_read;
                    if(len > p_cb->rcv_len)
                        len = p_cb->rcv_len;

                    memcpy(p_buf + p_cb->p_rcv_msg->len,
                           buf + bytes_read, len);
                    p_cb->p_rcv_msg->len += len;
                    p_cb->rcv_len -= len;
                    bytes_read += len;
                }

                /* Check if we read in entire message yet */
                if (p_cb->rcv_len == 0)
                {
                    msg_received = true;
                    /* Next, wait for next message */
                    p_cb->rcv_state = H4_RX_MSGTYPE_ST;
                }
                break;

            case H4_RX_IGNORE_ST:
                /* Ignore reset of packet */
                p_cb->rcv_len--;
                ++bytes_read;
                // TRACE(0," H4_RX_IGNORE_ST\n");
                /* Check if we read in entire message yet */
                if (p_cb->rcv_len == 0)
                {
                    /* Next, wait for next message */
                    p_cb->rcv_state = H4_RX_MSGTYPE_ST;
                }
                break;
        }

        /* If we received entire message, then send it to the task */
        if (msg_received)
        {
    //        BESHCI_LOCK_TX();

     //       HB_HANDLE(hci_buff)   = conn;
   //         HB_DATA_LEN(hci_buff) = p_cb->p_rcv_msg->len;
    //        hci_rx_data_ind(hci_buff);
//            BESHCI_UNLOCK_TX();
            int nRet = 0;
            uint32_t lock;

            lock = int_lock();
            nRet = EnCQueue(&uart_rx_queue, (unsigned char *)&p_cb->p_rcv_msg->len, 4);
            nRet = EnCQueue(&uart_rx_queue, (unsigned char *)p_buf, p_cb->p_rcv_msg->len);
            int_unlock(lock);
            BT_DRV_TRACE(2,"uart rx en queue len %d %x",p_cb->p_rcv_msg->len,*(uint32_t *)p_buf);
            if(nRet != CQ_OK)
            {
                BT_DRV_TRACE(2,"uart rx en queue len error ret=%d",nRet);
            }        
            nRet = bt_notify_bridge_data(UART_RX_MSG_FLAG|p_cb->p_rcv_msg->len);
            ASSERT(nRet == osOK, "uart_queue_msg_id message queue overflow :%d",nRet)
            
            p_cb->p_rcv_msg = NULL;
        }

    }

    return bytes_read;
}







static void uart_rx(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
//    int nRet = 0;
    unsigned char *data_p = curr_uart_rx_p;
    if(curr_uart_rx_p == uart_rx_data_p)
        curr_uart_rx_p = uart_rx_data_p1;
    else 
        curr_uart_rx_p = uart_rx_data_p;
    union HAL_UART_IRQ_T mask;
    uint16_t processed=0;
    mask.reg = 0;
    mask.BE = 1;
    mask.FE = 1;
    mask.OE = 1;
    mask.PE = 1;
    mask.RT = 1;
    hal_uart_dma_recv_mask(btc_uart, curr_uart_rx_p, BT_UART_BRIDGE_BUF_LEN, NULL, NULL,&mask);
    
    if (dma_error) {
        BT_DRV_TRACE(1,"uart_rx dma error: xfer_size=%d", xfer_size);
        uart_rx_len = 0;
    } else if (status.BE || status.FE || status.OE || status.PE) {
        BT_DRV_TRACE(2,"uart_rx uart error: xfer_size=%d, status=0x%08x", xfer_size, status.reg);
        uart_rx_len = 0;
    } else {
        uart_rx_len = xfer_size;
        BT_DRV_TRACE(3,"uart rx  len %x buf=%x",uart_rx_len,*(int32_t *)data_p);
        while(uart_rx_len>0)
        {
            processed = hci_h4_receive_data(data_p,uart_rx_len);
            uart_rx_len -=processed;
            data_p +=processed;
            BT_DRV_TRACE(3,"uart rx  processed=%d uart_rx_len = %d",processed,uart_rx_len);
        }
        
#if 0        
        nRet = EnCQueue(&uart_rx_queue, (unsigned char *)&uart_rx_len, 4);
        if(nRet != CQ_OK)
        {
            BT_DRV_TRACE(2,"uart rx en queue len error ret=%d",nRet);
        }        
        nRet = EnCQueue(&uart_rx_queue, (unsigned char *)uart_rx_data_p, uart_rx_len);
        if(nRet != CQ_OK)
        {
            BT_DRV_TRACE(2,"uart rx en queue error ret=%d",nRet);
        }
        BT_DRV_TRACE(2,"uart rx en queue len =%d",uart_rx_len);
#endif        
        
    }
    
 //   uart_rx_done = true;
}

static void uart_tx(uint32_t xfer_size, int dma_error)
{
    if (dma_error) {
        BT_DRV_TRACE(1,"uart_tx dma error: xfer_size=%d", xfer_size);
    }
    BT_DRV_TRACE(1,"uart_tx dma done=%d", xfer_size);
    bt_assert_send = false;
    uart_tx_done = true;
}


static unsigned int bt_rx(const unsigned char *data, unsigned int len)
{
//    int sRet = 0;
    unsigned int processed = len;
    int nRet = 0;


    hal_intersys_stop_recv(btc_intersys);
    if (bt_rx_len + processed > BT_UART_BRIDGE_BUF_LEN) {
        BT_DRV_TRACE(3,"bt_rx data too long: bt_rx_len=%d, len=%d, limit=%d", bt_rx_len, processed, BT_UART_BRIDGE_BUF_LEN);
    //    processed = BT_UART_BRIDGE_BUF_LEN-bt_rx_len;
    }
    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)&processed, 4);
    if(nRet != CQ_OK)
    {
        BT_DRV_TRACE(2,"uart tx en queue len error ret=%d",nRet);
    }

    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)data, len);
    if(nRet != CQ_OK)
    {
        BT_DRV_TRACE(2,"uart tx en queue error ret=%d",nRet);
    }
    BT_DRV_TRACE(2,"uart tx en queue len =%d",len);
    
    nRet =  bt_notify_bridge_data(len);
    ASSERT(nRet == osOK, "uart_queue_msg_id message queue overflow :%d",nRet)
    hal_intersys_start_recv(btc_intersys);
    
    return len;
}

uint8_t bridge_init_done = false;
void uart_send_data_teset(void)
{
    if(bridge_init_done == false)
    {
        return;
    }
    if(bt_rx_done == false)
    {
        *(uint32_t *)bt_rx_data_p = 0x00011005; 
        bt_rx_len =4;
        bt_rx_done= true;
    }
}

static void bt_tx(const unsigned char *data, unsigned int len)
{
    bt_tx_done = true;
}



void bt_uart_debug_send(unsigned char *data, unsigned int len) 
{
    int nRet = 0;
    uint32_t lock;
    uint8_t log_buf_header[] = {0x04,0xff,0x00,0x80};
    uint32_t pkt_len = len+ sizeof(log_buf_header);
    log_buf_header[2] = len+1; ///evt length
    lock = int_lock();
    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)&pkt_len, 4);
    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)log_buf_header, sizeof(log_buf_header));
    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)data, len);
    int_unlock(lock);
    
    if(nRet != CQ_OK)
    {
        BT_DRV_TRACE(2,"debug tx en queue error ret=%d",nRet);
    }
    BT_DRV_TRACE(2,"debug tx en queue len =%d",pkt_len);
    
    nRet =  bt_notify_bridge_data(pkt_len);
    osDelay(MS_TO_TICKS(5));
        
}


void bt_uart_event_send(unsigned char *data, unsigned int len) 
{
    int nRet = 0;
    uint32_t lock;
    uint32_t pkt_len = len;
    lock = int_lock();
    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)&pkt_len, 4);
    int_unlock(lock);
    if(nRet != CQ_OK)
    {
        BT_DRV_TRACE(2,"evt tx en queue len error ret=%d",nRet);
    }
    lock = int_lock();
    nRet = EnCQueue(&uart_tx_queue, (unsigned char *)data, len);
    int_unlock(lock);
    
    if(nRet != CQ_OK)
    {
        BT_DRV_TRACE(2,"evt tx en queue error ret=%d",nRet);
    }
    BT_DRV_TRACE(2,"evt tx en queue len =%d",pkt_len);
    
    nRet =  bt_notify_bridge_data(pkt_len);
//    osDelay(MS_TO_TICKS(5));
        
}




uint32_t fw_version = 0x21050800;
#define BT_VENDOR_RD_FW_VERSION_CMD_OPCODE   0xfd00
#define BT_VENDOR_SET_FW_INFO_CMD_OPCODE      0xfd01
#define BT_VENDOR_SET_FW_DATA_CMD_OPCODE   0xfd02
#define BT_VENDOR_SET_FW_CMP_CMD_OPCODE   0xfd03
//#define BT_VENDOR_RD_FW_VERSION_CMD_OPCODE   0xfd00



bool uart_rxdata_process(uint8_t *data,uint16_t len)
{
    bool ret=true;
    uint16_t  cmd_opcode=0;
    if(*data == 0x01  )
    {
        if( len>=4)
        {
            cmd_opcode = data[1]|(data[2]<<8);
        }
    }
    switch(cmd_opcode)
    {
        case BT_VENDOR_RD_FW_VERSION_CMD_OPCODE:
            {
                uint8_t evt_buf[11]={0x04,0x0e,0x08,0x5,0x00,0xfd,0x00,0x00,0x00,0x00,0x00};
                evt_buf[7] = fw_version&0xff;
                evt_buf[8] = (fw_version>>8)&0xff;
                evt_buf[9] = (fw_version>>16)&0xff;
                evt_buf[10] = (fw_version>>24)&0xff;
                bt_uart_event_send(evt_buf,sizeof(evt_buf));
                ret = false;
            }
            break;
        case BT_VENDOR_SET_FW_INFO_CMD_OPCODE:
            
            break;
        case BT_VENDOR_SET_FW_DATA_CMD_OPCODE:
            break;
        case BT_VENDOR_SET_FW_CMP_CMD_OPCODE:
            break;
    }

    return ret;
}

uint8_t uart_tx_buf[1024];
uint8_t bt_tx_buf[1024];

void btdrv_uart_bridge_btc(void)
{
    int ret;
    union HAL_UART_IRQ_T mask;
    osEvent  evt;
    uint32_t msg=0;
    uint32_t uart_tx_q_len;
    uint32_t uart_rx_q_len;
    uint32_t lock;
    uint32_t temp_len;

    
    syspool_init();

    syspool_get_buff(&uart_rx_data_p, BT_UART_BRIDGE_BUF_LEN);
    syspool_get_buff(&uart_rx_data_p1, BT_UART_BRIDGE_BUF_LEN);
    
    syspool_get_buff(&bt_rx_data_p, BT_UART_BRIDGE_BUF_LEN);

    if (btc_uart == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
        hal_iomux_set_uart1();
        hal_trace_switch(HAL_TRACE_TRANSPORT_UART1);
    } else {
        hal_iomux_set_uart1();
    //    hal_trace_switch(HAL_TRACE_TRANSPORT_UART0);
     //   hal_iomux_set_uart0();
    }
    hal_cmu_pll_enable(HAL_CMU_PLL_AUD,HAL_CMU_PLL_USER_AUD);
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
    
    hal_sysfreq_req(HAL_SYSFREQ_USER_BT,HAL_CMU_FREQ_104M);
    ret = hal_uart_open(btc_uart, &uart_cfg);
    if (ret) {
        BT_DRV_TRACE(0,"Failed to open uart");
        return;
    }

    hal_uart_irq_set_dma_handler(btc_uart, uart_rx, uart_tx);
    mask.reg = 0;
    mask.BE = 1;
    mask.FE = 1;
    mask.OE = 1;
    mask.PE = 1;
    mask.RT = 1;
    curr_uart_rx_p = uart_rx_data_p;
    hal_uart_dma_recv_mask(btc_uart, uart_rx_data_p, BT_UART_BRIDGE_BUF_LEN, NULL, NULL,&mask);
    InitCQueue(&uart_rx_queue, UART_RX_BUF_MAX, (unsigned char *)&uart_rx_queue_buf);
    InitCQueue(&uart_tx_queue, UART_TX_BUF_MAX, (unsigned char *)&uart_tx_queue_buf);
  //  InitCQueue(bt_tx_queue, UART_RX_BUF_MAX, (unsigned char *)&bt_tx_queue_buf);
    
    uart_bridge_thread_id = osThreadGetId();
    uart_queue_msg_id =  osMessageCreate(osMessageQ(uart_queue_msg), NULL);
    if (uart_queue_msg_id == NULL)
    {
        TRACE(0,"Failed to Create uart_rx_queue_id");
    }
    ret = hal_intersys_open(btc_intersys, HAL_INTERSYS_MSG_HCI, bt_rx, bt_tx, false);
    if (ret) {
        BT_DRV_TRACE(0,"Failed to open intersys");
        return;
    }
    bt_wakeup_init();
    hal_intersys_start_recv(btc_intersys);
    BT_DRV_TRACE(0,"Enter bridge mode");
    bridge_init_done= true;
    bt_tx_done = true;
    uart_tx_done = true;
    while (1) {
        ////sleep only enable when there is no uart transfer for 4s 
        if(uart_thread_sleep_en == true)
        {
            hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_32K);
        }
        evt = osMessageGet(uart_queue_msg_id, osWaitForever);
        hal_sysfreq_req(HAL_SYSFREQ_USER_BT, HAL_CMU_FREQ_104M);
        if (evt.status == osEventMessage)
        {
            msg = evt.value.v;
            BT_DRV_TRACE(0,"msg =%x",msg);
        }
#if 0
        if(msg == 0xfd) ///error check
        {
            if(bt_drv_error_check_handler())
            {
            //    osTimerStop(bt_error_check_timer_id);
                bt_drv_reg_op_crash_dump_2_uart();
                bt_drv_reg_op_crash_dump();
            }        
        }
#endif        
        uart_tx_q_len = LengthOfCQueue(&uart_tx_queue);
        uart_rx_q_len = LengthOfCQueue(&uart_rx_queue);
        BT_DRV_TRACE(2,"uart tx q len=%d rx q len =%d uart_tx_done=%x bt_tx_done=%x",
            uart_tx_q_len,uart_rx_q_len,uart_tx_done,bt_tx_done);
        if(uart_tx_q_len)
        {
            //uart tx is idle  we can send data to uart
            if (uart_tx_done) 
            {
                lock = int_lock();
                ret = DeCQueue(&uart_tx_queue,(uint8_t *)&temp_len,4);
                if(ret != CQ_OK)
                {
                    BT_DRV_TRACE(2,"uart tx queue deq len error ret=%d",ret);
                }           
                ret = DeCQueue(&uart_tx_queue,(uint8_t *)&uart_tx_buf,temp_len);
                if(ret != CQ_OK)
                {
                    BT_DRV_TRACE(2,"uart tx queue deq error ret=%d",ret);
                }     
                int_unlock(lock);
                BT_DRV_TRACE(2,"TX:=%d",temp_len);
                DUMP8("%02x ",uart_tx_buf,temp_len);
                uart_tx_done = false;
                uart_tx_time = hal_sys_timer_get();
                int state = hal_uart_dma_send(btc_uart, uart_tx_buf, temp_len, NULL, NULL);
                BT_DRV_TRACE(0,"uart send %d",state);     
            }
        }

        if(uart_rx_q_len)
        {
            ///intersys is send done  can send next data
            if(bt_tx_done)
            {
                lock = int_lock();
                ret = DeCQueue(&uart_rx_queue,(uint8_t *)&temp_len,4);
                if(ret != CQ_OK)
                {
                    BT_DRV_TRACE(2,"uart rx queue deq len error ret=%d",ret);
                }           
                ret = DeCQueue(&uart_rx_queue,(uint8_t *)&bt_tx_buf,temp_len);
                if(ret != CQ_OK)
                {
                    BT_DRV_TRACE(2,"uart rx queue deq error ret=%d",ret);
                }     
                int_unlock(lock);
                BT_DRV_TRACE(2,"RX:=%d",temp_len);
                DUMP8("%02x ",bt_tx_buf,temp_len);
                if(uart_rxdata_process(bt_tx_buf,temp_len))
                {
                    bt_tx_done = false;
                    bt_tx_time = hal_sys_timer_get();
                    hal_intersys_send(btc_intersys, HAL_INTERSYS_MSG_HCI, bt_tx_buf, temp_len);
                }
            }
        }
        uart_tx_q_len = LengthOfCQueue(&uart_tx_queue);
        uart_rx_q_len = LengthOfCQueue(&uart_rx_queue);

        
        if(uart_tx_q_len>0 || uart_rx_q_len>0)
        {
            bool is_notify=false;
            if(uart_rx_q_len >0 && (hal_sys_timer_get()-bt_tx_time)<MS_TO_TICKS(100))
            {
                is_notify = true;
            }
            else if(uart_tx_q_len >0 && (hal_sys_timer_get()-uart_tx_time)<MS_TO_TICKS(1000))
            {
                is_notify = true;
            }
            if(is_notify && osMessageGetSpace(uart_queue_msg_id)>39)
            {
                osMessagePut(uart_queue_msg_id, 0xff, 0);
            }
        }

    }
}

#endif

