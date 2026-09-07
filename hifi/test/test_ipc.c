#include "hal_trace.h"
#include <stdbool.h>
#include "hal_ipc.h"

void test_delay(int ms);

static uint32_t rx_irq_handler_cnt = 0;
static uint32_t tx_irq_handler_cnt = 0;

void ipc_tester_rx_irq_handler(enum HAL_IPC_CORE_TYPE_T core, enum HAL_IPC_SUB_ID_T id)
{
    TRACE(0, "sys2mcu rx_irq_handler core:%d id:%d cnt:%d", core, id, rx_irq_handler_cnt);
    rx_irq_handler_cnt++;

}
void ipc_tester_tx_irq_handler(enum HAL_IPC_CORE_TYPE_T core, enum HAL_IPC_SUB_ID_T id)
{
    TRACE(0, "sys2mcu tx_irq_handler core:%d id:%d cnt:%d", core, id, tx_irq_handler_cnt);
    tx_irq_handler_cnt++;
}

static uint32_t btc_rx_irq_handler_cnt = 0;
static uint32_t btc_tx_irq_handler_cnt = 0;

void ipc_tester_btc_rx_irq_handler(enum HAL_IPC_CORE_TYPE_T core, enum HAL_IPC_SUB_ID_T id)
{
    TRACE(0, "sys2btc rx_irq_handler core:%d id:%d cnt:%d", core, id, btc_rx_irq_handler_cnt);
    btc_rx_irq_handler_cnt++;

}
void ipc_tester_btc_tx_irq_handler(enum HAL_IPC_CORE_TYPE_T core, enum HAL_IPC_SUB_ID_T id)
{
    TRACE(0, "sys2btc tx_irq_handler core:%d id:%d cnt:%d", core, id, btc_tx_irq_handler_cnt);
    btc_tx_irq_handler_cnt++;
}

void ipc_tester(void)
{
    struct HAL_IPC_IRQ_CB_T irq_cb;

    irq_cb.manual_rx_handler = NULL;
    irq_cb.manual_tx_handler = NULL;
    irq_cb.rx_handler = ipc_tester_rx_irq_handler;
    irq_cb.tx_handler = ipc_tester_tx_irq_handler;

    rx_irq_handler_cnt = 0;
    tx_irq_handler_cnt = 0;
    hal_ipc_open(HAL_IPC_CORE_AP_SYS, HAL_IPC_SUB_ID_0, irq_cb);

    
    irq_cb.manual_rx_handler = NULL;
    irq_cb.manual_tx_handler = NULL;
    irq_cb.rx_handler = ipc_tester_btc_rx_irq_handler;
    irq_cb.tx_handler = ipc_tester_btc_tx_irq_handler;
    btc_rx_irq_handler_cnt = 0;
    btc_tx_irq_handler_cnt = 0;
    hal_ipc_open(HAL_IPC_CORE_BT_SYS, HAL_IPC_SUB_ID_0, irq_cb);
    while(1){
        TRACE(0, "sys2mcu interrupt peer");
        hal_ipc_interrupt_core(HAL_IPC_CORE_AP_SYS, HAL_IPC_SUB_ID_0);
        test_delay(1000);
        //hal_ipc_interrupt_core(HAL_IPC_CORE_BT_SYS, HAL_IPC_SUB_ID_0);
        //test_delay(2500);
    }
}
uint8_t bt_access_memory[1024];
#define DIGITAL_REG(a)                        (*(volatile uint32_t *)(a))
uint8_t test_cnt = 55;
void ipc_btc2sys_tester(void)
{
    struct HAL_IPC_IRQ_CB_T irq_cb;

    irq_cb.manual_rx_handler = NULL;
    irq_cb.manual_tx_handler = NULL;
    irq_cb.rx_handler = ipc_tester_btc_rx_irq_handler;
    irq_cb.tx_handler = ipc_tester_btc_tx_irq_handler;
    btc_rx_irq_handler_cnt = 0;
    btc_tx_irq_handler_cnt = 0;
    test_delay(3000);
    hal_ipc_open(HAL_IPC_CORE_BT_SYS, HAL_IPC_SUB_ID_0, irq_cb);
    while(1){
        TRACE(0, "alive bt_access_memory:%p buff_p:%08x", bt_access_memory, *(uint32_t *)bt_access_memory);
//        hal_ipc_interrupt_core(HAL_IPC_CORE_AP_SYS, HAL_IPC_SUB_ID_0);
        test_delay(5000);
        TRACE(0, "alive bt_access_memory:%p buff_p:%08x", bt_access_memory, *(uint32_t *)bt_access_memory);
        DUMP8("%02x ", bt_access_memory, 12);
        DIGITAL_REG(0xc00060d4) = 0xaabbcc00|test_cnt;
        test_cnt++;

        hal_ipc_interrupt_core(HAL_IPC_CORE_BT_SYS, HAL_IPC_SUB_ID_0);
        //test_delay(2500);
    }

    ///
    //btc2sys dataind   : d0330050/54 [18]  //mask 50000140/144 [4]
    //btc2sys datadone  : 50000140/144[ 0]  //mask 50000140/144 [6]
    //btc2sys dataind1  : d0330050/54 [19]  //mask 50000140/144 [5]
    //btc2sys datadone1 : 50000140/144[ 1]  //mask 50000140/144 [7]
    //sys2btc dataind   : 50000140/144[ 2]  //mask d03300a0/a4  [18]
    //sys2btc datadone  : d0330050/54 [16]  //mask d03300a0/a4  [16]
    //sys2btc dataind1  : 50000140/144[03]  //mask d03300a0/a4  [19]
    //sys2btc datadone1 : d0330050/54 [17]  //mask d03300a0/a4  [17]
    //jtag trigger rx callback
    //w4 0xd0330050 0x00040000
    //jtag tirgger tx callback
    //w4 0x50000140 0x00000004   ///trigger send to btc
    //w4 0x50000144 0x00000004   ///clear send to btc, trigger tx callback

}

