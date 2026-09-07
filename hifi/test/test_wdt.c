/*    hw watchdog test    */
#include "test.h"
#include "hal_wdt.h"
#include "dsp_irqc.h"
#include "stdio.h"

static void cbWdt(enum HAL_WDT_ID_T id, enum HAL_WDT_EVENT_T event){
    //TRACE(0, "%s(%d,%d)\n",__FUNCTION__,id,event);
    while(1);
}
void test_watchdog(void)
{
    int second = 10;
    TRACE(0, "watchdog\n");
    hal_wdt_stop(HAL_WDT_ID_0);
    hal_wdt_set_timeout(HAL_WDT_ID_0, second);
    hal_wdt_set_irq_callback(HAL_WDT_ID_0,cbWdt);
    hal_wdt_start(HAL_WDT_ID_0);
    int cnt=0;
    //0x40080018[13]->0:Unbind dsp wdt from AON WDT
    //DIGITAL_REG(0x40080018)&=~(1<<13);//0x2000
    //
    TRACE(0, "watchdog start:%ds\n",second);
    while(++cnt){
        TRACE(0, "%ds\n",cnt);
        dsp_irqc_print();
        /*if(cnt==5){
            TRACE(0, "watchdog ping at:5s\n");
            hal_wdt_ping(HAL_WDT_ID_0);
        }*/
        //
        test_delay(1000);
    }
}


