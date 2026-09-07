#ifdef __HAL_IPC_SUPPORT__
#include "hal_trace.h"
#include <stdbool.h>
#include "hal_ipc_msg.h"
#include <string.h>
#include CHIP_SPECIFIC_HDR(hal_ipc_mcu2sys)

void test_delay(int ms);

#define DIGITAL_REG(a)                        (*(volatile uint32_t *)(a))
#define DIGITAL_REG_64(a)                        (*(volatile uint64_t *)(a))

#define IPC_MSG_MCU2SYS_MAILBOX_BASE (0x20541000)
#define IPC_MSG_MCU2SYS_MAILBOX_RX_MSG_PTR_LOC (IPC_MSG_MCU2SYS_MAILBOX_BASE + sizeof(struct IPC_MSG_T *) * HAL_IPC_SUB_ID_QTY)

#define IPC_MSG_CONVERT(addr) (uint32_t)((addr))
#define IPC_MSG_PEER_RX_CONVERT(addr, cnt) (uint32_t)(IPC_MSG_CONVERT(addr) + sizeof(struct IPC_MSG_T *) * cnt)

struct HAL_IPC_MSG_T *ipc_msg_mcu2sys_ctx = NULL;

static unsigned int ipc_msg_rx_handler(const void *data, unsigned int len)
{
    TRACE(0, "sys %s len:%d", __func__, len);
    DUMP8("%02x ", data, len);
    return len;
}

static void ipc_msg_tx_handler(const void *data, unsigned int len)
{
    TRACE(0, "sys %s len:%d", __func__, len);
    DUMP8("%02x ", data, len);
}

void memory_test(void)
{
    uint8_t *p = (uint8_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint32_t i = 0;
    while(1){
        for (i=0; i<1024; i++){
            *p = (uint8_t)i;
        }
        TRACE(0, "sys alive!!!");
    }
}

uint8_t u8_test_buf[128];
uint16_t u16_test_buf[128];
uint32_t u32_test_buf[128];

void memory_test2(void)
{
    uint8_t * p = (uint8_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint64_t tmp64 = DIGITAL_REG_64(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint16_t *src_16 = (uint16_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint16_t *dest_16 = u16_test_buf;
    uint32_t *src_32 = (uint32_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint32_t *dest_32 = u32_test_buf;

    TRACE(0, "memory_test2 ptr:%p", p);
    DUMP8("%02x ", &tmp64, 8);
    DUMP8("%02x ", p, 10);
    DUMP16("%04x ", p, 5);
    DUMP32("%08x ", p, 3);
    memcpy(u8_test_buf, p, 8);
    *dest_16 = *src_16;
    dest_16++;
    src_16++;
    *dest_16 = *src_16;

    *dest_32 = *src_32;
    TRACE(0, "u16_test_buf:%p %04x %04x", u16_test_buf, u16_test_buf[0], u16_test_buf[1]);
    TRACE(0, "u32_test_buf:%p %08x", u32_test_buf, u32_test_buf[0]);
    test_delay(1000);
}

uint8_t ipc_shake_patten[] = {0xbb, 0xcc, 0xdd, 0xaa,
                       0x13, 0x14 ,0xbb, 0xcc,
                       0xaa, 0xbb, 0xcc, 0xdd,
                       0xee, 0x99 ,0x88, 0xee};

void memory_test3(void)
{
    uint8_t * p = (uint8_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint16_t *src_16 = (uint16_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint16_t *dest_16 = u16_test_buf;
    uint32_t *src_32 = (uint32_t *)(IPC_MSG_MCU2SYS_MAILBOX_BASE+1024);
    uint32_t *dest_32 = u32_test_buf;

    hal_cmu_simu_set_val(0xabab0000);
    memcpy(u8_test_buf, p, 8);
    if (memcmp(ipc_shake_patten, u8_test_buf, 8)){
        hal_cmu_simu_set_val(0xdeaddead);
    }else{
        hal_cmu_simu_set_val(0xabababab);
    }
    *dest_16 = *src_16;
    dest_16++;
    src_16++;
    *dest_16 = *src_16;
    *dest_32 = *src_32;
    hal_cmu_simu_set_val(0xabab1111);

#if 1
    DUMP8("%02x ", u8_test_buf, 8);
    TRACE(0, "u16_test_buf:%p %04x %04x", u16_test_buf, u16_test_buf[0], u16_test_buf[1]);
    TRACE(0, "u32_test_buf:%p %08x", u32_test_buf, u32_test_buf[0]);
    test_delay(1000);
#endif
}

uint8_t ipc_shake[] = {0xaa, 0x55, 0x11, 0x12, 0x13, 0x14};

void ipc_msg_tester(void)
{

    ipc_msg_mcu2sys_ctx = (struct HAL_IPC_MSG_T *)hal_ipc_msg_ctx_get(HAL_IPC_CORE_AP_SYS);

    ipc_msg_mcu2sys_ctx->hal_op.peer_irq_set = hal_ipc_mcu2sys_peer_irq_set;
    ipc_msg_mcu2sys_ctx->hal_op.local_irq_clear = hal_ipc_mcu2sys_local_irq_clear;
    ipc_msg_mcu2sys_ctx->hal_op.local_irq_mask_set = hal_ipc_mcu2sys_local_irq_mask_set;
    ipc_msg_mcu2sys_ctx->hal_op.local_irq_mask_clr = hal_ipc_mcu2sys_local_irq_mask_clear;
    ipc_msg_mcu2sys_ctx->hal_op.irq_active = hal_ipc_mcu2sys_irq_active;
    ipc_msg_mcu2sys_ctx->hal_op.irq_pending = hal_ipc_mcu2sys_rx_irq_pending;
    ipc_msg_mcu2sys_ctx->hal_op.start_recv = hal_ipc_mcu2sys_start_recv;
    ipc_msg_mcu2sys_ctx->hal_op.stop_recv = hal_ipc_mcu2sys_stop_recv;
    ipc_msg_mcu2sys_ctx->hal_op.open = hal_ipc_mcu2sys_open;
    ipc_msg_mcu2sys_ctx->hal_op.close = hal_ipc_mcu2sys_close;
#if 1
    ipc_msg_mcu2sys_ctx->recv_msg_list_p = (struct IPC_MSG_T **)*(uint32_t *)IPC_MSG_MCU2SYS_MAILBOX_RX_MSG_PTR_LOC;
    ipc_msg_mcu2sys_ctx->send_msg_list_p = (struct IPC_MSG_T **)IPC_MSG_MCU2SYS_MAILBOX_BASE;
#else
    ipc_msg_mcu2sys_ctx->recv_msg_list_p = (struct IPC_MSG_T **)*(uint32_t *)IPC_MSG_PEER_RX_CONVERT(IPC_MSG_MCU2SYS_MAILBOX_BASE, HAL_IPC_SUB_ID_QTY);
    ipc_msg_mcu2sys_ctx->send_msg_list_p = (struct IPC_MSG_T **)IPC_MSG_CONVERT(IPC_MSG_MCU2SYS_MAILBOX_BASE);
#endif
    ipc_msg_mcu2sys_ctx->rx_irq_handler[HAL_IPC_SUB_ID_0] = ipc_msg_rx_handler;
    ipc_msg_mcu2sys_ctx->tx_irq_handler[HAL_IPC_SUB_ID_0] = ipc_msg_tx_handler;
    hal_ipc_msg_open(ipc_msg_mcu2sys_ctx, HAL_IPC_SUB_ID_0, false);
    hal_ipc_msg_start_recv(ipc_msg_mcu2sys_ctx, HAL_IPC_SUB_ID_0);

    TRACE(0,"ipc_msg_tester@sys %08x %08x", IPC_MSG_MCU2SYS_MAILBOX_BASE,
                                        DIGITAL_REG(IPC_MSG_MCU2SYS_MAILBOX_BASE));

    TRACE(0,"ipc_msg_tester@sys %08x %08x", IPC_MSG_MCU2SYS_MAILBOX_RX_MSG_PTR_LOC,
                                        DIGITAL_REG(IPC_MSG_MCU2SYS_MAILBOX_RX_MSG_PTR_LOC));
    int cnt = 0;
    while(1){
        int nRet = hal_ipc_msg_send(ipc_msg_mcu2sys_ctx, HAL_IPC_SUB_ID_0, ipc_shake, sizeof(ipc_shake));
        TRACE(0, "[sys][%d]sys alive nRet = %d", cnt++, nRet);
        test_delay(1000);
    }

}
#endif

