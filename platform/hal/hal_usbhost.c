/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifdef CHIP_HAS_USB

#include "plat_addr_map.h"

#ifdef USB_BASE

#include "reg_usb.h"
#include "hal_usbhost.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_location.h"
#include "string.h"
#include "stdlib.h"
#include "cmsis_nvic.h"
#include "hwtimer_list.h"
#include "pmu.h"
#ifdef CHIP_HAS_USBPHY
#include "usbphy.h"
#endif

#ifndef CHIP_BEST1000
#define CHIP_HAS_USBIF
#endif

#if defined(USB_SPEED_SELF_ADAPT) && !defined(USB_HIGH_SPEED)
#error "USB speed self adapt needs to init as hs mode"
#endif

#ifndef HAL_USBHOST_XFER_RETRY_CNT
#define HAL_USBHOST_XFER_RETRY_CNT              6
#endif

#define MAX_OUT_EP_NUM                          6
#define MAX_CHAN_NUM                            12
#define MAX_EP_NUM                              16

#define MAX_XFER_SIZE                           (USBC_HCTSIZN_XFERSIZE_MASK >> USBC_HCTSIZN_XFERSIZE_SHIFT)
#define MAX_XFER_PKT                            (USBC_HCTSIZN_PKTCNT_MASK >> USBC_HCTSIZN_PKTCNT_SHIFT)

#define HAL_USBC_PHY_FREQ_MHZ                   48
#define HAL_USBC_PHY_FREQ_MHZ_HS                60
#define HAL_USBC_HPRT_WC_MASK                   \
    (USBC_HPRT_PRTSUSP | USBC_HPRT_PRTOVRCURRCHNG | USBC_HPRT_PRTENCHNG | USBC_HPRT_PRTENA | USBC_HPRT_PRTCONNDET)

#define HAL_USBHOST_TIMEOUT_MS                  200
#define HAL_USBHOST_WAIT_HALT_TIMEOUT           MS_TO_TICKS(2)
#define HAL_USBHOST_WAIT_REINIT_TIMEOUT         MS_TO_TICKS(200)

#define USBHOST_TRACE(mask, str, ...)           { if (usbhost_trmask & (1 << mask)) { TRACE(0, str, ##__VA_ARGS__); } }
#define USBHOST_FUNC_ENTRY_TRACE(mask)          { if (usbhost_trmask & (1 << mask)) { FUNC_ENTRY_TRACE(); } }

enum HAL_USBHOST_CHAN_STATE_T {
    HAL_USBHOST_CHAN_IDLE = 0,
    HAL_USBHOST_CHAN_ALLOC,
    HAL_USBHOST_CHAN_INIT,
    HAL_USBHOST_CHAN_XFER,

    HAL_USBHOST_CHAN_STATE_QTY
};

#ifdef USB_SG_DMA
#define USB_BUF_LOC                             SYNC_FLAGS_LOC
#define ALIGNED512                              ALIGNED(512)

#define HAL_USBHOST_CHAN_INT_ERROR_MSK          \
    (USBC_HCINTN_STALL | USBC_HCINTN_XACTERR | USBC_HCINTN_BBLERR | USBC_HCINTN_BNAINTR | USBC_HCINTN_XCS_XACT_ERR | USBC_HCINTN_AHBERR)

#define HAL_USBHOST_XFER_DESC_FLAG_IN           (1 << 1) // Indicates this transfer descriptor is of the IN direction
#define HAL_USBHOST_XFER_DESC_FLAG_SETUP        (1 << 2) // Indicates this transfer descriptor is an OUT setup
#define HAL_USBHOST_XFER_DESC_FLAG_IOC          (1 << 3) // Indicates that will complete irq after this transfer descriptor
#define HAL_USBHOST_XFER_DESC_FLAG_HOC          (1 << 4) // Indicates that the channel will be halted after this transfer descriptor completes
#define HAL_USBHOST_XFER_DESC_FLAG_CONT         (1 << 5) // Indicates that re-enable the channel without modified the buffer

#define HAL_USBC_FRAME_LIST_MEM_ALIGN           (512)

#define SG_MAX_XFER_NONISOC_SIZE                (0x10000)
#define SG_MAX_XFER_ISOC_SIZE                   (1024 * 3)

#define HAL_USBC_FRAME_LIST_NUM                 (32)

#define HAL_USBC_XFER_LIST_NUM_CTRL             (1)
#define HAL_USBC_XFER_LIST_NUM_ISOC             (64)
#define HAL_USBC_XFER_LIST_NUM_BULK             (2) // One descriptor for transfer, one to support an extra zero length packet
#define HAL_USBC_XFER_LIST_NUM_INT              (32)

#ifdef USB_ISO
struct HAL_USBHOST_ISO_CHAN_RESOURCE_T {
    struct HAL_USBHOST_XFER_T iso_xfer[HAL_USBHOST_MAX_ISO_XFER_NUM];
    struct HAL_USBHOST_ISO_XFER_RESULT_T iso_result[HAL_USBC_XFER_LIST_NUM_ISOC];
    enum HAL_USBHOST_CHAN_STATE_T state;
};
#endif

// transfer descriptor defined for SG dma
struct HAL_USBHOST_QTD_T {
    union {
        struct {
            uint32_t xfer_size: 17;
            uint32_t aqtd_offset: 6;
            uint32_t aqtd_valid: 1;
            uint32_t reserved_24: 1;
            uint32_t intr_cplt: 1;
            uint32_t eol: 1;
            uint32_t reserved_27: 1;
            uint32_t rx_status: 2;
            uint32_t reserved_30: 1;
            uint32_t active: 1;
        } in_non_iso;
        struct {
            uint32_t xfer_size: 12;
            uint32_t reserved_12_24: 13;
            uint32_t intr_cplt: 1;
            uint32_t reserved_26_27: 2;
            uint32_t rx_status: 2;
            uint32_t reserved_30: 1;
            uint32_t active: 1;
        } in_iso;
        struct {
            uint32_t xfer_size: 17;
            uint32_t reserved_17_23: 7;
            uint32_t is_setup: 1;
            uint32_t intr_cplt: 1;
            uint32_t eol: 1;
            uint32_t reserved_27: 1;
            uint32_t tx_status: 2;
            uint32_t reserved_30: 1;
            uint32_t active: 1;
        } out_non_iso;
        struct {
            uint32_t xfer_size: 12;
            uint32_t reserved_12_24: 13;
            uint32_t intr_cplt: 1;
            uint32_t eol: 1;
            uint32_t reserved_27: 1;
            uint32_t tx_status: 2;
            uint32_t reserved_30: 1;
            uint32_t active: 1;
        } out_iso;
        uint32_t status_val;
    };
    uint8_t *buffer;
};

struct HAL_USBHOST_TRANSFER_FLAG_T {
    union {
        struct {
            uint32_t data_stg_in: 1;        // Data stage of the control transfer is IN
            uint32_t data_stg_skip: 1;      // Control transfer has no data stage
            uint32_t cur_stg: 2;            // Index of the current stage (e.g., 0 is setup stage, 2 is status stage)
            uint32_t reserved28: 28;
        } ctrl;                             // Control transfer related
        struct {
            uint32_t zero_len_packet: 1;    // Added a zero length packet, so transfer consists of 2 QTDs
            uint32_t reserved31: 31;
        } bulk;                             // Bulk transfer related
        struct {
            uint32_t num_qtds: 8;           // Number of transfer descriptors filled (excluding zero length packet)
            uint32_t zero_len_packet: 1;    // Added a zero length packet, so true number descriptors is num_qtds + 1
            uint32_t reserved23: 23;
        } intr;                             // Interrupt transfer related
        struct {
            uint32_t num_qtds: 8;           // Number of transfer descriptors filled (including NULL descriptors)
            uint32_t last_stop_idx: 8;      // Record the last stop_idx from reg CTD
            uint32_t resource_index: 8;     // The index of globle resource for iso_resource[]
            uint32_t last_xfer_idx: 8;      // Record the index of completed xfer in descriptor_parse_isoc
        } isoc;
        uint32_t val;
    } flags;
};

struct HAL_USBHOST_PERIODIC_SCHED_T {
    uint16_t min_qtd_num;               // the min qtd num in the descriptor_list for isoc
    uint16_t interval;                  // The interval of the endpoint in frames (FS) or microframes (HS)
    struct HAL_USBHOST_XFER_T *xfer;    // the xfer list, there are multiple of interval packets in every xfer
    uint8_t xfer_num;                   // the xfer_list's num
    uint8_t desc_stop_idx[HAL_USBC_XFER_LIST_NUM_ISOC];  // record the last descriptor's idx in every xfer for iso
    uint8_t uframe_mask;                // SCHED_INFO
    bool is_first;                      // the flag that first start_xfer for iso
};
#endif

struct HAL_USBHOST_CHAN_DESC_T {
    enum HAL_USBHOST_CHAN_STATE_T state;
    uint32_t start_xfer_size;
    uint16_t start_pkt_cnt;
    uint8_t err_cnt;
    struct HAL_USBHOST_CHAN_TYPE_T type;
    struct HAL_USBHOST_XFER_T xfer;

#ifdef USB_SG_DMA
    struct HAL_USBHOST_QTD_T *xfer_desc_list;
    struct HAL_USBHOST_PERIODIC_SCHED_T period;
    struct HAL_USBHOST_TRANSFER_FLAG_T chan_flag;
    struct HAL_USBHOST_ISO_XFER_RESULT_T *iso_result;
    uint16_t current_frnum;
#endif
};

#ifndef HAL_USBHOST_TRACE_MASK
#define HAL_USBHOST_TRACE_MASK                  (1 << 0) //(~0UL) //((1 << 3) | (1 << 4))
#endif
static const uint32_t usbhost_trmask = HAL_USBHOST_TRACE_MASK;

static struct USBC_T * const usbc = (struct USBC_T *)USB_BASE;
#ifdef CHIP_HAS_USBIF
static struct USBIF_T * const usbif = (struct USBIF_T *)(USB_BASE + 0x00040000);
#endif

static HAL_USBHOST_PORT_HANDLER port_handler;
static HAL_USBHOST_DELAY_FUNC delay_func;

static struct HAL_USBHOST_CHAN_DESC_T chan_desc[MAX_CHAN_NUM];

static struct HAL_USBHOST_SETUP_XFER_T setup_xfer;

static volatile bool in_setup = false;

static bool usbhost_opened = false;

static enum HAL_USBHOST_SETUP_STAGE_T cur_setup_stage;

static HWTIMER_ID usbhost_timer[MAX_CHAN_NUM];

#ifdef USB_SPEED_SELF_ADAPT
static HWTIMER_ID usbhost_reinit_timer = NULL;
#endif

static enum HAL_USBHOST_SPEED_T device_speed = HAL_USBHOST_SPEED_QTY;

#ifdef USB_SG_DMA
USB_BUF_LOC
static ALIGNED512 uint32_t frame_list[HAL_USBC_FRAME_LIST_NUM];
#ifdef USB_ISO
static struct HAL_USBHOST_ISO_CHAN_RESOURCE_T iso_resource[HAL_USBHOST_MAX_ISO_CHAN_NUM];
#endif
#endif

#ifdef PMU_USB_PIN_CHECK
static HAL_USBHOST_PLUG_HANDLER plug_handler;
#endif

#ifdef USB_HIGH_SPEED
#define USBHOST_SYS_FREQ                        HAL_CMU_FREQ_104M
#else
#define USBHOST_SYS_FREQ                        HAL_CMU_FREQ_52M
#endif

#ifndef USB_SG_DMA
static uint32_t hal_usbhost_get_xfer_size(uint8_t chan, int complete);
#endif
static void hal_usbhost_irq_handler(void);
static void hal_usbhost_timeout(void *param);
static void hal_usbhost_alloc_fifo(void);
#ifdef USB_SPEED_SELF_ADAPT
static void hal_usbhost_reinit_handler(void *param);
#endif
#ifdef USB_SG_DMA
static int hal_usbhost_periodic_schedule_init(uint8_t chan, const struct HAL_USBHOST_CHAN_TYPE_T *type);
static void hal_usbhost_sg_chan_n_handler(uint8_t chan);
static void descriptor_parse(uint8_t chan, uint8_t stop_idx, enum HAL_USBHOST_XFER_ERR_T error);
#endif

static void _disable_chan(uint8_t chan)
{
    uint32_t start;

    usbc->HCSR[chan].HCINTMSKn = 0;

    if ((usbc->HCSR[chan].HCCHARn & USBC_HCCHARN_CHENA) == 0) {
        goto _exit;
    }
    usbc->HCSR[chan].HCINTn = USBC_HCINTN_CHHLTD;
    usbc->HCSR[chan].HCCHARn |= USBC_HCCHARN_CHENA | USBC_HCCHARN_CHDIS;
    start = hal_sys_timer_get();
    while (((usbc->HCSR[chan].HCINTn & USBC_HCINTN_CHHLTD) == 0) &&
        (hal_sys_timer_get() - start <= HAL_USBHOST_WAIT_HALT_TIMEOUT));

_exit:
    usbc->HCSR[chan].HCINTn = ~0UL;
}

static void _disable_timer_and_chan(uint8_t chan)
{
    if (usbhost_timer[chan]) {
        hwtimer_stop(usbhost_timer[chan]);
    }

    _disable_chan(chan);
}

static void _disable_timer_and_chan_with_cb(uint8_t chan)
{
    bool has_handler = false;

    _disable_timer_and_chan(chan);

    if (chan_desc[chan].state != HAL_USBHOST_CHAN_XFER) {
        return;
    }

#ifdef USB_SG_DMA
    if (chan_desc[chan].type.ep_type == HAL_USBHOST_EP_ISO) {
        has_handler = (chan_desc[chan].xfer.iso_handler != NULL);
    } else {
        has_handler = (chan_desc[chan].xfer.handler != NULL);
    }
#else
    has_handler = (chan_desc[chan].xfer.handler != NULL);
#endif

    if (has_handler) {
#ifdef USB_SG_DMA
        uint16_t stop_idx = GET_BITFIELD(usbc->HCSR[chan].HCDMAn, USBC_HCDMAN_CTD);
        descriptor_parse(chan, stop_idx, HAL_USBHOST_XFER_ERR_TIMEOUT);
#else
        uint32_t xfer;
        HAL_USBHOST_XFER_COMPL_HANDLER handler;
        uint8_t *buf;

        // HCTSIZn is still valid after channel is halted
        xfer = hal_usbhost_get_xfer_size(chan, 0);

        // Reset the chan_desc to INIT state so that it can be reused in callback
        handler = chan_desc[chan].xfer.handler;
        buf = chan_desc[chan].xfer.buf;
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;

        handler(chan, buf, xfer, HAL_USBHOST_XFER_ERR_TIMEOUT);
#endif
    } else {
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;
    }
}

void hal_usbhost_halt_chan(uint8_t chan)
{
    uint32_t lock;

    USBHOST_TRACE(17, "%s:%u", __FUNCTION__, chan);

    if (chan >= MAX_CHAN_NUM) {
        return;
    }

    lock = int_lock();

    _disable_timer_and_chan(chan);

    if (chan_desc[chan].state == HAL_USBHOST_CHAN_XFER) {
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;
    }

    int_unlock(lock);
}

static void hal_usbhost_soft_reset(void)
{
    usbc->GRSTCTL |= USBC_CSFTRST;
    while ((usbc->GRSTCTL & USBC_CSFTRST) != 0);
    while ((usbc->GRSTCTL & USBC_AHBIDLE) == 0);
}

static void hal_usbhost_init_phy(enum HAL_USBHOST_SPEED_T speed)
{
#ifdef USB_HIGH_SPEED
    if (speed == HAL_USBHOST_SPEED_HIGH) {
        usbc->GUSBCFG |= USBC_FORCEHSTMODE | USBC_ULPIAUTORES | USBC_ULPI_UTMI_SEL;
    } else
#endif
    {
        usbc->GUSBCFG |= USBC_FORCEHSTMODE | USBC_ULPIAUTORES | USBC_ULPIFSLS | USBC_PHYSEL | USBC_ULPI_UTMI_SEL;
    }

    usbc->GUSBCFG &= ~(USBC_FSINTF | USBC_PHYIF | USBC_USBTRDTIM_MASK);
    // USBC_USBTRDTIM(9) if AHB bus is 26M
    usbc->GUSBCFG |= USBC_USBTRDTIM(5);
}

static void hal_usbhost_init(enum HAL_USBHOST_SPEED_T speed)
{
    int i;
    const char speed_mode = speed ? 'H' : 'F';

    USBHOST_TRACE(5, "%s:%c", __FUNCTION__, speed_mode);

#ifdef CHIP_HAS_USBPHY
    usbphy_open();
#ifdef USB_HIGH_SPEED
    if (speed == HAL_USBHOST_SPEED_HIGH) {
        usbphy_hs_host_mode_enable();
    }
#endif
#endif

#ifdef CHIP_HAS_USBIF
    uint32_t if_reg00, if_reg08;

    if_reg00 = usbif->USBIF_00;
    if_reg08 = usbif->USBIF_08;

    if_reg08 |= USBIF_08_CFG_PHY_HOST_MODE;

#ifdef USB_HIGH_SPEED
    if (speed == HAL_USBHOST_SPEED_HIGH) {
#ifdef FPGA
        if_reg00 |= USBIF_00_CFG_DR_SUSPEND | USBIF_00_CFG_REG_SUSPEND;
        if_reg08 &= ~(USBIF_08_CFG_PHY_TXTIMING | USBIF_08_CFG_PHY_RXTIMING);
#else
        if_reg00 &= ~(USBIF_00_CFG_DR_SUSPEND | USBIF_00_CFG_REG_SUSPEND);
#ifdef CHIP_BEST2009
        if_reg08 &= ~USBIF_08_CFG_PHY_TXTIMING;
#endif
#endif
        if_reg08 &= ~USBIF_08_CFG_SEL48M;
    } else
#endif
    {
        if_reg00 |= USBIF_00_CFG_DR_SUSPEND | USBIF_00_CFG_REG_SUSPEND;
        if_reg08 |= USBIF_08_CFG_SEL48M;
    }

    usbif->USBIF_00 = if_reg00;
    usbif->USBIF_08 = if_reg08;
#endif

    hal_usbhost_soft_reset();
    hal_usbhost_init_phy(speed);
    // Reset after selecting PHY
    hal_usbhost_soft_reset();
    // Some core cfg (except for PHY selection) will also be reset during soft reset
    hal_usbhost_init_phy(speed);

#ifdef USB_HIGH_SPEED
    if (speed == HAL_USBHOST_SPEED_HIGH) {
        usbc->HCFG = USBC_HCFG_FSLSPCLKSEL(0);
    } else
#endif
    {
        usbc->HCFG = USBC_HCFG_FSLSSUPP | USBC_HCFG_FSLSPCLKSEL(1);
    }

    usbc->HPRT = USBC_HPRT_PRTPWR;

    // Clear previous interrupts
    usbc->GINTMSK = 0;
    usbc->GINTSTS = ~0UL;
    usbc->HAINTMSK = 0;
    for (i = 0; i < MAX_CHAN_NUM; i++) {
        usbc->HCSR[i].HCINTMSKn = 0;
        usbc->HCSR[i].HCINTn = ~0UL;
    }
    usbc->GINTMSK = USBC_PRTINT | USBC_HCHINT | USBC_DISCONNINT;

    // Enable DMA mode
    // Burst size 16 words
    usbc->GAHBCFG  = USBC_DMAEN | USBC_HBSTLEN(7);
    usbc->GAHBCFG |= USBC_GLBLINTRMSK;
}

#ifdef USB_SPEED_SELF_ADAPT
static void hal_usbhost_reinit_handler(void *param)
{
    uint32_t prt;

    USBHOST_FUNC_ENTRY_TRACE(5);

    prt = usbc->HPRT;
    if (!(prt & USBC_HPRT_PRTCONNSTS)) {
        if (prt & USBC_HPRT_PRTCONNDET) {
            usbc->HPRT |= USBC_HPRT_PRTCONNDET;
        }
    }

    if (device_speed == HAL_USBHOST_SPEED_FULL) {
        usbphy_switch_mode(HAL_USBHOST_SPEED_HIGH);
        hal_cmu_usb_clock_disable();
        hal_cmu_usb_set_clock_source(HAL_USBHOST_SPEED_HIGH);
        hal_cmu_usb_clock_enable();
        hal_usbhost_init(HAL_USBHOST_SPEED_HIGH);
    } else {
        usbc->GINTSTS = ~0UL;
        usbc->GINTMSK |= (USBC_PRTINT | USBC_DISCONNINT);
    }

    device_speed = HAL_USBHOST_SPEED_QTY;
}
#endif

int hal_usbhost_open(HAL_USBHOST_PORT_HANDLER port_cb, HAL_USBHOST_DELAY_FUNC delay_fn)
{
    int i;
    enum HAL_USBHOST_SPEED_T speed;

    USBHOST_FUNC_ENTRY_TRACE(16);

#if !defined(NO_PMU) && (!defined(ROM_BUILD) || defined(USB_PMU_CFG))
    pmu_usb_config(PMU_USB_CONFIG_TYPE_HOST);
#endif

    for (i = 0; i < MAX_CHAN_NUM; i++) {
        chan_desc[i].state = HAL_USBHOST_CHAN_IDLE;
#ifdef USB_SG_DMA
        chan_desc[i].xfer_desc_list = NULL;
        chan_desc[i].period.xfer = NULL;
        chan_desc[i].iso_result = NULL;
#endif
    }
#ifdef USB_SG_DMA
    memset((void *)frame_list, 0, sizeof(frame_list));
#ifdef USB_ISO
    memset((void *)iso_resource, 0, sizeof(iso_resource));
#endif
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_USB, USBHOST_SYS_FREQ);

    hal_cmu_usb_set_host_mode();
    hal_cmu_usb_clock_enable();

#ifdef USB_SPEED_SELF_ADAPT
    if (usbhost_reinit_timer == NULL) {
        usbhost_reinit_timer = hwtimer_alloc(hal_usbhost_reinit_handler, NULL);
        ASSERT(usbhost_reinit_timer, "Failed to alloc usbhost_reinit_timer");
    }
#endif

#ifdef USB_HIGH_SPEED
    speed = HAL_USBHOST_SPEED_HIGH;
#else
    speed = HAL_USBHOST_SPEED_FULL;
#endif

    port_handler = port_cb;
    delay_func = delay_fn;

    hal_usbhost_init(speed);

    NVIC_SetVector(USB_IRQn, (uint32_t)hal_usbhost_irq_handler);
    NVIC_SetPriority(USB_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(USB_IRQn);
    NVIC_EnableIRQ(USB_IRQn);

    //usbc->TPORTDBG1 = 0x11;

    usbhost_opened = true;

    return 0;
}

void hal_usbhost_close(void)
{
    uint8_t chan;

    USBHOST_FUNC_ENTRY_TRACE(15);

#ifdef USB_SPEED_SELF_ADAPT
    if (usbhost_reinit_timer) {
        hwtimer_stop(usbhost_reinit_timer);
        hwtimer_free(usbhost_reinit_timer);
        usbhost_reinit_timer = NULL;
    }
#endif

    NVIC_DisableIRQ(USB_IRQn);

    usbhost_opened = false;

#ifdef PMU_USB_PIN_CHECK
    pmu_usb_disable_pin_status_check();
#endif

    for (chan = 0; chan < MAX_CHAN_NUM; chan++) {
        hal_usbhost_halt_chan(chan);
#ifdef USB_SG_DMA
        hal_usbhost_sg_free_chan(chan);
#else
        hal_usbhost_free_chan(chan);
#endif
    }

#ifdef CHIP_HAS_USBPHY
    usbphy_close();
#endif

    hal_cmu_usb_clock_disable();

    hal_sysfreq_req(HAL_SYSFREQ_USER_USB, HAL_CMU_FREQ_32K);

#if !defined(NO_PMU) && (!defined(ROM_BUILD) || defined(USB_PMU_CFG))
    pmu_usb_config(PMU_USB_CONFIG_TYPE_NONE);
#endif
}

static void hal_usbhost_delay(uint32_t ms)
{
    if (delay_func) {
        delay_func(ms);
    } else {
        hal_sys_timer_delay(MS_TO_TICKS(ms));
    }
}

void hal_usbhost_port_reset(uint32_t ms)
{
    int lock;

    USBHOST_TRACE(14, "%s: ms=%u", __FUNCTION__, ms);

    lock = int_lock();
    usbc->HPRT = (usbc->HPRT & ~HAL_USBC_HPRT_WC_MASK) | USBC_HPRT_PRTRST;
    int_unlock(lock);

    hal_usbhost_delay(ms);

    lock = int_lock();
    usbc->HPRT = (usbc->HPRT & ~HAL_USBC_HPRT_WC_MASK) & ~USBC_HPRT_PRTRST;
    int_unlock(lock);
}

static void hal_usbhost_port_suspend(void)
{
    int lock;

    USBHOST_FUNC_ENTRY_TRACE(22);

    lock = int_lock();
    usbc->HPRT = (usbc->HPRT & ~HAL_USBC_HPRT_WC_MASK) | USBC_HPRT_PRTSUSP;
    int_unlock(lock);

    hal_usbhost_delay(3);
}

static void hal_usbhost_port_resume(void)
{
    int lock;

    USBHOST_FUNC_ENTRY_TRACE(22);

    lock = int_lock();
    usbc->HPRT = (usbc->HPRT & ~HAL_USBC_HPRT_WC_MASK) | USBC_HPRT_PRTRES;
    int_unlock(lock);

    hal_usbhost_delay(20);

    lock = int_lock();
    usbc->HPRT = (usbc->HPRT & ~HAL_USBC_HPRT_WC_MASK) & ~USBC_HPRT_PRTRES;
    int_unlock(lock);
}

static enum HAL_USBHOST_PORT_EVENT_T hal_usbhost_port_enable(void)
{
    uint32_t speed;
    enum HAL_USBHOST_PORT_EVENT_T event;
#ifdef USB_SG_DMA
    uint32_t reg_hcfg;
#endif

    speed = GET_BITFIELD(usbc->HPRT,USBC_HPRT_PRTSPD);
    if (speed == 1 ||
#ifdef USB_HIGH_SPEED
            speed == 0 ||
#endif
            0) {
#ifdef USB_HIGH_SPEED
        if (speed == 0) {
            // High speed
            usbc->HFIR = SET_BITFIELD(usbc->HFIR, USBC_HFIR_FRINT, 125 * HAL_USBC_PHY_FREQ_MHZ_HS);
            event = HAL_USBHOST_PORT_EN_HS;
            device_speed = HAL_USBHOST_SPEED_HIGH;
        } else
#endif
        {
            // Full speed
#ifdef USB_SPEED_SELF_ADAPT
            // we init cfg as hs mode, if check as fs mode, need to modify related cfg
            // switch clk from pll to oscx2
            if (device_speed == HAL_USBHOST_SPEED_QTY) {
                device_speed = HAL_USBHOST_SPEED_FULL;
                hal_cmu_usb_clock_disable();
                hal_cmu_usb_set_clock_source(HAL_USBHOST_SPEED_FULL);
                hal_cmu_usb_clock_enable();
                hal_usbhost_init(HAL_USBHOST_SPEED_FULL);
                usbphy_switch_mode(HAL_USBHOST_SPEED_FULL);

                return HAL_USBHOST_PORT_DISCONN;
            }
#endif
            usbc->HFIR = SET_BITFIELD(usbc->HFIR, USBC_HFIR_FRINT, 1000 * HAL_USBC_PHY_FREQ_MHZ);
            event = HAL_USBHOST_PORT_EN_FS;
            device_speed = HAL_USBHOST_SPEED_FULL;
        }

#ifdef USB_SG_DMA
        reg_hcfg = usbc->HCFG;
        reg_hcfg |= USBC_HCFG_DESCDMA;
        reg_hcfg &= ~USBC_HCFG_PERSCHEDENA;
#ifdef USB_ISO
        reg_hcfg |= USBC_HCFG_PERSCHEDENA; // enable periodic scheduling
        reg_hcfg = SET_BITFIELD(reg_hcfg, USBC_HCFG_FRLISTEN, 2); // set frame list num: 32 Entries
        ASSERT(!((uint32_t)frame_list & (HAL_USBC_FRAME_LIST_MEM_ALIGN - 1)), "frame list address is not aligned");
        usbc->HFLBADDR = ADDR_CPU_TO_DEV((uint32_t)frame_list); // set frame list base addr
#endif
        usbc->HCFG = reg_hcfg;
#endif

        // Config FIFOs
        hal_usbhost_alloc_fifo();
    }else {
        event = HAL_USBHOST_PORT_EN_BAD;
    }

    return event;
}

#ifdef USB_SG_DMA
static
#endif
int hal_usbhost_get_chan(uint8_t *chan)
{
    int i;
    uint32_t lock;

    lock = int_lock();
    for (i = 0; i < MAX_CHAN_NUM; i++) {
        if (chan_desc[i].state == HAL_USBHOST_CHAN_IDLE) {
            chan_desc[i].state = HAL_USBHOST_CHAN_ALLOC;
            break;
        }
    }
    int_unlock(lock);

    USBHOST_TRACE(13, "%s:%u", __FUNCTION__, i);

    if (i == MAX_CHAN_NUM) {
        return 1;
    }

    *chan = i;

    ASSERT(usbhost_timer[i] == NULL, "%s: Prev hwtimer not released: 0x%08X", __FUNCTION__, (uint32_t)usbhost_timer[i]);
    usbhost_timer[i] = hwtimer_alloc(hal_usbhost_timeout, (void *)(uint32_t)i);
    if (usbhost_timer[i] == NULL) {
        USBHOST_TRACE(0, "%s:%u: WARNING: Failed to alloc hwtimer", __FUNCTION__, i);
        // Continue even if usbhost_timer is null
    }

    return 0;
}

#ifdef USB_SG_DMA
static
#endif
int hal_usbhost_free_chan(uint8_t chan)
{
    uint32_t lock;
    int ret = 0;

    USBHOST_TRACE(12, "%s:%u", __FUNCTION__, chan);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }

    lock = int_lock();
    if (chan_desc[chan].state == HAL_USBHOST_CHAN_ALLOC || chan_desc[chan].state == HAL_USBHOST_CHAN_INIT) {
        if (usbhost_timer[chan]) {
            hwtimer_stop(usbhost_timer[chan]);
            hwtimer_free(usbhost_timer[chan]);
            usbhost_timer[chan] = NULL;
        }

        chan_desc[chan].state = HAL_USBHOST_CHAN_IDLE;
    } else {
        ret = 2;
    }
    int_unlock(lock);

    return ret;
}

#ifdef USB_SG_DMA
static
#endif
int hal_usbhost_init_chan(uint8_t chan, const struct HAL_USBHOST_CHAN_TYPE_T *type)
{
#ifdef USB_SG_DMA
    int ret;
#endif

    USBHOST_TRACE(11, "%s:%u:%c: mps=%u ep=%u type=%u addr=%u",
        __FUNCTION__, chan, type->ep_in ? 'I' : 'O', type->mps, type->ep_num, type->ep_type, type->dev_addr);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_ALLOC) {
        return 2;
    }
    if (usbc->HCSR[chan].HCCHARn & USBC_HCCHARN_CHENA) {
        return 3;
    }
    if ((type->dev_addr & (USBC_HCCHARN_DEVADDR_MASK >> USBC_HCCHARN_DEVADDR_SHIFT)) != type->dev_addr) {
        return 4;
    }
    if (type->ep_num >= MAX_EP_NUM) {
        return 5;
    }
    if (type->ep_type >= HAL_USBHOST_EP_QTY) {
        return 6;
    }
    if ((type->mps & (USBC_HCCHARN_MPS_MASK >> USBC_HCCHARN_MPS_SHIFT)) != type->mps) {
        return 7;
    }
    if (type->mps == 0) {
        return 8;
    }

    memcpy(&chan_desc[chan].type, type, sizeof(chan_desc[chan].type));
    chan_desc[chan].err_cnt = 0;

    usbc->HCSR[chan].HCINTMSKn = 0;
    usbc->HCSR[chan].HCINTn = ~0UL;

    usbc->HCSR[chan].HCCHARn = USBC_HCCHARN_MPS(type->mps) | USBC_HCCHARN_EPNUM(type->ep_num) |
        (type->ep_in ? USBC_HCCHARN_EPDIR : 0) | USBC_HCCHARN_EPTYPE(type->ep_type) |
        USBC_HCCHARN_DEVADDR(type->dev_addr);

#ifdef USB_SG_DMA
    // set intr mask
    usbc->HCSR[chan].HCINTMSKn = USBC_HCINTN_CHHLTD | USBC_HCINTN_XFERCOMPL | USBC_HCINTN_BNAINTR;
    // set initial PID and the non changing parts of the HCTSIZ registers (e.g., do_ping and sched info)
    usbc->HCSR[chan].HCTSIZn = USBC_HCTSIZN_PID(HAL_USBHOST_PID_DATA0) | USBC_HCTSIZN_SCHED(0xFF);
    usbc->HCSR[chan].HCTSIZn &= ~(USBC_HCTSIZN_DOPNG);

    // set periodic schedule init info
    if (type->ep_type == HAL_USBHOST_EP_ISO || type->ep_type == HAL_USBHOST_EP_INT) {
        ret = hal_usbhost_periodic_schedule_init(chan, type);
        if (ret) {
            return 9;
        }
    }
#endif

    usbc->HAINTMSK |= (1 << chan);
    usbc->GINTMSK |= USBC_HCHINT;

    chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;

    return 0;
}

int hal_usbhost_update_chan_dev_addr(uint8_t chan, uint8_t dev_addr)
{
    USBHOST_TRACE(10, "%s:%u: dev_addr=%u", __FUNCTION__, chan, dev_addr);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_INIT) {
        return 2;
    }

    chan_desc[chan].type.dev_addr = dev_addr;

    usbc->HCSR[chan].HCCHARn = SET_BITFIELD(usbc->HCSR[chan].HCCHARn, USBC_HCCHARN_DEVADDR, dev_addr);

    return 0;
}

int hal_usbhost_update_chan_mps(uint8_t chan, uint16_t mps)
{
    USBHOST_TRACE(9, "%s:%u: mps=%u", __FUNCTION__, chan, mps);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_INIT) {
        return 2;
    }

    chan_desc[chan].type.mps = mps;

    usbc->HCSR[chan].HCCHARn = SET_BITFIELD(usbc->HCSR[chan].HCCHARn, USBC_HCCHARN_MPS, mps);

    return 0;
}

#ifndef USB_SG_DMA
int hal_usbhost_start_xfer(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer)
{
    uint32_t max_periodic_len;
    uint32_t pkt_cnt;
    uint32_t size;
    enum HAL_USBHOST_PID_TYPE_T pid;
    uint8_t multi_cnt;
    uint16_t mps;
    uint32_t lock;
    uint32_t val;
    uint32_t ms = HAL_USBHOST_TIMEOUT_MS;
    int ret = 0;

    USBHOST_TRACE(7, "%s:%u: size=%u mc=%u pid=%u",
        __FUNCTION__, chan, xfer->size, xfer->multi_cnt, xfer->pid);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_INIT) {
        return 2;
    }
    if (usbc->HCSR[chan].HCCHARn & USBC_HCCHARN_CHENA) {
        return 3;
    }
    if (((uint32_t)xfer->buf & 0x3) != 0) {
        return 4;
    }
    if (chan_desc[chan].type.ep_type == HAL_USBHOST_EP_ISO ||
            chan_desc[chan].type.ep_type == HAL_USBHOST_EP_INT) {
        max_periodic_len = xfer->multi_cnt * chan_desc[chan].type.mps;
        if (max_periodic_len < xfer->size) {
            return 5;
        }
    } else {
        if (xfer->size > MAX_XFER_SIZE) {
            return 6;
        }
    }

    if (chan_desc[chan].type.ep_in) {
        mps = ALIGN(chan_desc[chan].type.mps, 4);
    } else {
        mps = chan_desc[chan].type.mps;
    }
    pkt_cnt = (xfer->size + (mps - 1)) / mps;
    if (pkt_cnt > MAX_XFER_PKT) {
        return 7;
    }
    if (pkt_cnt == 0) {
        pkt_cnt = 1;
    }

    if (chan_desc[chan].type.ep_in) {
        size = pkt_cnt * mps;
        if (size != xfer->size && xfer->size != 0) {
            return 8;
        }
    } else {
        size = xfer->size;
    }

    lock = int_lock();

    if (chan_desc[chan].state != HAL_USBHOST_CHAN_INIT) {
        ret = 2;
        goto _exit;
    }

    chan_desc[chan].state = HAL_USBHOST_CHAN_XFER;
    chan_desc[chan].start_xfer_size = size;
    chan_desc[chan].start_pkt_cnt = pkt_cnt;
    memcpy(&chan_desc[chan].xfer, xfer, sizeof(chan_desc[chan].xfer));
    __DMB();

    pid = xfer->pid;
    if (pid == HAL_USBHOST_PID_AUTO) {
        pid = GET_BITFIELD(usbc->HCSR[chan].HCTSIZn, USBC_HCTSIZN_PID);
    }
    multi_cnt = xfer->multi_cnt;

    usbc->HCSR[chan].HCDMAn = ADDR_CPU_TO_DEV((uint32_t)xfer->buf);

    usbc->HCSR[chan].HCINTMSKn = USBC_HCINTN_AHBERR | USBC_HCINTN_CHHLTD;
    usbc->HCSR[chan].HCINTn = ~0UL;

    val = usbc->HCSR[chan].HCCHARn;

    if (chan_desc[chan].type.ep_type == HAL_USBHOST_EP_ISO ||
            chan_desc[chan].type.ep_type == HAL_USBHOST_EP_INT) {
        multi_cnt = pkt_cnt;

        if (chan_desc[chan].type.ep_type == HAL_USBHOST_EP_ISO) {
            pid = HAL_USBHOST_PID_DATA0; // Full speed
        }

        if (((xfer->time == HAL_USBHOST_XFER_NEXT_FRAME) ? 1 : 0) ^
                (usbc->HFNUM & 0x1)) {
            val |= USBC_HCCHARN_ODDFRM;
        } else {
            val &= ~USBC_HCCHARN_ODDFRM;
        }
    }

    usbc->HCSR[chan].HCTSIZn = USBC_HCTSIZN_PID(pid) | USBC_HCTSIZN_PKTCNT(pkt_cnt) | USBC_HCTSIZN_XFERSIZE(size);

    val = SET_BITFIELD(val, USBC_HCCHARN_EC, multi_cnt);
    val &= ~USBC_HCCHARN_CHDIS;
    usbc->HCSR[chan].HCCHARn = val;
    val |= USBC_HCCHARN_CHENA;
    usbc->HCSR[chan].HCCHARn = val;

    if (xfer->timeout_ms) {
        ms = xfer->timeout_ms;
    }
    if (ms != HAL_USBHOST_NO_TIMEOUTS) {
        hwtimer_start(usbhost_timer[chan], MS_TO_TICKS(ms));
    }

_exit:
    int_unlock(lock);

    return ret;
}
#endif

int hal_usbhost_xfer_busy(uint8_t chan)
{
    return (chan_desc[chan].state == HAL_USBHOST_CHAN_XFER);
}

static void hal_usbhost_setup_xfer_handler(uint8_t chan, uint8_t *buf, uint32_t len, enum HAL_USBHOST_XFER_ERR_T error)
{
    int ret;
    struct HAL_USBHOST_SETUP_XFER_T setup;
    struct HAL_USBHOST_XFER_T xfer;
    enum HAL_USBHOST_SETUP_STAGE_T handler_stage;
    uint8_t handler_chan;
    uint16_t mps;

    ret = 1;
    if (error != HAL_USBHOST_XFER_ERR_NONE) {
        goto _exit;
    }

    USBHOST_TRACE(6, "%s:%u:%c: cur=%d next=%d error=%d",
        __FUNCTION__, chan, chan_desc[chan].type.ep_in ? 'I' : 'O',
        cur_setup_stage, setup_xfer.next_stage, error);

    memset(&xfer, 0, sizeof(xfer));
    handler_stage = setup_xfer.next_stage;
    handler_chan = HAL_USBHOST_CHAN_NONE;

    switch (handler_stage) {
        case HAL_USBHOST_SETUP_DATA_IN:
        case HAL_USBHOST_SETUP_DATA_OUT:
            xfer.buf = setup_xfer.data_buf;
            xfer.pid = HAL_USBHOST_PID_DATA1;
            xfer.multi_cnt = 0;
            xfer.handler = hal_usbhost_setup_xfer_handler;
            if (handler_stage == HAL_USBHOST_SETUP_DATA_IN) {
                mps = chan_desc[chan].type.mps;
                xfer.size = (setup_xfer.setup_pkt.wLength + mps - 1) / mps * mps;
                if (xfer.size > setup_xfer.buf_len) {
                    goto _exit;
                }
                handler_chan = setup_xfer.chan_in;
                setup_xfer.next_stage = HAL_USBHOST_SETUP_STATUS_OUT;
           } else {
                xfer.size = setup_xfer.setup_pkt.wLength;
                handler_chan = setup_xfer.chan_out;
                setup_xfer.next_stage = HAL_USBHOST_SETUP_STATUS_IN;
            }
#ifdef USB_SG_DMA
            ret = hal_usbhost_sg_non_isoc_start_xfer(handler_chan, &xfer);
#else
            ret = hal_usbhost_start_xfer(handler_chan, &xfer);
#endif
            if (ret) {
                goto _exit;
            }
            break;
        case HAL_USBHOST_SETUP_STATUS_IN:
        case HAL_USBHOST_SETUP_STATUS_OUT:
            if (cur_setup_stage == HAL_USBHOST_SETUP_DATA_IN) {
                if (len > setup_xfer.setup_pkt.wLength) {
                    ASSERT(false, "%s:%u: Bad setup data in len: %u (should <= %u)",
                        __FUNCTION__, chan, len, setup_xfer.setup_pkt.wLength);
                    len = setup_xfer.setup_pkt.wLength;
                }
                // Update received len
                setup_xfer.rx_len = len;
            }
            xfer.buf = NULL;
            xfer.size = 0;
            xfer.pid = HAL_USBHOST_PID_DATA1;
            xfer.multi_cnt = 0;
            xfer.handler = hal_usbhost_setup_xfer_handler;
            if (handler_stage == HAL_USBHOST_SETUP_STATUS_IN) {
                handler_chan = setup_xfer.chan_in;
            } else {
                handler_chan = setup_xfer.chan_out;
            }
            setup_xfer.next_stage = HAL_USBHOST_SETUP_DONE;
#ifdef USB_SG_DMA
            ret = hal_usbhost_sg_non_isoc_start_xfer(handler_chan, &xfer);
#else
            ret = hal_usbhost_start_xfer(handler_chan, &xfer);
#endif
            if (ret) {
                goto _exit;
            }
            break;
        case HAL_USBHOST_SETUP_DONE:
            ret = 0;
            goto _exit;
            break;
        default:
            ASSERT(false, "%u: Invalid setup next stage %d", chan, setup_xfer.next_stage);
            ret = 1;
            goto _exit;
    }

    cur_setup_stage = handler_stage;

    return;

_exit:
    if (error != HAL_USBHOST_XFER_ERR_NONE) {
        USBHOST_TRACE(0, "[ERROR]%s:%u:%c: cur=%d next=%d error=%d",
            __FUNCTION__, chan, chan_desc[chan].type.ep_in ? 'I' : 'O',
            cur_setup_stage, setup_xfer.next_stage, error);
        setup_xfer.next_stage = HAL_USBHOST_SETUP_ERROR;
    }

    memcpy(&setup, &setup_xfer, sizeof(setup));
    in_setup = false;
    if (setup.handler) {
        setup.handler(&setup, ret);
    }

    return;
}

int hal_usbhost_start_setup_xfer(const struct HAL_USBHOST_SETUP_XFER_T *setup, uint32_t *recv_len)
{
    int ret;
    struct HAL_USBHOST_XFER_T xfer;

    USBHOST_TRACE(6, "%s: out=%d in=%d type=0x%02X req=0x%02X wlen=%u next_stage=%d",
        __FUNCTION__, setup->chan_out, setup->chan_in, setup->setup_pkt.bmRequestType,
        setup->setup_pkt.bRequest, setup->setup_pkt.wLength, setup->next_stage);

    if (setup->next_stage >= HAL_USBHOST_SETUP_STATUS_OUT) {
        return -1;
    }

    if (in_setup) {
        return -2;
    }
    in_setup = true;

    memcpy(&setup_xfer, setup, sizeof(setup_xfer));
    setup_xfer.rx_len = 0;
    cur_setup_stage = HAL_USBHOST_SETUP_STAGE_QTY;

    memset(&xfer, 0, sizeof(xfer));
    xfer.buf = (uint8_t *)&setup_xfer.setup_pkt;
    xfer.size = sizeof(setup_xfer.setup_pkt);
    xfer.pid = HAL_USBHOST_PID_SETUP;
    xfer.multi_cnt = 0;
    xfer.handler = hal_usbhost_setup_xfer_handler;

#ifdef USB_SG_DMA
    ret = hal_usbhost_sg_non_isoc_start_xfer(setup_xfer.chan_out, &xfer);
#else
    ret = hal_usbhost_start_xfer(setup_xfer.chan_out, &xfer);
#endif
    if (ret) {
        in_setup = false;
        return ret;
    }

    if (setup->handler == NULL) {
        while (in_setup);
        if (setup_xfer.next_stage != HAL_USBHOST_SETUP_DONE) {
            return -3;
        }
        if (recv_len) {
            if (setup->next_stage == HAL_USBHOST_SETUP_DATA_IN) {
                *recv_len = setup_xfer.rx_len;
            } else {
                *recv_len = 0;
            }
        }
    }

    return 0;
}

static void hal_usbhost_stop_all_chans(void)
{
    int i;

    usbc->HAINTMSK = 0;

    for (i = 0; i < MAX_CHAN_NUM; i++) {
        _disable_timer_and_chan_with_cb(i);
    }

    usbc->HAINT = ~0UL;
}

static void hal_usbhost_disconn_handler(void)
{
    USBHOST_FUNC_ENTRY_TRACE(5);

    usbc->GINTMSK &= ~USBC_HCHINT;

#ifdef USB_SPEED_SELF_ADAPT
    usbc->GINTMSK &= ~(USBC_PRTINT | USBC_DISCONNINT);
    hwtimer_start(usbhost_reinit_timer, HAL_USBHOST_WAIT_REINIT_TIMEOUT);
#endif

    hal_usbhost_stop_all_chans();

#if defined(CHIP_HAS_USBPHY) && defined(USB_HIGH_SPEED)
    usbphy_hs_host_disconn_clear();
#endif

    if (port_handler) {
        port_handler(HAL_USBHOST_PORT_DISCONN);
    }
}

static void hal_usbhost_alloc_fifo(void)
{
    // FIFO configuration should be started after port enabled, or 60 ms after soft reset

    hal_usbhost_stop_all_chans();

    // RX FIFO Calculation
    // -------------------
    // DATA Packets + Status Info   : (MPS / 4 + 1)
    // OutEp XFER COMPL             : 1
    // NAK/NYET Handling            : 1 * outEpNum

#define RXFIFOSIZE          (2 * (MAX_USBHOST_PACKET_RX_SIZE / 4 + 1 + 1) + 1 * MAX_OUT_EP_NUM)
#ifdef USB_ISO
#define NPTXFIFOSIZE        (MAX_USBHOST_PACKET_TX_SIZE / 4)  // non periodic fifo size
#define HPTXFIFOSIZE        (1024 / 4) // periodic Tx fifo size. Tests have found that if support high bandwidth(3072), at least 3 times mps needs to be set for TX fifo
#else
#define NPTXFIFOSIZE        (2 * (MAX_USBHOST_PACKET_TX_SIZE / 4))
#define HPTXFIFOSIZE        (0)
#endif

#ifdef USB_SG_DMA
#define DMA_RESERV_SIZE     (4 * MAX_CHAN_NUM)
#else
#define DMA_RESERV_SIZE     (MAX_CHAN_NUM)
#endif
#if (RXFIFOSIZE + NPTXFIFOSIZE + HPTXFIFOSIZE + DMA_RESERV_SIZE > SPFIFORAM_SIZE)
#error "Invalid USB-HOST FIFO size configuration"
#endif

    // Rx Fifo Size (and init fifo_addr)
    usbc->GRXFSIZ = USBC_RXFDEP(RXFIFOSIZE);

    // EP0 / Non-periodic Tx Fifo Size
    usbc->GNPTXFSIZ = USBC_NPTXFSTADDR(RXFIFOSIZE) | USBC_NPTXFDEPS(NPTXFIFOSIZE);

    // periodic Tx Fifo Size
#ifdef USB_ISO
    usbc->HPTXFSIZ = USBC_HPTXFSIZ_PTXFSTADDR(RXFIFOSIZE + NPTXFIFOSIZE) | USBC_HPTXFSIZ_PTXFSIZE(HPTXFIFOSIZE);
#endif

    // Flush all FIFOs
    usbc->GRSTCTL = USBC_TXFNUM(0x10) | USBC_TXFFLSH | USBC_RXFFLSH;
    while ((usbc->GRSTCTL & (USBC_TXFFLSH | USBC_RXFFLSH)) != 0);
}

static void hal_usbhost_port_handler(void)
{
    uint32_t prt;
    enum HAL_USBHOST_PORT_EVENT_T event;

    prt = usbc->HPRT;
    // USBC_HPRT_PRTENA also controls the port status
    usbc->HPRT = prt & ~(USBC_HPRT_PRTENA | USBC_HPRT_PRTSUSP);

    USBHOST_TRACE(4, "%s: prt=0x%08X", __FUNCTION__, prt);

    if (prt & USBC_HPRT_PRTCONNDET) {
        if (port_handler) {
            port_handler(HAL_USBHOST_PORT_CONN);
        }
    }

    if (prt & USBC_HPRT_PRTENCHNG) {
        if (prt & USBC_HPRT_PRTENA) {
            event = hal_usbhost_port_enable();
            // Notify upper layer
            if (port_handler) {
                port_handler(event);
            }
        }
    }
}

#ifndef USB_SG_DMA
static void hal_usbhost_retry_chan(uint8_t chan, uint32_t size)
{
    uint32_t pkt_cnt;
    uint32_t mask;

    USBHOST_TRACE(20, "%s:%u:%c: size=%u", __FUNCTION__, chan, chan_desc[chan].type.ep_in ? 'I' : 'O', size);

#if 0
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_XFER) {
        return;
    }
#endif

    mask = usbc->HCSR[chan].HCINTMSKn;

    _disable_chan(chan);

    pkt_cnt = (size + chan_desc[chan].type.mps - 1) / chan_desc[chan].type.mps;
    if (pkt_cnt == 0) {
        pkt_cnt = 1;
    }

    usbc->HCSR[chan].HCTSIZn = (usbc->HCSR[chan].HCTSIZn & ~(USBC_HCTSIZN_PKTCNT_MASK | USBC_HCTSIZN_XFERSIZE_MASK)) |
        USBC_HCTSIZN_PKTCNT(pkt_cnt) | USBC_HCTSIZN_XFERSIZE(size);
    usbc->HCSR[chan].HCDMAn = ADDR_CPU_TO_DEV((uint32_t)chan_desc[chan].xfer.buf + (chan_desc[chan].start_xfer_size - size));

    usbc->HCSR[chan].HCINTMSKn = mask;
    usbc->HCSR[chan].HCINTn = ~0UL;

    //usbc->HCSR[chan].HCCHARn = SET_BITFIELD(usbc->HCSR[chan].HCCHARn, USBC_HCCHARN_EC, multi_cnt);
    usbc->HCSR[chan].HCCHARn &= ~USBC_HCCHARN_CHDIS;
    usbc->HCSR[chan].HCCHARn |= USBC_HCCHARN_CHENA;
}

static uint32_t hal_usbhost_get_xfer_size(uint8_t chan, int complete)
{
    uint32_t xfer;

    if (chan_desc[chan].type.ep_in) {
        xfer = GET_BITFIELD(usbc->HCSR[chan].HCTSIZn, USBC_HCTSIZN_XFERSIZE);
        if (chan_desc[chan].start_xfer_size > xfer) {
            xfer = chan_desc[chan].start_xfer_size - xfer;
        } else {
            xfer = 0;
        }
    } else {
        if (complete) {
            xfer = chan_desc[chan].start_xfer_size;
        } else {
            xfer = GET_BITFIELD(usbc->HCSR[chan].HCTSIZn, USBC_HCTSIZN_PKTCNT);
            if (chan_desc[chan].start_pkt_cnt > xfer) {
                xfer = (chan_desc[chan].start_pkt_cnt - xfer) * chan_desc[chan].type.mps;
            } else {
                xfer = 0;
            }
        }
    }

    return xfer;
}
#endif

static enum HAL_USBHOST_XFER_ERR_T hal_usbhost_get_xfer_error(uint32_t irq)
{
    // In DMA buffer mode, xfercomplete irq represents there is no error. But in sg mode, it may be only
    // because of setted IOC bit in the qtd.
    if (irq & USBC_HCINTN_AHBERR)       return HAL_USBHOST_XFER_ERR_AHB;
    if (irq & USBC_HCINTN_STALL)        return HAL_USBHOST_XFER_ERR_STALL;
    if (irq & USBC_HCINTN_XACTERR)      return HAL_USBHOST_XFER_ERR_TRANSACTION;
    if (irq & USBC_HCINTN_BBLERR)       return HAL_USBHOST_XFER_ERR_BABBLE;
    if (irq & USBC_HCINTN_FRMOVRUN)     return HAL_USBHOST_XFER_ERR_FRAME_OVERRUN;
    if (irq & USBC_HCINTN_DATATGLERR)   return HAL_USBHOST_XFER_ERR_DATA_TOGGLE;
    if (irq & USBC_HCINTN_BNAINTR)      return HAL_USBHOST_XFER_ERR_BNA;
    if (irq & USBC_HCINTN_XCS_XACT_ERR) return HAL_USBHOST_XFER_ERR_XCS_XACT;
    if (irq & USBC_HCINTN_XFERCOMPL)    return HAL_USBHOST_XFER_ERR_NONE;

    return HAL_USBHOST_XFER_ERR_QTY;
}

#ifndef USB_SG_DMA
static void hal_usbhost_chan_n_handler(uint8_t chan)
{
    uint32_t raw_irq;
    uint32_t clear_irq;
    uint32_t irq;
    uint32_t xfer;
    enum HAL_USBHOST_XFER_ERR_T error;
    HAL_USBHOST_XFER_COMPL_HANDLER handler;
    uint8_t *buf;
    const char ep_dir_c = chan_desc[chan].type.ep_in ? 'I' : 'O';

    USBHOST_TRACE(3, "%s:%u:%c", __FUNCTION__, chan, ep_dir_c);

    raw_irq = usbc->HCSR[chan].HCINTn;
    // Keep XFERCOMPL/STALL/BBLERR status for retry cases, until CHHLTD occurs
    clear_irq = raw_irq;
    if ((raw_irq & USBC_HCINTN_CHHLTD) == 0) {
        uint32_t exclude_irq;

        exclude_irq = USBC_HCINTN_XFERCOMPL | USBC_HCINTN_STALL | USBC_HCINTN_XACTERR;
        if (chan_desc[chan].type.ep_in) {
            exclude_irq |= USBC_HCINTN_BBLERR;
        }
        clear_irq &= ~exclude_irq;
    }
    usbc->HCSR[chan].HCINTn = clear_irq;

    if (chan_desc[chan].state != HAL_USBHOST_CHAN_XFER) {
        return;
    }

    irq = raw_irq & usbc->HCSR[chan].HCINTMSKn;

    xfer = hal_usbhost_get_xfer_size(chan, (raw_irq & USBC_HCINTN_XFERCOMPL));

    USBHOST_TRACE(18, "%s:%u:%c: HCINTn=0x%08X xfer=%u", __FUNCTION__, chan, ep_dir_c, raw_irq, xfer);

    error = HAL_USBHOST_XFER_ERR_QTY;

    if (raw_irq & USBC_HCINTN_AHBERR) {
        // need to verify the DMA addr spans 4K
        USBHOST_TRACE(0, "%s:%u:%c:0x%x: DMA xfer AHB error!", __FUNCTION__, chan, ep_dir_c, usbc->HCSR[chan].HCDMAn);
        error = HAL_USBHOST_XFER_ERR_AHB;
        goto exit;
    }

    if (chan_desc[chan].type.ep_type == HAL_USBHOST_EP_BULK ||
            chan_desc[chan].type.ep_type == HAL_USBHOST_EP_CTRL) {
        if (chan_desc[chan].type.ep_in) {
            if (raw_irq & USBC_HCINTN_CHHLTD) {
                if (raw_irq & (USBC_HCINTN_XFERCOMPL | USBC_HCINTN_STALL | USBC_HCINTN_BBLERR)) {
                    chan_desc[chan].err_cnt = 0;
                    usbc->HCSR[chan].HCINTMSKn &= ~(USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_DATATGLERR);
                    error = hal_usbhost_get_xfer_error(raw_irq);
                } else if (raw_irq & USBC_HCINTN_XACTERR) {
                    if (chan_desc[chan].err_cnt >= HAL_USBHOST_XFER_RETRY_CNT) {
                        error = HAL_USBHOST_XFER_ERR_TRANSACTION;
                    } else {
                        chan_desc[chan].err_cnt++;
                        usbc->HCSR[chan].HCINTMSKn |= USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_DATATGLERR;
                        hal_usbhost_retry_chan(chan, chan_desc[chan].start_xfer_size - xfer);
                        return;
                    }
                }
            } else if (raw_irq & (USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_DATATGLERR)) {
                chan_desc[chan].err_cnt = 0;
                usbc->HCSR[chan].HCINTMSKn &= ~(USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_DATATGLERR);
                return;
            }
        } else {
            if (raw_irq & USBC_HCINTN_CHHLTD) {
                if (raw_irq & (USBC_HCINTN_XFERCOMPL | USBC_HCINTN_STALL)) {
                    chan_desc[chan].err_cnt = 0;
                    usbc->HCSR[chan].HCINTMSKn &= ~(USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_NYET);
                    error = hal_usbhost_get_xfer_error(raw_irq);
                } else if (raw_irq & USBC_HCINTN_XACTERR) {
                    if (chan_desc[chan].err_cnt >= HAL_USBHOST_XFER_RETRY_CNT) {
                        usbc->HCSR[chan].HCINTMSKn &= ~(USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_NYET);
                        error = HAL_USBHOST_XFER_ERR_TRANSACTION;
                    } else {
                        chan_desc[chan].err_cnt++;
                        usbc->HCSR[chan].HCINTMSKn |= (USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_NYET);
                        hal_usbhost_retry_chan(chan, chan_desc[chan].start_xfer_size - xfer);
                        return;
                    }
                }
            } else if (raw_irq & (USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_NYET)) {
                chan_desc[chan].err_cnt = 0;
                usbc->HCSR[chan].HCINTMSKn &= ~(USBC_HCINTN_ACK | USBC_HCINTN_NAK | USBC_HCINTN_NYET);
                return;
            }
        }
    } else if ((chan_desc[chan].type.ep_type) == HAL_USBHOST_EP_ISO) {
        error = hal_usbhost_get_xfer_error(raw_irq);
    }
exit:
    if (error == HAL_USBHOST_XFER_ERR_QTY) {
        // Unknown IRQ
        USBHOST_TRACE(0, "[WARNING]:%s:%u:%c: Bad irq=0x%08X, raw_irq=0x%08X", __FUNCTION__, chan, ep_dir_c, irq, raw_irq);
    }

    // Stop xfer timer
    if (chan_desc[chan].xfer.timeout_ms != HAL_USBHOST_NO_TIMEOUTS) {
        hwtimer_stop(usbhost_timer[chan]);
    }

    // Reset the chan_desc to INIT state so that it can be reused in callback
    handler = chan_desc[chan].xfer.handler;
    buf = chan_desc[chan].xfer.buf;
    chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;

    if (error != HAL_USBHOST_XFER_ERR_NONE) {
        if ((raw_irq & (USBC_HCINTN_CHHLTD | USBC_HCINTN_AHBERR)) == 0) {
            _disable_chan(chan);
        }
    }

    if (handler) {
        handler(chan, buf, xfer, error);
    }
}
#endif

static void hal_usbhost_chan_handler(void)
{
    uint8_t i;

    USBHOST_FUNC_ENTRY_TRACE(2);

    for (i = 0; i < MAX_CHAN_NUM; i++) {
        if (usbc->HAINT & (1 << i)) {
#ifdef USB_SG_DMA
            hal_usbhost_sg_chan_n_handler(i);
#else
            hal_usbhost_chan_n_handler(i);
#endif
        }
    }
}

static void hal_usbhost_irq_handler(void)
{
    uint32_t status;

    // Store interrupt flag and reset it
    status = usbc->GINTSTS;
    usbc->GINTSTS = status;

    status &= (usbc->GINTMSK & (USBC_PRTINT | USBC_HCHINT | USBC_DISCONNINT));

    USBHOST_TRACE(1, "%s: 0x%08X", __FUNCTION__, status);

    if (status & USBC_DISCONNINT) {
        hal_usbhost_disconn_handler();
        return;
    }
    if (status & USBC_PRTINT) {
        hal_usbhost_port_handler();
    }
    if (status & USBC_HCHINT) {
        hal_usbhost_chan_handler();
    }
}

static void hal_usbhost_timeout(void *param)
{
    uint8_t chan = (uint8_t)(uint32_t)param;

    USBHOST_TRACE(21, "%s:%u:%c: state=%d", __FUNCTION__,
        chan, chan_desc[chan].type.ep_in ? 'I' : 'O', chan_desc[chan].state);

    // Disable chan in xfer state only
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_XFER) {
        return;
    }

    _disable_timer_and_chan_with_cb(chan);
}

#ifdef PMU_USB_PIN_CHECK
static void hal_usbhost_pin_status_change(enum PMU_USB_PIN_CHK_STATUS_T status)
{
    USBHOST_TRACE(24, "%s: status=%d", __FUNCTION__, status);

    if (plug_handler) {
        if (status == PMU_USB_PIN_CHK_DEV_CONN) {
            plug_handler(HAL_USBHOST_PLUG_IN);
        } else if (status == PMU_USB_PIN_CHK_DEV_DISCONN) {
            plug_handler(HAL_USBHOST_PLUG_OUT);
        }
    }
}
#endif

void hal_usbhost_detect(enum HAL_USBHOST_PLUG_STATUS_T status, HAL_USBHOST_PLUG_HANDLER handler)
{
#ifdef PMU_USB_PIN_CHECK
    enum PMU_USB_PIN_CHK_STATUS_T pmu_status;

    USBHOST_FUNC_ENTRY_TRACE(23);

    if (status == HAL_USBHOST_PLUG_IN) {
        pmu_status = PMU_USB_PIN_CHK_DEV_CONN;
    } else if (status == HAL_USBHOST_PLUG_OUT) {
        pmu_status = PMU_USB_PIN_CHK_DEV_DISCONN;
    } else {
        pmu_status = PMU_USB_PIN_CHK_NONE;
    }

    plug_handler = handler;
    if (handler && pmu_status != PMU_USB_PIN_CHK_NONE) {
        pmu_usb_config_pin_status_check(pmu_status, hal_usbhost_pin_status_change, true);
    } else {
        pmu_usb_disable_pin_status_check();
    }
#else
    ASSERT(false, "No aux usb pin status check support");
#endif
}

void hal_usbhost_sleep(void)
{
    USBHOST_FUNC_ENTRY_TRACE(22);

    if (usbhost_opened) {
        hal_usbhost_port_suspend();
#ifdef PMU_USB_PIN_CHECK
        hal_cmu_clock_disable(HAL_CMU_MOD_H_USBC);
        hal_cmu_clock_disable(HAL_CMU_MOD_O_USB);
        pmu_usb_config_pin_status_check(PMU_USB_PIN_CHK_DEV_DISCONN, hal_usbhost_pin_status_change, true);
#endif

#ifdef CHIP_HAS_USBPHY
        // Disable dig phy clock
        usbphy_sleep();
#endif
    }
}

void hal_usbhost_wakeup(void)
{
    USBHOST_FUNC_ENTRY_TRACE(22);

    if (usbhost_opened) {
#ifdef CHIP_HAS_USBPHY
        // Enable dig phy clock
        usbphy_wakeup();
#endif

#ifdef PMU_USB_PIN_CHECK
        pmu_usb_disable_pin_status_check();
        hal_cmu_clock_enable(HAL_CMU_MOD_H_USBC);
        hal_cmu_clock_enable(HAL_CMU_MOD_O_USB);
#endif
        hal_usbhost_port_resume();
    }
}

#ifdef USB_SG_DMA
static void hal_usbhost_xfer_desc_fill(struct HAL_USBHOST_QTD_T *desc_list, uint32_t desc_idx,
    uint8_t *data_buff, uint32_t size, uint32_t flags)
{
    if (!(flags & HAL_USBHOST_XFER_DESC_FLAG_CONT)) {
        desc_list[desc_idx].buffer = (uint8_t *)(ADDR_CPU_TO_DEV((uint32_t)data_buff));
    }

    // Reset the status
    desc_list[desc_idx].status_val = 0;
    if (flags & HAL_USBHOST_XFER_DESC_FLAG_IN) {
        desc_list[desc_idx].in_non_iso.xfer_size = size;
        if (flags & HAL_USBHOST_XFER_DESC_FLAG_IOC) {
            desc_list[desc_idx].in_non_iso.intr_cplt = 1;
        }
        if (flags & HAL_USBHOST_XFER_DESC_FLAG_HOC) {
            desc_list[desc_idx].in_non_iso.intr_cplt = 1;
            desc_list[desc_idx].in_non_iso.eol = 1;
        }
        desc_list[desc_idx].in_non_iso.active = 1;
    } else {
        desc_list[desc_idx].out_non_iso.xfer_size = size;
        if (flags & HAL_USBHOST_XFER_DESC_FLAG_SETUP) {
            desc_list[desc_idx].out_non_iso.is_setup = 1;
        }
        if (flags & HAL_USBHOST_XFER_DESC_FLAG_IOC) {
            desc_list[desc_idx].out_non_iso.intr_cplt = 1;
        }
        if (flags & HAL_USBHOST_XFER_DESC_FLAG_HOC) {
            desc_list[desc_idx].out_non_iso.intr_cplt = 1;
            desc_list[desc_idx].out_non_iso.eol = 1;
        }
        desc_list[desc_idx].out_non_iso.active = 1;
    }
}

static int hal_usbhost_periodic_schedule_init(uint8_t chan, const struct HAL_USBHOST_CHAN_TYPE_T *type)
{
    uint32_t interval_value;
    uint32_t interval_frame_list;
    int i;
    uint32_t lock;
    int ret = 0;
    uint8_t sched_info_val = 0xff;

    lock = int_lock();

    if (chan_desc[chan].type.interval == 0) {
        ret = 1;
        goto _exit;
    }

    if ((type->ep_type  == HAL_USBHOST_EP_INT) && (device_speed != HAL_USBHOST_SPEED_HIGH)) {
        interval_value = chan_desc[chan].type.interval;
    } else {
        // In hs mode, interval is from 1 to 16 according to USB spec. But we only support to 7
        // becaus of the limit HAL_USBC_FRAME_LIST_NUM.
        if (chan_desc[chan].type.interval > 7) {
            ret = 2;
            goto _exit;
        }
        interval_value = (1 << (chan_desc[chan].type.interval - 1));
    }
    chan_desc[chan].period.interval = interval_value;
    chan_desc[chan].period.min_qtd_num = interval_value;
    if ((type->ep_type == HAL_USBHOST_EP_ISO) && (device_speed != HAL_USBHOST_SPEED_HIGH)) {
        chan_desc[chan].period.min_qtd_num = (interval_value > 2) ? interval_value : 2;
    }

    // Periodic Frame List works with USB frames. For HS endpoints we must divide interval[microframes] by 8 to get interval[frames]
    interval_frame_list = interval_value;
    if (device_speed == HAL_USBHOST_SPEED_HIGH) {
        interval_frame_list = (interval_value / 8) ? (interval_value / 8) : 1;
    }
    ASSERT(interval_frame_list <= HAL_USBC_FRAME_LIST_NUM, "interval exceeds the max frame list num");

    //set the frame list frame_schedule_info for the channel
    for (i = 0; i < HAL_USBC_FRAME_LIST_NUM; i += interval_frame_list) {
        frame_list[i] |= (1 << chan);
    }

    // for hs ep, we must write to sched_info field of HCTSIZ register to schedule microframes
    if (device_speed == HAL_USBHOST_SPEED_HIGH) {
        if (interval_value >= 8) {
            sched_info_val = 0x01; // 0b00000001; 1 token every 8 microframes
        } else if (interval_value >= 4) {
            sched_info_val = 0x11; // 0b00010001; 1 token every 4 microframes
        } else if (interval_value >= 2) {
            sched_info_val = 0x55; // 0b01010101; 1 token every 2 microframes
        } else {
            sched_info_val = 0xff; // 0b11111111; 1 token every microframe
        }

        usbc->HCSR[chan].HCTSIZn = SET_BITFIELD(usbc->HCSR[chan].HCTSIZn, USBC_HCTSIZN_SCHED, sched_info_val);

        if (interval_value <= 8) {
            chan_desc[chan].period.min_qtd_num = 8;
        }
        chan_desc[chan].period.uframe_mask = sched_info_val;
    }

#ifdef USB_ISO
    if (type->ep_type == HAL_USBHOST_EP_ISO) {
        for (i = 0; i < HAL_USBHOST_MAX_ISO_CHAN_NUM; i++) {
            if (iso_resource[i].state == HAL_USBHOST_CHAN_IDLE) {
                iso_resource[i].state = HAL_USBHOST_CHAN_ALLOC;
                break;
            }
        }
        if (i == HAL_USBHOST_MAX_ISO_CHAN_NUM) {
            // release the chan's framelist sched_info
            for (i = 0; i < HAL_USBC_FRAME_LIST_NUM; i += interval_frame_list) {
                frame_list[i] &= ~(1 << chan);
            }
            ret = 3;
            goto _exit;
        }

        chan_desc[chan].period.xfer = iso_resource[i].iso_xfer;
        chan_desc[chan].iso_result = iso_resource[i].iso_result;
        chan_desc[chan].chan_flag.flags.isoc.resource_index = i;
    }
#endif

_exit:
    int_unlock(lock);

    return ret;
}

/* function: according to ep type get the size of qtd memory needed to alloc
 * return: the size of allocated memory(Bytes). The size is more than zero.
*/
int hal_usbhost_calc_qtd_size(enum HAL_USBHOST_EP_TYPE_T ep_type)
{
    uint8_t qtd_num = 0;

    switch (ep_type) {
    case HAL_USBHOST_EP_CTRL:
        qtd_num = HAL_USBC_XFER_LIST_NUM_CTRL;
        break;
    case HAL_USBHOST_EP_BULK:
        qtd_num = HAL_USBC_XFER_LIST_NUM_BULK;
        break;
    case HAL_USBHOST_EP_ISO:
        qtd_num = HAL_USBC_XFER_LIST_NUM_ISOC;
        break;
    case HAL_USBHOST_EP_INT:
        qtd_num = HAL_USBC_XFER_LIST_NUM_INT;
        break;
    default:
        USBHOST_TRACE(0, "%s:ep type error", __FUNCTION__);
        return -1;
    }

    return (qtd_num * sizeof(struct HAL_USBHOST_QTD_T));
}

/* qtd_list allocation requirements:
 * 1. Aligned according to macro HAL_USBC_QTD_LIST_MEM_ALIGN; Default it needs 512 aligned.
 * 2. Size of allocated qtd can be acquired according to hal_usbhost_calc_qtd_size();
 * 3. The allocated memory of qtd needs to be uncached.
 */
int hal_usbhost_sg_alloc_chan(uint8_t *chan, const struct HAL_USBHOST_CHAN_TYPE_T *type, void *qtd_list)
{
    int ret = 0;

    if (!chan || !type || !qtd_list) {
        return 1;
    }

    if (((uint32_t)qtd_list) & (HAL_USBC_QTD_LIST_MEM_ALIGN - 1)) {
        return 2;
    }

    ret = hal_usbhost_get_chan(chan);
    if (ret) {
        ret = 3;
        goto _exit;
    }

    chan_desc[*chan].xfer_desc_list = (struct HAL_USBHOST_QTD_T *)qtd_list;

    ret = hal_usbhost_init_chan(*chan, type);
    if (ret) {
        chan_desc[*chan].xfer_desc_list = NULL;
        hal_usbhost_free_chan(*chan);
        ret = 4;
    }

_exit:
    return ret;
}

int hal_usbhost_sg_free_chan(uint8_t chan)
{
    uint32_t lock;
    int ret = 0;
    int i;
    enum HAL_USBHOST_EP_TYPE_T ep_type;

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }

    lock = int_lock();
    if (chan_desc[chan].state == HAL_USBHOST_CHAN_XFER) {
        _disable_timer_and_chan(chan);
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;
        USBHOST_TRACE(0, "%s: Auto halt the chan %d.", __FUNCTION__, chan);
    }

    chan_desc[chan].xfer_desc_list = NULL;

    ep_type = chan_desc[chan].type.ep_type;
    if (ep_type == HAL_USBHOST_EP_ISO || ep_type == HAL_USBHOST_EP_INT) {
        for (i = 0; i < HAL_USBC_FRAME_LIST_NUM; i++) {
            frame_list[i] &= ~(1 << chan);
        }
    }

#ifdef USB_ISO
    if ((ep_type == HAL_USBHOST_EP_ISO) && (chan_desc[chan].state > HAL_USBHOST_CHAN_ALLOC)) {
        i = chan_desc[chan].chan_flag.flags.isoc.resource_index;
        if (iso_resource[i].state == HAL_USBHOST_CHAN_ALLOC) {
            iso_resource[i].state = HAL_USBHOST_CHAN_IDLE;
            chan_desc[chan].period.xfer = NULL;
            chan_desc[chan].iso_result = NULL;
        }
    }
#endif

    ret = hal_usbhost_free_chan(chan);
    if (ret) {
        ret = 2;
    }

    int_unlock(lock);

    return ret;
}

static void descriptor_fill_ctrl(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer)
{
    uint32_t flags = HAL_USBHOST_XFER_DESC_FLAG_HOC;
    struct HAL_USBHOST_QTD_T *desc_list = chan_desc[chan].xfer_desc_list;

    if (xfer->pid == HAL_USBHOST_PID_SETUP) {
        flags |= HAL_USBHOST_XFER_DESC_FLAG_SETUP;
    }

    hal_usbhost_xfer_desc_fill(desc_list, 0, xfer->buf, xfer->size, flags);
}

static void descriptor_fill_bulk(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer)
{
    // Only add a zero length packet if OUT and transfer length is multiple of EP's MPS
    bool zero_len_packet;
    bool is_in = chan_desc[chan].type.ep_in;
    uint16_t mps = chan_desc[chan].type.mps;
    struct HAL_USBHOST_QTD_T *desc_list = chan_desc[chan].xfer_desc_list;

    memset((void *)desc_list, 0, HAL_USBC_XFER_LIST_NUM_BULK * sizeof(struct HAL_USBHOST_QTD_T));

    zero_len_packet = !is_in && xfer->size && !(xfer->size % mps);

    if (is_in) {
        hal_usbhost_xfer_desc_fill(desc_list, 0, xfer->buf, xfer->size, HAL_USBHOST_XFER_DESC_FLAG_HOC
            | HAL_USBHOST_XFER_DESC_FLAG_IN);
    } else {
        if (zero_len_packet) {
            // add a zero length packet, so two descriptors are used.
            hal_usbhost_xfer_desc_fill(desc_list, 0, xfer->buf, xfer->size, 0);
            hal_usbhost_xfer_desc_fill(desc_list, 1, NULL, 0, HAL_USBHOST_XFER_DESC_FLAG_HOC);
        } else {
            // Zero length packet not required. One descriptor is enough.
            hal_usbhost_xfer_desc_fill(desc_list, 0, xfer->buf, xfer->size, HAL_USBHOST_XFER_DESC_FLAG_HOC);
        }
    }

    // Update transfer flag
    chan_desc[chan].chan_flag.flags.bulk.zero_len_packet = zero_len_packet;
}

/** To reduce the frequency of interrupt, the input param is a continuous data buffer that contains N periodic packets.
** For out direct, it cannot support transfer unequal length packet.
*/
static int descriptor_fill_isoc(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer, uint8_t xfer_num)
{
    uint16_t pkg_idx;
    uint16_t desc_idx = 0;
    int bytes_filled;
    uint8_t i;
    int xfer_len;
    uint32_t flags;
    bool is_in = chan_desc[chan].type.ep_in;
    struct HAL_USBHOST_QTD_T *desc_list = chan_desc[chan].xfer_desc_list;

    memset((void *)desc_list, 0, HAL_USBC_XFER_LIST_NUM_ISOC * sizeof(struct HAL_USBHOST_QTD_T));

    for (i = 0; i < xfer_num; i++) {
        bytes_filled = 0;
        if ((0 == xfer[i].num_isoc_packets) || (xfer[i].size % xfer[i].num_isoc_packets != 0)) {
            return 1;
        }
        xfer_len = xfer[i].size / xfer[i].num_isoc_packets;
        flags = (is_in) ? HAL_USBHOST_XFER_DESC_FLAG_IN : 0;
        for (pkg_idx = 0; pkg_idx < xfer[i].num_isoc_packets; pkg_idx++) {
            if (desc_idx > (HAL_USBC_XFER_LIST_NUM_ISOC - 1)) {
                USBHOST_TRACE(0,"%s: desc_idx overflow, value:%d", __FUNCTION__, desc_idx);
                return 2;
            }
            if (pkg_idx == (xfer[i].num_isoc_packets - 1)) {
                // last packet in current xfer, set the IOC flag
                flags |= HAL_USBHOST_XFER_DESC_FLAG_IOC;
                // save the last desc's idx for current xfer
                chan_desc[chan].period.desc_stop_idx[i] = desc_idx;
            }
            hal_usbhost_xfer_desc_fill(desc_list, desc_idx, &xfer[i].buf[bytes_filled], xfer_len, flags);

            bytes_filled += xfer_len;
            desc_idx += chan_desc[chan].period.interval;
        }
    }

    // Update transfer flag
    chan_desc[chan].chan_flag.flags.isoc.num_qtds = desc_idx; // used for setting the CTD

    return 0;
}

static int descriptor_fill_int(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer)
{
    uint16_t desc_idx;
    int bytes_filled;
    uint8_t num_qtds;
    uint16_t total;
    uint32_t flags;
    bool zero_len_packet;
    uint32_t mod_mps;
    uint16_t mps = chan_desc[chan].type.mps;
    bool is_in = chan_desc[chan].type.ep_in;
    struct HAL_USBHOST_QTD_T *desc_list = chan_desc[chan].xfer_desc_list;

    if (!xfer->size) {
        return 1;
    }

    mod_mps = xfer->size % mps;
    // Only add a zero length packet if OUT,and transfer length is multiple of EP's MPS
    zero_len_packet = !is_in && !mod_mps;
    num_qtds = xfer->size / mps;
    if (!is_in && mod_mps) {
        num_qtds++; // Add a short packet for the remainder in out direction
    }

    total = (zero_len_packet) ? num_qtds + 1 : num_qtds;
    if (total > HAL_USBC_XFER_LIST_NUM_INT) {
        return 2;
    }

    flags = (is_in) ? HAL_USBHOST_XFER_DESC_FLAG_IN : 0;
    bytes_filled = 0;
    for (desc_idx = 0; desc_idx < num_qtds - 1; desc_idx++) {
        hal_usbhost_xfer_desc_fill(desc_list, desc_idx, &xfer->buf[bytes_filled], mps, flags);
        bytes_filled += mps;
    }

    //fill last qtd and zero length pkg
    if (zero_len_packet) {
        // fill the last data packet
        hal_usbhost_xfer_desc_fill(desc_list, num_qtds - 1, &xfer->buf[bytes_filled], xfer->size - bytes_filled, flags);
        // set last zero pkg
        hal_usbhost_xfer_desc_fill(desc_list, num_qtds, NULL, 0, HAL_USBHOST_XFER_DESC_FLAG_HOC);
    } else {
        flags |= HAL_USBHOST_XFER_DESC_FLAG_HOC;
        hal_usbhost_xfer_desc_fill(desc_list, num_qtds - 1, &xfer->buf[bytes_filled], xfer->size - bytes_filled, flags);
    }

    // Update transfer flag
    chan_desc[chan].chan_flag.flags.val = 0;
    chan_desc[chan].chan_flag.flags.intr.num_qtds = num_qtds;
    chan_desc[chan].chan_flag.flags.intr.zero_len_packet = zero_len_packet;

    return 0;
}

static int descriptor_fill(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer, uint8_t xfer_num)
{
    enum HAL_USBHOST_EP_TYPE_T ep_type = chan_desc[chan].type.ep_type;
    int ret = 0;

    if (!xfer) {
        return 1;
    }

    switch (ep_type) {
    case HAL_USBHOST_EP_CTRL:
        descriptor_fill_ctrl(chan, xfer);
        break;
    case HAL_USBHOST_EP_BULK:
        descriptor_fill_bulk(chan, xfer);
        break;
    case HAL_USBHOST_EP_ISO:
        ret = descriptor_fill_isoc(chan, xfer, xfer_num);
        if (ret) {
            ret = 2;
        }
        break;
    case HAL_USBHOST_EP_INT:
        ret = descriptor_fill_int(chan, xfer);
        if (ret) {
            ret = 3;
        }
        break;
    default:
        USBHOST_TRACE(0, "%s:ep type error", __FUNCTION__);
        return 4;
    }

    return ret;
}

static void hal_usbhost_chan_set_pid(uint8_t chan, enum HAL_USBHOST_PID_TYPE_T pid)
{
    enum HAL_USBHOST_PID_TYPE_T pid_set;

    if (chan_desc[chan].state < HAL_USBHOST_CHAN_INIT || pid == HAL_USBHOST_PID_AUTO) {
        return;
    }

    if (pid == HAL_USBHOST_PID_DATA0) {
        pid_set = HAL_USBHOST_PID_DATA0;
    } else {
        pid_set = HAL_USBHOST_PID_DATA1;
    }

    usbc->HCSR[chan].HCTSIZn = SET_BITFIELD(usbc->HCSR[chan].HCTSIZn, USBC_HCTSIZN_PID, pid_set);
}

static void hal_usbhost_chan_activate(uint8_t chan, struct HAL_USBHOST_QTD_T *desc_list, uint8_t list_len,
    uint8_t start_idx, uint8_t multi_cnt)
{
    USBHOST_TRACE(6, "%s: list_len=%d", __FUNCTION__, list_len);

    // set start address of the qtd list and the CTD
    usbc->HCSR[chan].HCDMAn = ADDR_CPU_TO_DEV((((uint32_t)desc_list) & ~(HAL_USBC_QTD_LIST_MEM_ALIGN - 1))
        | USBC_HCDMAN_CTD(start_idx));
    // set the qtd list length NTD
    usbc->HCSR[chan].HCTSIZn = SET_BITFIELD(usbc->HCSR[chan].HCTSIZn, USBC_HCTSIZN_NTD, list_len - 1);
    // set the MC
#ifdef USB_HIGH_SPEED
    ASSERT((multi_cnt >= 1) && (multi_cnt <= 3), "%s: MC error", __FUNCTION__);
#else
    ASSERT(multi_cnt == 1, "%s: MC error", __FUNCTION__);
#endif
    usbc->HCSR[chan].HCCHARn = SET_BITFIELD(usbc->HCSR[chan].HCCHARn, USBC_HCCHARN_EC, multi_cnt);

    // set the chan eanble
    usbc->HCSR[chan].HCCHARn |= USBC_HCCHARN_CHENA;
}

static void descriptor_exec(uint8_t chan)
{
    uint32_t start_idx = 0;
    int desc_list_len;
    uint8_t multi_cnt = 1;
    enum HAL_USBHOST_EP_TYPE_T ep_type = chan_desc[chan].type.ep_type;

    switch (ep_type) {
    case HAL_USBHOST_EP_CTRL:
        if (chan_desc[chan].xfer.pid == HAL_USBHOST_PID_SETUP) {
            hal_usbhost_chan_set_pid(chan, HAL_USBHOST_PID_DATA0);
        } else {
            hal_usbhost_chan_set_pid(chan, HAL_USBHOST_PID_DATA1);
        }
        desc_list_len = 1;
        break;
    case HAL_USBHOST_EP_BULK:
        desc_list_len = (chan_desc[chan].chan_flag.flags.bulk.zero_len_packet) ? HAL_USBC_XFER_LIST_NUM_BULK : 1;
        break;
    case HAL_USBHOST_EP_ISO:
        // set MC for high bandwidth
        multi_cnt = chan_desc[chan].period.xfer[0].multi_cnt;
        desc_list_len = chan_desc[chan].chan_flag.flags.isoc.num_qtds;
        break;
    case HAL_USBHOST_EP_INT:
        multi_cnt = chan_desc[chan].xfer.multi_cnt;
        desc_list_len = (chan_desc[chan].chan_flag.flags.intr.zero_len_packet) ?
            chan_desc[chan].chan_flag.flags.intr.num_qtds + 1 : chan_desc[chan].chan_flag.flags.intr.num_qtds;
        break;
    default:
        USBHOST_TRACE(0, "%s:ep type error", __FUNCTION__);
        return;
    }

    hal_usbhost_chan_activate(chan, chan_desc[chan].xfer_desc_list, desc_list_len, start_idx, multi_cnt);
}

static void descriptor_continue(uint8_t chan, struct HAL_USBHOST_XFER_T *xfer, uint16_t stop_idx, bool is_in)
{
    enum HAL_USBHOST_EP_TYPE_T ep_type = chan_desc[chan].type.ep_type;
    struct HAL_USBHOST_QTD_T *desc_list = chan_desc[chan].xfer_desc_list;
    uint16_t pkg_idx;
    int16_t desc_idx;
    uint32_t xfer_size;
    uint32_t flags = 0;
    uint32_t bytes_filled = 0;

    if (ep_type != HAL_USBHOST_EP_ISO) {
        return;
    }

    if (is_in) {
        flags |= HAL_USBHOST_XFER_DESC_FLAG_IN;
    }
    xfer_size = xfer->size / xfer->num_isoc_packets;
    // get start desc idx for the current xfer
    desc_idx = stop_idx - chan_desc[chan].period.interval * (xfer->num_isoc_packets - 1);
    ASSERT(desc_idx >= 0, "%s: desc_idx is error %d", __FUNCTION__, desc_idx);
    for (pkg_idx = 0; pkg_idx < xfer->num_isoc_packets; pkg_idx++) {
        if (pkg_idx == (xfer->num_isoc_packets - 1)) {
            flags |= HAL_USBHOST_XFER_DESC_FLAG_IOC;
        }
        hal_usbhost_xfer_desc_fill(desc_list, desc_idx, &xfer->buf[bytes_filled], xfer_size, flags);

        bytes_filled += xfer_size;
        desc_idx += chan_desc[chan].period.interval;
    }
}

static void hal_usbhost_xfer_desc_parse(struct HAL_USBHOST_QTD_T *desc_list, uint32_t desc_idx,
    uint32_t *xfer_rem_len, uint8_t *status)
{
    // status is the same regardless of IN or OUT
    if (status) {
        if (desc_list[desc_idx].in_non_iso.active) {
            *status = HAL_USBHOST_TRANS_STATUS_NOT_EXECUTED;
        } else {
            *status = desc_list[desc_idx].in_non_iso.rx_status;
        }
    }

    if (xfer_rem_len) {
        *xfer_rem_len = desc_list[desc_idx].in_non_iso.xfer_size;
    }
}

static void descriptor_parse_ctrl(uint8_t chan, enum HAL_USBHOST_XFER_ERR_T error)
{
    uint32_t rem_len;
    uint8_t desc_status;
    HAL_USBHOST_XFER_COMPL_HANDLER handler;
    uint8_t *buf;
    int xfer_size;

    handler = chan_desc[chan].xfer.handler;
    buf = chan_desc[chan].xfer.buf;
    xfer_size = chan_desc[chan].xfer.size;

    hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, 0, &rem_len, &desc_status);
    if (desc_status != HAL_USBHOST_TRANS_STATUS_SUCCESS) {
        USBHOST_TRACE(0, "%s:desc_parse check descriptor status is %d", __FUNCTION__, desc_status);
    }

    // clear the desc list
    memset((void *)chan_desc[chan].xfer_desc_list, 0,
        HAL_USBC_XFER_LIST_NUM_CTRL * sizeof(struct HAL_USBHOST_QTD_T));

    chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;

    if (handler) {
        handler(chan, buf, xfer_size - rem_len, error);
    }
}

static void descriptor_parse_bulk(uint8_t chan, enum HAL_USBHOST_XFER_ERR_T error)
{
    uint32_t rem_len;
    uint8_t desc_status;
    HAL_USBHOST_XFER_COMPL_HANDLER handler;
    uint8_t *buf;
    int xfer_size;

    handler = chan_desc[chan].xfer.handler;
    buf = chan_desc[chan].xfer.buf;
    xfer_size = chan_desc[chan].xfer.size;

    hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, 0, &rem_len, &desc_status);
    if (desc_status != HAL_USBHOST_TRANS_STATUS_SUCCESS) {
        USBHOST_TRACE(0, "%s:desc_parse check descriptor status is %d", __FUNCTION__, desc_status);
    }

    // clear the desc list
    memset((void *)chan_desc[chan].xfer_desc_list, 0,
        HAL_USBC_XFER_LIST_NUM_BULK * sizeof(struct HAL_USBHOST_QTD_T));

    chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;

    if (handler) {
        handler(chan, buf, xfer_size - rem_len, error);
    }
}

static void _descriptor_parse_isoc_deal(uint8_t chan, uint8_t xfer_index, enum HAL_USBHOST_XFER_ERR_T error)
{
    uint8_t desc_status;
    uint8_t *buf;
    bool is_in;
    int num_isoc_packets;
    uint8_t desc_stop_idx;
    int16_t desc_idx;
    uint32_t xfer_len;
    uint16_t pkg_idx;
    uint32_t rem_len;
    HAL_USBHOST_ISO_COMPL_HANDLER handler;
    struct HAL_USBHOST_XFER_T *xfer;
    struct HAL_USBHOST_ISO_XFER_UPDATE_T xfer_update = {0};
    struct HAL_USBHOST_ISO_XFER_RESULT_T *iso_result = NULL;

    xfer = &chan_desc[chan].period.xfer[xfer_index];
    desc_stop_idx = chan_desc[chan].period.desc_stop_idx[xfer_index];

    // parse current xfer's descritptor list
    num_isoc_packets = xfer->num_isoc_packets;
    iso_result = chan_desc[chan].iso_result;
    is_in = chan_desc[chan].type.ep_in;
    desc_idx = desc_stop_idx - chan_desc[chan].period.interval * (num_isoc_packets - 1);
    ASSERT(desc_idx >= 0, "%s: desc_idx is error %d", __FUNCTION__, desc_idx);
    xfer_len = xfer->size / num_isoc_packets;
    buf = xfer->buf;
    handler = xfer->iso_handler;

    // parse every descriptor in the current xfer
    for (pkg_idx = 0; pkg_idx < num_isoc_packets; pkg_idx++) {
        hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, desc_idx, &rem_len, &desc_status);
        if (desc_status != HAL_USBHOST_TRANS_STATUS_SUCCESS) {
            USBHOST_TRACE(7, "[WARNING]desc_idx=%d, desc_status=%d", desc_idx, desc_status);
        }

        iso_result[pkg_idx].buf = &buf[pkg_idx * xfer_len];
        iso_result[pkg_idx].len = xfer_len;
        iso_result[pkg_idx].actual_num_bytes = xfer_len - rem_len;
        iso_result[pkg_idx].status = desc_status;

        desc_idx += chan_desc[chan].period.interval;
    }

    if (error != HAL_USBHOST_XFER_ERR_NONE) {
        _disable_chan(chan);
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;
        if (handler) {
            handler(chan, iso_result, num_isoc_packets, error, &xfer_update);
        }
        return;
    }

    if (handler) {
        handler(chan, iso_result, num_isoc_packets, error, &xfer_update);
    }

    if (!handler || !xfer_update.buf || (xfer->size != xfer_update.size)) {
        _disable_chan(chan);
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;
        USBHOST_TRACE(0, "%s: New xfer param is error!", __FUNCTION__);
        return;
    }
    // update xfer
    xfer->buf = xfer_update.buf;
    xfer->size = xfer_update.size;
    // re-enable the qTD
    if (error == HAL_USBHOST_XFER_ERR_NONE) {
        descriptor_continue(chan, xfer, desc_stop_idx, is_in);
    }
}

static void descriptor_parse_isoc(uint8_t chan, uint8_t stop_idx, enum HAL_USBHOST_XFER_ERR_T error)
{
    uint8_t last_xfer_idx;
    uint8_t last_stop_idx;
    uint8_t next_xfer_idx;
    uint16_t current_frnum;
    bool is_first;
    uint8_t desc_status;
    uint8_t loop_cnt = 0;
    uint8_t current_stop_idx;

    ASSERT(stop_idx < chan_desc[chan].chan_flag.flags.isoc.num_qtds, "%s[1]: stop idx:%d",
        __FUNCTION__, stop_idx);

    hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, stop_idx, NULL, &desc_status);
    if (desc_status != HAL_USBHOST_TRANS_STATUS_NOT_EXECUTED) {
        // further inspection
        current_stop_idx = GET_BITFIELD(usbc->HCSR[chan].HCDMAn, USBC_HCDMAN_CTD);
        if (current_stop_idx != stop_idx) {
            ASSERT(current_stop_idx < chan_desc[chan].chan_flag.flags.isoc.num_qtds, "%s[2]: stop idx:%d",
                __FUNCTION__, current_stop_idx);
            hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, current_stop_idx, NULL, &desc_status);
            stop_idx = current_stop_idx;
        }
    }

    // get current sof num
    current_frnum = GET_BITFIELD(usbc->HFNUM, USBC_HFNUM_FRNUM);
    USBHOST_TRACE(7, "start_frnum=%d, frnum=%d, stop_idx=%d", chan_desc[chan].current_frnum, current_frnum, stop_idx);

    last_stop_idx = chan_desc[chan].chan_flag.flags.isoc.last_stop_idx;
    last_xfer_idx = chan_desc[chan].chan_flag.flags.isoc.last_xfer_idx;
    is_first = chan_desc[chan].period.is_first;
    next_xfer_idx = (last_xfer_idx + 1) % chan_desc[chan].period.xfer_num;
    if ((error == HAL_USBHOST_XFER_ERR_NONE) && (desc_status == HAL_USBHOST_TRANS_STATUS_NOT_EXECUTED)) {
        if (is_first) {
            chan_desc[chan].period.is_first = false;
            hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list,
                    chan_desc[chan].period.desc_stop_idx[next_xfer_idx], NULL, &desc_status);
            if (desc_status == HAL_USBHOST_TRANS_STATUS_NOT_EXECUTED) { // It means that starts transfer from the next xfer.
                last_stop_idx = (chan_desc[chan].period.desc_stop_idx[next_xfer_idx] + 1)
                    % chan_desc[chan].chan_flag.flags.isoc.num_qtds;
                chan_desc[chan].chan_flag.flags.isoc.last_xfer_idx = next_xfer_idx;
                next_xfer_idx = (next_xfer_idx + 1) % chan_desc[chan].period.xfer_num;
                hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list,
                        chan_desc[chan].period.desc_stop_idx[next_xfer_idx], NULL, &desc_status);
                if (desc_status == HAL_USBHOST_TRANS_STATUS_NOT_EXECUTED) {
                    ASSERT(false, "%s:The first transfer error!!", __FUNCTION__);
                }
            }
        }

        // start parse xfer idx
        if (stop_idx > last_stop_idx) { // It's not rewinding
            while (chan_desc[chan].period.desc_stop_idx[next_xfer_idx] < stop_idx &&
                loop_cnt < chan_desc[chan].period.xfer_num) {
                _descriptor_parse_isoc_deal(chan, next_xfer_idx, error);
                chan_desc[chan].chan_flag.flags.isoc.last_xfer_idx = next_xfer_idx; // update last xfer index
                next_xfer_idx = (next_xfer_idx + 1) % chan_desc[chan].period.xfer_num;
                loop_cnt++;
            }
        } else { // It's rewinding
            while (next_xfer_idx < chan_desc[chan].period.xfer_num &&
                loop_cnt < chan_desc[chan].period.xfer_num) {
                _descriptor_parse_isoc_deal(chan, next_xfer_idx, error);
                chan_desc[chan].chan_flag.flags.isoc.last_xfer_idx = next_xfer_idx;
                next_xfer_idx++;
                loop_cnt++;
            }
            next_xfer_idx = 0;
            while (chan_desc[chan].period.desc_stop_idx[next_xfer_idx] < stop_idx &&
                loop_cnt < chan_desc[chan].period.xfer_num) {
                _descriptor_parse_isoc_deal(chan, next_xfer_idx, error);
                chan_desc[chan].chan_flag.flags.isoc.last_xfer_idx = next_xfer_idx; // update last xfer index
                next_xfer_idx = (next_xfer_idx + 1) % chan_desc[chan].period.xfer_num;
                loop_cnt++;
            }
        }
    } else {
        if (error == HAL_USBHOST_XFER_ERR_NONE) {
            error = HAL_USBHOST_XFER_ERR_NO_FREE_QTD;
            USBHOST_TRACE(0, "It has no free qtd because of disable irq too long maybe.last_frnum=%d, current_frnum=%d",
                chan_desc[chan].current_frnum, current_frnum);
        }
        _descriptor_parse_isoc_deal(chan, next_xfer_idx, error);
    }

    // update frnum
    chan_desc[chan].current_frnum = current_frnum;
    chan_desc[chan].chan_flag.flags.isoc.last_stop_idx = stop_idx;
}

static void descriptor_parse_int(uint8_t chan, uint8_t stop_idx, enum HAL_USBHOST_XFER_ERR_T error)
{
    uint32_t rem_len;
    uint8_t desc_status;
    HAL_USBHOST_XFER_COMPL_HANDLER handler;
    uint8_t *buf;
    uint32_t actual_xfer_len = 0;
    int i;
    struct HAL_USBHOST_XFER_T *xfer = &chan_desc[chan].xfer;
    bool is_in = chan_desc[chan].type.ep_in;
    uint16_t mps = chan_desc[chan].type.mps;

    ASSERT(stop_idx <= (chan_desc[chan].chan_flag.flags.intr.num_qtds), "%s: stop idx:%d",
        __FUNCTION__, stop_idx);
    if (error != HAL_USBHOST_XFER_ERR_NONE) {
        for (i = 0; i < stop_idx; i++) {
            hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, i, &rem_len, &desc_status);
            actual_xfer_len += (mps - rem_len);
        }
        goto _exit;
    }

    if (is_in) {
        if (stop_idx > 0) { // this is an early stop (short packet)
            for (i = 0; i < stop_idx - 1; i++) { // check all packets before the short
                hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, i, &rem_len, &desc_status);
                ASSERT(rem_len == 0 && desc_status == HAL_USBHOST_TRANS_STATUS_SUCCESS,  "%s:%d",
                    __FUNCTION__, __LINE__);
                actual_xfer_len += mps;
            }
            // check the short pkg
            hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, stop_idx - 1, &rem_len, &desc_status);
            ASSERT(rem_len > 0 && desc_status == HAL_USBHOST_TRANS_STATUS_SUCCESS, "%s:%d",
                __FUNCTION__, __LINE__);
            actual_xfer_len += (mps - rem_len);
        } else {
            // check that all but the last pkg
            for (i = 0; i < chan_desc[chan].chan_flag.flags.intr.num_qtds - 1; i++) {
                hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, i, &rem_len, &desc_status);
                ASSERT(rem_len == 0 && desc_status == HAL_USBHOST_TRANS_STATUS_SUCCESS, "%s:%d",
                    __FUNCTION__, __LINE__);
            }
            // check the last pkg
            hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list,
                chan_desc[chan].chan_flag.flags.intr.num_qtds - 1, &rem_len, &desc_status);
            ASSERT(desc_status == HAL_USBHOST_TRANS_STATUS_SUCCESS,  "%s:%d", __FUNCTION__, __LINE__);
            // All packets except last must be MPS. So just deduct the remaining length
            // of the last packet to get actual number of bytes
            actual_xfer_len = xfer->size - rem_len;
        }
    } else {
        // OUT INTR transfers can only complete successfully if all packets have been transmitted. Double check
        for (i = 0; i < chan_desc[chan].chan_flag.flags.intr.num_qtds; i++) {
            hal_usbhost_xfer_desc_parse(chan_desc[chan].xfer_desc_list, i, &rem_len, &desc_status);
            ASSERT(rem_len == 0 && desc_status == HAL_USBHOST_TRANS_STATUS_SUCCESS,  "%s:%d",
                __FUNCTION__, __LINE__);
        }
        actual_xfer_len = xfer->size;
    }

_exit:
    // clear the desc list
    memset((void *)chan_desc[chan].xfer_desc_list, 0,
        HAL_USBC_XFER_LIST_NUM_INT * sizeof(struct HAL_USBHOST_QTD_T));

    chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;

    handler = xfer->handler;
    buf = xfer->buf;
    if (handler) {
        handler(chan, buf, actual_xfer_len, error);
    }
}

static void descriptor_parse(uint8_t chan, uint8_t stop_idx, enum HAL_USBHOST_XFER_ERR_T error)
{
    enum HAL_USBHOST_EP_TYPE_T ep_type = chan_desc[chan].type.ep_type;

    switch (ep_type) {
    case HAL_USBHOST_EP_CTRL:
        descriptor_parse_ctrl(chan, error);
        break;
    case HAL_USBHOST_EP_BULK:
        descriptor_parse_bulk(chan, error);
        break;
    case HAL_USBHOST_EP_ISO:
        descriptor_parse_isoc(chan, stop_idx, error);
        break;
    case HAL_USBHOST_EP_INT:
        descriptor_parse_int(chan, stop_idx, error);
        break;
    default:
        USBHOST_TRACE(0, "%s:ep type error", __FUNCTION__);
        break;
    }
}

static void hal_usbhost_sg_chan_n_handler(uint8_t chan)
{
    uint32_t raw_irq;
    uint8_t stop_idx;
    enum HAL_USBHOST_XFER_ERR_T error = HAL_USBHOST_XFER_ERR_QTY;
    const char ep_dir_c = chan_desc[chan].type.ep_in ? 'I' : 'O';

    raw_irq = usbc->HCSR[chan].HCINTn;
    usbc->HCSR[chan].HCINTn = raw_irq;
    // CTD points to the next descriptor to execute
    stop_idx = GET_BITFIELD(usbc->HCSR[chan].HCDMAn, USBC_HCDMAN_CTD);
    USBHOST_TRACE(6, "%s:%u:%c, raw_irq=0x%x", __FUNCTION__, chan, ep_dir_c, raw_irq);

    if (raw_irq & HAL_USBHOST_CHAN_INT_ERROR_MSK) {
        ASSERT(raw_irq & USBC_HCINTN_CHHLTD, "An error should have halted the channel, raw_irq=0x%x", raw_irq);
        error = hal_usbhost_get_xfer_error(raw_irq);
    } else if (raw_irq & USBC_HCINTN_CHHLTD) {
        if (raw_irq & USBC_HCINTN_XFERCOMPL) {
            error = HAL_USBHOST_XFER_ERR_NONE;
        } else {
            USBHOST_TRACE(0, "%s:%u:%c: Bad irq = 0x%08X", __FUNCTION__, chan, ep_dir_c, raw_irq);
        }
    } else if (raw_irq & USBC_HCINTN_XFERCOMPL) { // for iso transfer, it may only has complete irq without halt irq
        error = HAL_USBHOST_XFER_ERR_NONE;
    } else {
        ASSERT(0, "%s:%u:%c: Bad irq = 0x%08X", __FUNCTION__, chan, ep_dir_c, raw_irq);
    }

    if (error == HAL_USBHOST_XFER_ERR_QTY) {
        // It may be host-initiated halt. If started xfer, should not occur this.
        USBHOST_TRACE(0, "[WARNING]:%s:%u:%c: raw_irq=0x%08X", __FUNCTION__, chan, ep_dir_c, raw_irq);
        return;
    }

    // Stop xfer timer
    if (chan_desc[chan].type.ep_type != HAL_USBHOST_EP_ISO) {
        if (chan_desc[chan].xfer.timeout_ms != HAL_USBHOST_NO_TIMEOUTS) {
            hwtimer_stop(usbhost_timer[chan]);
        }
    }

    descriptor_parse(chan, stop_idx, error);
}

int hal_usbhost_sg_non_isoc_start_xfer(uint8_t chan, const struct HAL_USBHOST_XFER_T *xfer)
{
    uint16_t mps;
    uint32_t lock;
    uint32_t ms = HAL_USBHOST_TIMEOUT_MS;
    int ret = 0;

    USBHOST_TRACE(6, "%s:%u: size=%u mc=%u pid=%u",
        __FUNCTION__, chan, xfer->size, xfer->multi_cnt, xfer->pid);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }
    if (chan_desc[chan].state != HAL_USBHOST_CHAN_INIT) {
        return 2;
    }
    if (chan_desc[chan].type.ep_type >= HAL_USBHOST_EP_QTY || chan_desc[chan].type.ep_type == HAL_USBHOST_EP_ISO) {
        return 3;
    }
    if (!chan_desc[chan].xfer_desc_list) {
        return 4;
    }
    if (usbc->HCSR[chan].HCCHARn & USBC_HCCHARN_CHENA) {
        return 5;
    }

    if (xfer->size > SG_MAX_XFER_NONISOC_SIZE) {
        return 6;
    }

    if (chan_desc[chan].type.ep_in) {
        mps = chan_desc[chan].type.mps;
        if (!mps || (xfer->size % mps)) {
            return 7;
        }
    }

    if (chan_desc[chan].type.ep_type == HAL_USBHOST_EP_INT) {
        if (xfer->multi_cnt > 1) {
            return 8;
        }
    }
    lock = int_lock();

    chan_desc[chan].state = HAL_USBHOST_CHAN_XFER;
    chan_desc[chan].start_xfer_size = xfer->size;
    memcpy(&chan_desc[chan].xfer, xfer, sizeof(chan_desc[chan].xfer));
    __DMB();

    ret = descriptor_fill(chan, xfer, 1);
    if (ret) {
        ret = 9;
        goto _exit;
    }

    descriptor_exec(chan);

    if (xfer->timeout_ms) {
        ms = xfer->timeout_ms;
    }
    if (ms != HAL_USBHOST_NO_TIMEOUTS) {
        hwtimer_start(usbhost_timer[chan], MS_TO_TICKS(ms));
    }

_exit:
    if (ret) {
        chan_desc[chan].state = HAL_USBHOST_CHAN_INIT;
    }

    int_unlock(lock);

    return ret;
}

#ifdef USB_ISO
int hal_usbhost_sg_isoc_start_xfer(uint8_t chan, const struct HAL_USBHOST_XFER_T xfer[], uint8_t xfer_num)
{
    uint16_t mps;
    uint32_t lock;
    int ret = 0;
    uint32_t total_transfer_size;
    uint32_t total_qtd_num = 0;
    int i;
    uint16_t current_frnum;
    uint16_t start_frnum; // start schedule frnum
    uint16_t start_qtd_idx;

    USBHOST_TRACE(7, "%s: xfer_num=%d", __FUNCTION__, xfer_num);

    if (chan >= MAX_CHAN_NUM) {
        return 1;
    }

    lock = int_lock();

    if (chan_desc[chan].state != HAL_USBHOST_CHAN_INIT) {
        ret = 2;
        goto _exit;
    }
    if (chan_desc[chan].type.ep_type != HAL_USBHOST_EP_ISO) {
        ret = 3;
        goto _exit;
    }
    if (usbc->HCSR[chan].HCCHARn & USBC_HCCHARN_CHENA) {
        ret = 4;
        goto _exit;
    }
    if (xfer_num > HAL_USBHOST_MAX_ISO_XFER_NUM) {
        ret = 5;
        goto _exit;
    }
    if (!chan_desc[chan].xfer_desc_list || !chan_desc[chan].period.xfer || !chan_desc[chan].iso_result) {
        ret = 6;
        goto _exit;
    }

    mps = chan_desc[chan].type.mps;
    if (!mps) {
        ret = 7;
        goto _exit;
    }
    for (i = 0; i < xfer_num; i++) {
        total_transfer_size = mps * xfer[i].multi_cnt * xfer[i].num_isoc_packets;
        total_qtd_num += (xfer[i].num_isoc_packets * chan_desc[chan].period.interval);

        if (chan_desc[chan].type.ep_in && (total_transfer_size != xfer[i].size)) {
            ret = 8;
            goto _exit;
        }
        if (!chan_desc[chan].type.ep_in && (xfer[i].size > total_transfer_size)) {
            ret = 9;
            goto _exit;
        }
    }

    if ((total_qtd_num < chan_desc[chan].period.min_qtd_num) || (total_qtd_num > HAL_USBC_XFER_LIST_NUM_ISOC)) {
        ret = 10;
        goto _exit;
    }

    if (total_qtd_num & (total_qtd_num - 1)) {
        ret = 11;
        goto _exit;
    }

    memcpy((void *)chan_desc[chan].period.xfer, (void *)xfer, xfer_num * sizeof(struct HAL_USBHOST_XFER_T));
    chan_desc[chan].period.xfer_num = xfer_num;
    __DMB();

    ret = descriptor_fill(chan, xfer, xfer_num);
    if (ret) {
        ret = 12;
        goto _exit;
    }

    descriptor_exec(chan);

    current_frnum = GET_BITFIELD(usbc->HFNUM, USBC_HFNUM_FRNUM);
    // calc the start qtd_index, schedule from the next frame
    if (device_speed == HAL_USBHOST_SPEED_HIGH) {
        start_frnum = (current_frnum / 8 + 1) * 8 % 0x4000;
    } else {
        start_frnum = (current_frnum + 1) % 0x4000;
    }

    start_qtd_idx = start_frnum % chan_desc[chan].chan_flag.flags.isoc.num_qtds;
    for (i = 0; i < chan_desc[chan].period.xfer_num; i++) {
        if (start_qtd_idx <= chan_desc[chan].period.desc_stop_idx[i]) {
            i = (i) ? (i - 1) : (chan_desc[chan].period.xfer_num - 1);
            break;
        }
    }
    ASSERT(i < chan_desc[chan].period.xfer_num, "%s:Not find the last_xfer_idx, i=%d, start_qtd_idx=%d, frnum=%d",
        __FUNCTION__, i, start_qtd_idx, current_frnum);

    chan_desc[chan].period.is_first = true;
    chan_desc[chan].chan_flag.flags.isoc.last_stop_idx = start_qtd_idx;
    chan_desc[chan].chan_flag.flags.isoc.last_xfer_idx = i;
    chan_desc[chan].current_frnum = current_frnum;
    chan_desc[chan].state = HAL_USBHOST_CHAN_XFER;

_exit:
    int_unlock(lock);

    return ret;
}
#endif

#endif

#endif // USB_BASE

#endif // CHIP_HAS_USB
