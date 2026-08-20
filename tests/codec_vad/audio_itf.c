#include "cmsis.h"
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "audio_itf.h"

void i2s_clock_enable(uint8_t on)
{
    if (on) {
#ifdef USE_PLL
        pll_i2s_enable(true);
        hal_cmu_pll_enable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_AUD);
        hal_cmu_audio_resample_disable();
#else
#if defined(CHIP_BEST3005)
        hal_cmu_audio_26m_x4_enable(CMU_AUD_26M_X4_USER_I2S);
#endif
//        hal_cmu_audio_resample_disable();
#endif
    } else {
#ifdef USE_PLL
        pll_i2s_enable(false);
        hal_cmu_pll_disable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_AUD);
        hal_cmu_audio_resample_enable();
#else
#if defined(CHIP_BEST3005)
        hal_cmu_audio_26m_x4_disable(CMU_AUD_26M_X4_USER_I2S);
#endif
        hal_cmu_audio_resample_enable();
#endif
    }
}

void i2s_clock_update_divider(uint32_t div)
{
    hal_cmu_i2s_set_div(HAL_I2S_ID_0, div);
}

void digital_clock_switch_after_anc_off(void)
{
    uint32_t val;

    val = *(volatile uint32_t *)0x40000060;
    val |= (1<<5) | (1<<8);
    *(volatile uint32_t *)0x40000060 = val;
}

void digital_clock_switch(void)
{
    uint32_t val;
#if 1
    /* switch to 13M */
    //step1: OSC_TO_DIG_X4=1
    val = *(volatile uint32_t *)0x4008003c;
    val |= (1<<1);
    *(volatile uint32_t *)0x4008003c = val;

    //step2: SEL_X4_SYS=1, SEL_X4_DIG=1(bit23)
    val = *(volatile uint32_t *)0x40080018;
    val |= ((1<<15) | (1<<23));
    *(volatile uint32_t *)0x40080018 = val;

    __NOP();__NOP();__NOP();__NOP();__NOP();

    //step3: BYPASS_DIV_SYS_ENABLE=1
    val = *(volatile uint32_t *)0x40000060;
    val |= (1<<9);
    *(volatile uint32_t *)0x40000060 = val;

    // step4: SEL_PLL_SYS_ENABLE=1
    __NOP();__NOP();__NOP();__NOP();__NOP();
    val |= (1<<8);
    *(volatile uint32_t *)0x40000060 = val;
#endif

#if 1
    /* switch to 13/2 = 6.5M */

    // RSTN_DIV_SYS_ENABLE = 1
    val = *(volatile uint32_t *)0x40000060;
    val |= (1<<5);
    *(volatile uint32_t *)0x40000060 = val;

    // BYPASS_DIV_SYS_DISABLE = 1
    *(volatile uint32_t *)0x40000064 = (1<<9);
#endif
}

void digital_codec_adc_clock_enable(void)
{
    uint32_t val;

    // enable codec adc clock
    val = *(volatile uint32_t *)0x40300060;
    val &= ~(0x7FF);
    val |= 0x7FF;
    *(volatile uint32_t *)0x40300060 = val;
}

void digital_codec_adc_clock_disable(void)
{
    uint32_t val;

    // disable codec adc clock
    val = *(volatile uint32_t *)0x40300060;
    val &= ~(0x7FF);
    *(volatile uint32_t *)0x40300060 = val;
}

void digital_power_save(void)
{
    uint32_t val;

    // disable codec adc clock
    digital_codec_adc_clock_disable();

    // disable codec dac ch1
    val = *(volatile uint32_t *)0x40300098;
    val &= ~(1<<2);
    *(volatile uint32_t *)0x40300098 = val;

    // disable dcdc0 clock
    *(volatile uint32_t *)0x40080008 = (1<<21);

    // AONCMU: auto clock mode
    val = *(volatile uint32_t *)0x40080048;
    val &= ~(0xFF);
    *(volatile uint32_t *)0x40080048 = val;

    // CMU OCLK: uart1 disable
    //*(volatile uint32_t *)0x40000014 = (1<<15);

    // CMU clock mode: auto mode, manual mode={uart0, uart1, i2s0}
    val = (1<<11) | (1<<12) | (1<<15);
    *(volatile uint32_t *)0x4000001c = val;

    //CMU HCLK disable: [10]:BT AHB bus, [11]: ADMA, [14]: flash, [30]: cache1
    val = (1<<30) | (1<<14) | (1<<10) | (1<<11);
    *(volatile uint32_t *)0x40000004 = val;

    digital_clock_switch();

#if 0//def ANC_APP
    // select digital x2 clock
    *(volatile uint32_t *)0x40080004 = (1<<24);
    val = *(volatile uint32_t *)0x40080018;
    val |= (1<<9);
    *(volatile uint32_t *)0x40080018 = val;
#endif
}

void testloop(void)
{
    uint32_t tick = 0;

    while(1) {
        tick++;
        hal_sys_timer_delay(MS_TO_TICKS(1000));
        TRACE(1,"delay tick=%d", tick);
    }
}

void output_internal_clock(void)
{
    uint32_t val;

    //iomux p15 to func[5]: clk out
    val = *(volatile uint32_t *)0x40086008;
    val &= ~(0xF << 20);
    val |= (5 << 20);
    *(volatile uint32_t *)0x40086008 = val;

    //cmu: enable clock out
    val = *(volatile uint32_t *)0x4008001C;
    val &= ~(3<<1);
    val &= ~(0xF<<3);
    val |= 0x1; //en
    val |= (0<<1); //sel: 0: aon
    val |= (1<<3); //cfg=1: sys clk
    *(volatile uint32_t *)0x4008001C = val;
//    while(1);
}
