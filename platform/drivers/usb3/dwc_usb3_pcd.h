/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef _DWC_USB3_PCD_H_
#define _DWC_USB3_PCD_H_

#ifdef __cplusplus
    extern "C" {
#endif

#include <stddef.h>
#include <cmsis.h>
#include <string.h>
#include "dwc_usb3_desc.h"
#include "dwc_usb3_list.h"
#include "dwc_usb3_reg.h"
#include "hal_trace.h"
#include "hal_timer.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

/** @name Error Codes */
/** @{ */
#define DWC_E_INVALID           22
#define DWC_E_NO_MEMORY         12
#define DWC_E_NO_DEVICE         19
#define DWC_E_NOT_SUPPORTED     95
#define DWC_E_TIMEOUT           110
#define DWC_E_BUSY              16
#define DWC_E_AGAIN             11
#define DWC_E_RESTART           85
#define DWC_E_ABORT             103
#define DWC_E_SHUTDOWN          108
#define DWC_E_NO_DATA           61
#define DWC_E_DISCONNECT        104
#define DWC_E_UNKNOWN           22
#define DWC_E_NO_STREAM_RES     63
#define DWC_E_COMMUNICATION     70
#define DWC_E_OVERFLOW          75
#define DWC_E_PROTOCOL          71
#define DWC_E_IN_PROGRESS       115
#define DWC_E_PIPE              32
#define DWC_E_IO                5
#define DWC_E_NO_SPACE          28
#define DWC_E_DOMAIN            33
/** @} */

/**
 * The number of DMA Descriptors (TRBs) to allocate for each endpoint type.
 * NOTE: The driver currently supports more than 1 TRB for Isoc EPs only.
 * So the values for Bulk and Intr must be 1.
 */
#define DWC_NUM_BULK_TRBS       1
#define DWC_NUM_INTR_TRBS       1
#define DWC_NUM_ISOC_TRBS       32

#define UNUSE(x)    (void)x

#ifndef NULL
#if defined(__cplusplus)
#define NULL 0
#else
#define NULL ((void *)0)
#endif
#endif

    /** Write memory barrier macro */
#define wmb()                   __DMB();

/** Data type for DMA addresses */
typedef unsigned long           dwc_dma_t;
#define DWC_DMA_ADDR_INVALID    (~(dwc_dma_t)0)

/**
 * These parameters may be specified when loading the module. They define how
 * the dwc_usb3 controller should be configured. The parameter values are passed
 * to the CIL initialization routine dwc_usb3_pcd_common_init().
 */
typedef struct dwc_usb3_core_params {
    int burst;
    int newcore;
    int phy;
    int wakeup;
    int pwrctl;
    int lpmctl;
    int phyctl;
    int usb2mode;
    int hibernate;
    int hiberdisc;
    int clkgatingen;
    int ssdisquirk;
    int nobos;
    int loop;
    int nump;
    int newcsr;
    int rxfsz;
    int txfsz[16];
    int txfsz_cnt;
    int baseline_besl;
    int deep_besl;
    int besl;
    int ebc;
} dwc_usb3_core_params_t;

/**
 * Platform-specific USB endpoint
 */
typedef struct usb_ep {
    const void    *desc;
    const void    *comp_desc;
    unsigned    maxpacket:16;
    uint8_t        address;
} usb_ep_t;

/**
 * Platform-specific USB request
 */
typedef struct usb_request {
    void        *buf;
    unsigned    length;
    dwc_dma_t    dma;

    unsigned    stream_id:16;
    unsigned    zero:1;

    void        (*complete)(usb_ep_t *ep, struct usb_request *req);

    int        status;
    unsigned    actual;
} usb_request_t;

/**
 * Function driver API routines
 */

/**
 * @file
 *
 * This file contains the structures, constants, and interfaces for
 * the Perpherial Contoller Driver (PCD).
 *
 * The Peripheral Controller Driver (PCD) for Linux will implement the
 * Gadget API, so that the existing Gadget drivers can be used. For
 * the Mass Storage function, the File-backed USB Storage Gadget (FBS)
 * driver will be used. The FBS driver supports the Control-Bulk (CB),
 * Control-Bulk-Interrupt (CBI), and Bulk-Only transports.
 *
 */

/** Maximum number of Tx FIFOs. Depends on the RTL configuration. No way to
 * probe the value at runtime
 */
#define DWC_MAX_TX_FIFOS            16

/** Maximum number of physical EPs. Depends on the RTL configuration. No way to
 * probe the value at runtime
 */
#define DWC_MAX_PHYS_EP             32

/** Maximum number of data buffers per TRB. OS/application specific */
#define DWC_MAX_DATA_BUFS           13

/** Maximum number of EPs, defined by USB spec */
#define DWC_MAX_EPS                 16

/** Maxpacket size for EP0, defined by USB3 spec */
#define DWC_MAX_EP0_SIZE            512

/** Maxpacket size for any EP, defined by USB3 spec */
#define DWC_SS_MAX_PACKET_SIZE      1024

/** Maxpacket size for any EP, defined by USB3 spec */
#define DWC_HS_MAX_PACKET_SIZE      512

/** Maxpacket size for any EP, defined by USB3 spec */
#define DWC_FS_MAX_PACKET_SIZE      64

/**
 * States of EP0
 */
typedef enum ep0_state {
    EP0_IDLE,
    EP0_IN_DATA_PHASE,
    EP0_OUT_DATA_PHASE,//2
    EP0_IN_WAIT_GADGET,
    EP0_OUT_WAIT_GADGET,
    EP0_IN_WAIT_NRDY,
    EP0_OUT_WAIT_NRDY,
    EP0_IN_STATUS_PHASE,
    EP0_OUT_STATUS_PHASE,//8
    EP0_STALL,
} ep0state_e;

typedef enum pcd_state {
    USB3_STATE_UNCONNECTED,    /* no host */
    USB3_STATE_POWERED,
    USB3_STATE_DEFAULT,
    USB3_STATE_ADDRESSED,
    USB3_STATE_CONFIGURED,
} pcdstate_e;

struct dwc_usb3_pcd;
struct dwc_usb3_device;    /* so the simulation code can include just this file */

/**
 * The <code>dwc_req</code> structure represents the state of a single
 * transfer request when acting in device mode. It contains the data items
 * needed for a request to be started and completed.
 */
typedef struct dwc_req {
    dwc_usb3_dma_desc_t *trb;    /**< TRB or TRB chain for this req */
    dwc_dma_t trbdma;        /**< DMA address of TRB or TRB chain */
    uint32_t length;            /**< total length of data bufs */
    uint32_t actual;            /**< actual amt of data transferred */
    uint32_t stream;            /**< stream # of this request */

    int flags;    /**< request flags - bits 8-31 are OS-specific */
#define DWC_PCD_REQ_ZERO        0x001
#define DWC_PCD_REQ_STARTED     0x002
#define DWC_PCD_REQ_MAP_DMA     0x100
#define DWC_PCD_REQ_IN          0x200

    int numbuf;                /**< number of data bufs */
    char *buf[DWC_MAX_DATA_BUFS];        /**< data buffers */
    dwc_dma_t bufdma[DWC_MAX_DATA_BUFS];    /**< DMA addrs of data bufs */
    uint32_t buflen[DWC_MAX_DATA_BUFS];        /**< length of data bufs */
} dwc_req_t;

/** dwc_usb3 request structure.
 * This structure is used to form a list of requests.
 */
typedef struct dwc_usb3_pcd_req {
    /** dwc_usb3 request data */
    dwc_req_t dwc_req;

    /* ==== The rest is OS-specific ==== */

    /** List entry for EP queue */
    DWC_CIRCLEQ_ENTRY(dwc_usb3_pcd_req) entry;
    /** USB request */
    struct usb_request usb_req;
} dwc_usb3_pcd_req_t;

/**
 * The <code>dwc_ep</code> structure represents the state of a single EP
 * when acting in device mode. It contains the data items needed for an EP
 * to be activated and transfer packets.
 */
typedef struct dwc_ep {
    /** Pointer to PCD */
    struct dwc_usb3_pcd *pcd;

    /** Pointer to OUT EP register */
    dwc_usb3_dev_ep_regs_t __iomem *out_ep_reg;

    /** Pointer to IN EP register */
    dwc_usb3_dev_ep_regs_t __iomem *in_ep_reg;

    /** Physical EP number */
    uint8_t phys;

    /** USB EP number */
    uint8_t num;

    /** EP type: 0 - Control, 1 - ISOC, 2 - BULK, 3 - INTR */
    uint8_t type;

    /** 'bInterval' value for Isoc EPs */
    uint8_t intvl;

    /** Max Packet bytes */
    uint16_t maxpacket;

    /** 'mult' value for SS Isoc EPs */
    uint8_t mult;

    /** Max burst size for SS EPs (0 - 15, actual burst is 1 - 16) */
    uint8_t maxburst;

    /** Number of streams for SS Bulk EPs (0 - 16, actual number is 2^n) */
    uint8_t num_streams;

    /** Tx FIFO # for IN EPs */
    uint8_t tx_fifo_num;

    /** @{ */
    /** Transfer Resource Index from the Start Transfer command */
    uint8_t tri_out;
    uint8_t tri_in;
    /** @} */

    /** @{ */
    /** Status of the queue */
    unsigned int stopped            : 1;
    unsigned int disabling          : 1;
    unsigned int queue_sof          : 1;
    /** @} */

    /** @{ */
    /** Send ZLP */
    unsigned int send_zlp           : 1;

    /** Stall clear flag */
    unsigned int stall_clear_flag   : 1;

    /** True if 3-stage control transfer */
    unsigned int three_stage        : 1;

    /** True if transfer has been started on EP */
    unsigned int xfer_started       : 1;
    /** @} */

    /** EP direction 0 = OUT */
    unsigned int is_in              : 1;

    /** EP active */
    unsigned int active             : 1;

    /** True if TRB array has a link TRB at the end */
    unsigned int desc_link          : 1;

    /** DATA start PID for INTR and BULK EP */
    unsigned int data_pid_start     : 1;

    /** EP has been enabled for this configuration */
    unsigned int ena_once           : 1;

    /** EP was in stalled state when entering hibernation */
    unsigned int stalled_save       : 1;

    /** @{ */
    /** Saved parameters from the last DEPCFG for this EP. Used when
     * resetting the sequence number
     */
    uint32_t param0out;
    uint32_t param1out;
    uint32_t param0in;
    uint32_t param1in;
    /** @} */

    /** EP state, saved across core hibernation */
    uint32_t save_state;

    /** Pointer to USB EP descriptor */
    const usb_endpoint_descriptor_t *usb_ep_desc;

    /** @{ */
    /** Array of DMA descriptors (TRBs) for this EP */
    dwc_usb3_dma_desc_t *dma_desc;
    dwc_dma_t dma_desc_dma;
    int desc_size;
    int num_desc;
    /** @} */

    /** Number of DMA descriptors available */
    int desc_avail;

    /** Index to next free DMA descriptor in array */
    int desc_idx;

    /** Index to DMA descriptor that was active before hibernation */
    int hiber_desc_idx;

    /* ==== The rest is OS-specific ==== */

    /** Condition variable for EPCMD_CMPL interrupt */
    uint32_t condition;

    /** Queue of dwc_usb3_pcd_reqs */

    DWC_CIRCLEQ_HEAD(circleq, dwc_usb3_pcd_req) queue;

} dwc_ep_t;

/** PCD EP structure.
 * This structure describes an EP, there is an array of EP pointers in the
 * PCD structure.
 */
typedef struct dwc_usb3_pcd_ep {
    /** dwc_usb3 EP data */
    dwc_ep_t dwc_ep;

    /* ==== The rest is OS-specific ==== */

    /** USB EP */
    struct usb_ep usb_ep;
} dwc_usb3_pcd_ep_t;

/** @{ */
/** PCD EP accessor functions */
#define dwc_usb3_pcd_ep_to_pcd(pcd_ep)      ((pcd_ep)->dwc_ep.pcd)
#define dwc_usb3_pcd_ep_num(pcd_ep)         ((pcd_ep)->dwc_ep.num)
#define dwc_usb3_pcd_ep_type(pcd_ep)        ((pcd_ep)->dwc_ep.type)
#define dwc_usb3_pcd_ep_is_in(pcd_ep)       ((pcd_ep)->dwc_ep.is_in)
/** @} */

struct dwc_hiber_scratchpad_array {
    uint64_t    dma_addr[15];
};

/** dwc_usb3 PCD Structure.
 * This structure encapsulates the data for the dwc_usb3 PCD.
 */
typedef struct dwc_usb3_pcd {
    /** The hal otg device pointer */
    struct dwc_usb3_device *usb3_dev;

    /** USB3 link state */
    int link_state;

    //lock
    unsigned int lock;

    /** State of the device */
    pcdstate_e state;

    /** State of EP0 */
    ep0state_e ep0state;

    /** EP0 Status Request is pending */
    unsigned int ep0_status_pending         : 1;

    /** Indicates when SET CONFIGURATION Request is in process */
    unsigned int request_config             : 1;

    /** State of the Remote Wakeup Enable */
    unsigned int remote_wakeup_enable       : 1;

    /** State of the Latency Tolerance Messaging Enable */
    unsigned int ltm_enable                 : 1;

    /** True if we should send an LPM notification after the status stage */
    unsigned int send_lpm                   : 1;

    /** True if ready for remote wakeup request from user */
    unsigned int wkup_rdy                   : 1;

    /** True if we have enabled some EPs */
    unsigned int eps_enabled                : 1;

    /** True if UTE has made some config changes */
    unsigned int ute_change                 : 1;

#ifdef DWC3_STAR_9000463548_WORKAROUND
    unsigned int configuring                : 1;
#endif

#ifdef CONFIG_USB3_OTG
    /** Set when user writes to 'hnp' sysfs attribute */
    unsigned int wants_host                 : 1;

    /** For set feature (b_hnp_enable) */
    unsigned int b_hnp_enable               : 1;
#endif
    /** EP0 */
    dwc_usb3_pcd_ep_t *ep0;

    /** Array of OUT EPs (not including EP0) */
    dwc_usb3_pcd_ep_t *out_ep[DWC_MAX_EPS - 1];

    /** Array of IN EPs (not including EP0) */
    dwc_usb3_pcd_ep_t *in_ep[DWC_MAX_EPS - 1];

    /** Pointer to device Global registers.
     * Device Global Registers starting at offset 700h
     */
    dwc_usb3_dev_global_regs_t __iomem *dev_global_regs;

    /** Device Logical OUT EP-Specific Registers 800h-9ECh */
    dwc_usb3_dev_ep_regs_t __iomem *out_ep_regs;

    /** Device Logical IN EP-Specific Registers 810h-9FCh */
    dwc_usb3_dev_ep_regs_t __iomem *in_ep_regs;

    /** @{ */
    /** Scratchpad buffers for hibernation support */
    void *hiber_scratchpad[15];
    struct dwc_hiber_scratchpad_array *hiber_scratchpad_array;
    dwc_dma_t hiber_scratchpad_array_dma;
    /** @} */

    /** @{ */
    /** EP0 state, saved across core hibernation */
    uint32_t ep0_out_save_state;
    uint32_t ep0_in_save_state;
    /** @} */

    /** 'dummy' request, for EP0 only */
    dwc_usb3_pcd_req_t *ep0_req;

#ifdef DWC_UTE
    /** size of Rx FIFO, requested by UTE */
    unsigned rxf_size;

    /** size of Tx FIFOs, requested by UTE */
    unsigned txf_size[DWC_MAX_TX_FIFOS];

    /** mapping of Tx FIFO for each physical EP, requested by UTE */
    unsigned txf_map[DWC_MAX_PHYS_EP];

    /** Rx FIFO default size */
    unsigned def_rxf_size;

    /** Tx FIFOs, default size */
    unsigned def_txf_size[DWC_MAX_TX_FIFOS];
#endif

    /** @{ */
    /** Thresholding enable flags and length variables */
    uint16_t rx_thr_en;
    uint16_t iso_tx_thr_en;
    uint16_t non_iso_tx_thr_en;
    uint16_t rx_thr_length;
    uint16_t tx_thr_length;
    /** @} */

    /** Device configuration information */
    uint8_t speed;    /**< Device Speed - 0:Unk 1:LS 2:FS 3:HS 4:Var 5:SS */
    uint8_t num_out_eps;    /**< Number # of Rx EP range: 0-15 except ep0 */
    uint8_t num_in_eps;    /**< Number # of Tx EP range: 0-15 except ep0 */

    /** The TEST mode to enter when test_mode_tasklet is executed */
    uint8_t test_mode;

    /** Count of pending Requests */
    unsigned request_pending;

    /* ==== The rest is OS-specific ==== */
#ifdef SELA_PLATFORM
    /** Limit the number of EPs to speed up simulation */
    int max_in_eps, max_out_eps;

    /** Pointers for passing event codes back to the test code */
    int *dev_event, *ep_event;
#endif

    /** Tasklet to defer starting of TEST mode transmissions until
     * Status Phase has been completed
     */
    //struct tasklet_struct test_mode_tasklet;     TODO unsupported

    /**
     * Pointers to the DMA Descriptors for EP0 Control transfers
     * (virtual and physical)
     */

    /** @{ */
    /** Descriptor for SETUP packets */
    dwc_usb3_dma_desc_t *ep0_setup_desc;
    dwc_dma_t ep0_setup_desc_dma;
    /** @} */

    /** @{ */
    /** Descriptor for Data Out or Status Out phases */
    dwc_usb3_dma_desc_t *ep0_out_desc;
    dwc_dma_t ep0_out_desc_dma;
    /** @} */

    /** @{ */
    /** Descriptor for Data In or Status In phases */
    dwc_usb3_dma_desc_t *ep0_in_desc;
    dwc_dma_t ep0_in_desc_dma;
    /** @} */

    /** @{ */
    /** Data packet buffer used to return data for GET_STATUS and
     *  GET_DESCRIPTOR(BOS) up to 512 bytes in length
     */
    char *ep0_status_buf;
    dwc_dma_t ep0_status_buf_dma;
#define DWC_STATUS_BUF_SIZE 512
    /** @} */

    /** @{ */
    /** SETUP packet buffer for EP0 */
    union dwc_setup_pkt {
        usb_device_request_t req;
        uint32_t d32[2];
        char d8[8];
    } *ep0_setup_pkt;
    dwc_dma_t ep0_setup_pkt_dma;
    /** @} */
} dwc_usb3_pcd_t;

/** @{ */
/** PCD accessor functions */
#define dwc_usb3_ep0_setup_desc(pcd)        (pcd)->ep0_setup_desc
#define dwc_usb3_ep0_setup_desc_dma(pcd)    (pcd)->ep0_setup_desc_dma
#define dwc_usb3_ep0_out_desc(pcd)          (pcd)->ep0_out_desc
#define dwc_usb3_ep0_out_desc_dma(pcd)      (pcd)->ep0_out_desc_dma
#define dwc_usb3_ep0_in_desc(pcd)           (pcd)->ep0_in_desc
#define dwc_usb3_ep0_in_desc_dma(pcd)       (pcd)->ep0_in_desc_dma
#define dwc_usb3_ep0_setup_pkt(pcd)         (pcd)->ep0_setup_pkt
#define dwc_usb3_ep0_setup_pkt_dma(pcd)     (pcd)->ep0_setup_pkt_dma
/** @} */

/**
 * This structure is a wrapper that encapsulates the driver components used to
 * manage a single dwc_usb3 controller.
 */
typedef struct dwc_usb3_device {
    /**
     * OS-specific stuff. KEEP THIS AT THE VERY BEGINNING OF THE DEVICE
     * STRUCT. OSes such as FreeBSD and NetBSD require this.
     */

    /** Base address returned from ioremap() */
    volatile uint8_t __iomem *base;
    volatile uint8_t __iomem *gasket_base;

    /** Offset to 'gasket' registers (Synopsys FPGA only) */
    int gasket_ofs;

    /* ==== End of OS-specific stuff ==== */

    /** Count of threads inside Gadget API */
    int hiber_cnt;

    /** Hibernation state */
    int hibernate;

#define DWC_HIBER_AWAKE             0
#define DWC_HIBER_ENTER_NOSAVE      1
#define DWC_HIBER_ENTER_SAVE        2
#define DWC_HIBER_SLEEPING          3
#define DWC_HIBER_WAIT_LINK_UP      4
#define DWC_HIBER_WAIT_U0           5
#define DWC_HIBER_SS_DIS_QUIRK      6

    int pme_ready;

    /** PCD structure */
    struct dwc_usb3_pcd pcd;

    /** Value from SNPSID register */
    uint32_t snpsid;

    /** Parameters that define how the core should be configured */
    dwc_usb3_core_params_t *core_params;

    /** Core Global registers starting at offset 100h */
    dwc_usb3_core_global_regs_t __iomem *core_global_regs;

#ifdef SSIC
    dwc_usb3_ssic_regs_t __iomem *ssic_regs;
#endif

    /** @{ */
#define DWC_EVENT_BUF_SIZE    256    // size in dwords
#define DWC_NUM_EVENT_BUFS    1
    /** Event Buffers for receiving interrupts. Up to 32 buffers are
     * supported by the hardware, but we only use 1.
     */
    uint32_t *event_ptr[DWC_NUM_EVENT_BUFS];
    uint32_t *event_buf[DWC_NUM_EVENT_BUFS];
    dwc_dma_t event_buf_dma[DWC_NUM_EVENT_BUFS];
    /** @} */

    /** Total RAM for FIFOs (Bytes) */
    uint16_t total_fifo_size;

    /** Size of Rx FIFO (Bytes) */
    uint16_t rx_fifo_size;

    /** @{ */
    /** Hardware Configuration - stored here for convenience */
    uint32_t hwparams0;
    uint32_t hwparams1;
    uint32_t hwparams2;
    uint32_t hwparams3;
    uint32_t hwparams4;
    uint32_t hwparams5;
    uint32_t hwparams6;
    uint32_t hwparams7;
    uint32_t hwparams8;
    /** @} */

    /** @{ */
    /** Register state, saved across core hibernation */
    uint32_t dcfg_save;
    uint32_t dctl_save;
    uint32_t gtxfifosiz0_save;
    uint32_t gtxfifosiz1_save;
    uint32_t gtxfifosiz2_save;
    uint32_t gtxfifosiz3_save;
    uint32_t grxfifosiz0_save;
    uint32_t guctl_save;
    uint32_t guctl1_save;
    /** @} */

    /** @{ */
    /** Hooks for customizing device initialization. See
     *  dwc_usb3_pcd_device_init() in cil.c to see how these work.
     */
    void (*soft_reset_hook)(struct dwc_usb3_device *dev, int softrst, int rstor);
    void (*phy_config_hook)(struct dwc_usb3_device *dev, int softrst, int rstor);
    void (*fifo_sizing_hook)(struct dwc_usb3_device *dev, int softrst, int rstor);
    void (*gctl_init_hook)(struct dwc_usb3_device *dev, int softrst, int rstor);
    void (*set_address_hook)(struct dwc_usb3_device *dev, int softrst, int rstor);
    void (*ep0_start_hook)(struct dwc_usb3_device *dev, int softrst, int rstor);
    /** @} */

    /** Value to write into the DCTL HIRD_Thresh field on register
     * initialization. If 0 then a default value of 0x1c will be used.
     */
    uint32_t hird_thresh;

    /** Values to write into GSBUSCFG0 and GSBUSCFG1 on initialization or
     * when exiting from hibernation. 'program_gsbuscfg' below must also be
     * set to 1 to enable the writing of these values.
     */
    uint32_t gsbuscfg0;
    uint32_t gsbuscfg1;

    /** True if common functionality has been initialized */
    unsigned int cmn_initialized            : 1;

    /** True if Gadget has been initialized */
    unsigned int gadget_initialized         : 1;

    /** True if PCD has been initialized */
    unsigned int pcd_initialized            : 1;

    /** True if common IRQ handler has been installed */
    unsigned int cmn_irq_installed          : 1;

    /** True if sysfs functions have been installed */
    unsigned int sysfs_initialized          : 1;

    /** True if waiting for connect before resuming from hibernation */
    unsigned int hiber_wait_connect         : 1;

    /** True if waiting for U0 state before sending remote wake */
    unsigned int hiber_wait_u0              : 1;

    /** True if GBUSCFG0/GBUSCFG1 should be written with the above
     * values when exiting hibernation */
    unsigned int program_gsbuscfg           : 1;
} dwc_usb3_device_t;

/** @file
 */
#ifndef offsetof
#define offsetof(type, member) ((long) &((type *) 0)->member)
#endif

/** Wrapper routine for _handshake() */
#define handshake(_dev_, _ptr_, _mask_, _done_)    \
    _handshake(_dev_, _ptr_, _mask_, _done_)

/** Takes a usb req pointer and returns the associated pcd req pointer */
#define dwc_usb3_get_pcd_req(usbreq)            \
    ((dwc_usb3_pcd_req_t *)((char *)(usbreq) -    \
        offsetof(struct dwc_usb3_pcd_req, usb_req)))

/** Takes a usb ep pointer and returns the associated pcd ep pointer */
#define dwc_usb3_get_pcd_ep(usbep)            \
    ((dwc_usb3_pcd_ep_t *)((char *)(usbep) -    \
        offsetof(struct dwc_usb3_pcd_ep, usb_ep)))

/** @{ */
/**
 * Register read/write.
 */
static inline uint32_t usb3_rd32(volatile uint32_t __iomem *adr)
{
    return *adr;
}

static inline void usb3_wr32(volatile uint32_t __iomem *adr, uint32_t val)
{
    *adr = val;
}

#define dwc_init_spinlock(d, p)             do {*p = 0;} while (0)
#define dwc_acquire_spinlock(d, p)          do {(*p) = int_lock();} while (0)
#define dwc_release_spinlock(d, p)          do { if (p)  int_unlock(*p);} while (0)
#define dwc_acquire_spinlock_irq(d, p, f)   do { if (f) dwc_acquire_spinlock(d, p); } while (0)
#define dwc_release_spinlock_irq(d, p, f)   do { if (f) dwc_release_spinlock(d, p); } while (0)
//#define DWC3_STAR_9000463548_WORKAROUND

/**
 * Non-sleeping delays. Block
 */
#define usb3_udelay(us)                     do {hal_sys_timer_delay_us(us);} while (0)
#define usb3_mdelay(ms)                     do {hal_sys_timer_delay_us(ms*1000);} while (0)

/**
 * Sleeping delay. Thread suspend
 */
#define usb3_msleep(ms)                     do {osDelay(ms);} while (0)

/** Prefix string for print macros */
#define USB3_LOG_LEVEL  15  //error+warn+print
#define USB3_TRACE(mask, str, ...)           \
    { if (USB3_LOG_LEVEL & (1 << mask)) { TR_INFO(TR_MOD(HAL), str, ##__VA_ARGS__); } }
#define USB3_FUNC_ENTRY_TRACE(mask)          \
    { if (USB3_LOG_LEVEL & (1 << mask)) { FUNC_ENTRY_TRACE(); } }

#define USB3_ERROR(fmt,...)                 USB3_TRACE(0,  fmt, ##__VA_ARGS__)
#define USB3_WARN(fmt,...)                  USB3_TRACE(1,  fmt, ##__VA_ARGS__)
#define USB3_PRINT(fmt,...)                 USB3_TRACE(2,  fmt, ##__VA_ARGS__)
#define USB3_INFO(fmt,...)                  USB3_TRACE(3,  fmt, ##__VA_ARGS__)
#define USB3_DEBUG(fmt,...)                 USB3_TRACE(4,  fmt, ##__VA_ARGS__)
#define USB3_ERROR_CONDITION(conditon,  fmt, ...)  \
do { \
    if (conditon) {   \
        ASSERT(0, fmt, ##__VA_ARGS__);  \
    }   \
} while (0)

#define USB3_WARN_CONDITION(conditon,  fmt, ...)  \
do { \
    if (conditon) {   \
        USB3_WARN(fmt, ##__VA_ARGS__);  \
    }   \
} while (0)

void dwc_usb3_ep0_activate(dwc_usb3_pcd_t *pcd, int restore);
void dwc_usb3_ep_activate(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
     int restore);
void dwc_usb3_ep_reactivate(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_stop_all_xfers(dwc_usb3_pcd_t *pcd);
void dwc_usb3_complete_request(dwc_usb3_pcd_t *pcd,
          dwc_usb3_pcd_ep_t *ep, uint32_t event);
dwc_usb3_pcd_ep_t *dwc_usb3_get_out_ep(dwc_usb3_pcd_t *pcd, uint32_t ep_num);
dwc_usb3_pcd_ep_t *dwc_usb3_get_in_ep(dwc_usb3_pcd_t *pcd, uint32_t ep_num);
void dwc_usb3_handle_ep0_xfer(dwc_usb3_pcd_t *pcd, uint32_t event);
#ifdef DEBUG_EP0
void dwc_usb3_print_ep0_state(dwc_usb3_pcd_t *pcd);
#endif
void dwc_usb3_handle_ep_intr(dwc_usb3_pcd_t *pcd, int physep, uint32_t event);
int dwc_usb3_handle_dev_intr(dwc_usb3_pcd_t *pcd, uint32_t event);
void dwc_usb3_handle_connect_done_intr(dwc_usb3_pcd_t *pcd);
int dwc_usb3_wait_pme(dwc_usb3_device_t *dev);
void dwc_enter_hibernation(dwc_usb3_pcd_t *pcd, int save_state);
void dwc_exit_hibernation_after_connect(dwc_usb3_pcd_t *pcd,
                int connected);
int dwc_exit_hibernation(dwc_usb3_pcd_t *pcd, int restore_state);
int dwc_usb3_handle_pme_intr(struct dwc_usb3_device *dev);
void dwc_usb3_power_ctl(struct dwc_usb3_device *dev, int on);

/** @addtogroup init_api_grp */
/** @{ */
int dwc_usb3_pcd_init(struct dwc_usb3_device *dev, int soft_init);
void dwc_usb3_pcd_remove(struct dwc_usb3_device *dev);
/** @} */

/** @addtogroup trb_api_grp TRB API Routines
 *
 * These routines handle the allocation, deallocation, and setup of TRBs.
 */
/** @{ */
dwc_usb3_dma_desc_t *dwc_usb3_pcd_trb_alloc(dwc_usb3_pcd_ep_t *ep,
        int num_trbs, int trb_type, int iso_intvl, int link, dwc_dma_t *trbs_dma_ret);
void dwc_usb3_pcd_trb_free(dwc_usb3_pcd_ep_t *ep /*, int num_trbs, int link,
                  void *trbs, dwc_dma_t trbs_dma*/);
void dwc_usb3_pcd_fill_trbs(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                   dwc_usb3_pcd_req_t *req);
/** @} */

/** @addtogroup ep_api_grp Endpoint API Routines
 *
 * These routines handle all the functionality required for configuring,
 * enabling, controlling, and submitting transfers to an endpoint\n\n
 * Note: For Control endpoint 0, only the submit_req, cancel_req, request_done,
 * and set_halt routines are used; the remaining functionality is handled either
 * by the @ref ep0_api_grp below or internally by the PCD.
 */
/** @{ */
int dwc_usb3_pcd_ep_enable(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
        const usb_endpoint_descriptor_t *ep_desc,
        const ss_endpoint_companion_descriptor_t *ep_comp, int recover);
int dwc_usb3_pcd_ep_disable(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep);
int dwc_usb3_pcd_ep_submit_req(dwc_usb3_pcd_t *pcd,
          dwc_usb3_pcd_ep_t *ep,
          dwc_usb3_pcd_req_t *req, int req_flags);
void dwc_usb3_pcd_ep_cancel_req(dwc_usb3_pcd_t *pcd,
           dwc_usb3_pcd_ep_t *ep,
           dwc_usb3_pcd_req_t *req, uint32_t stream);
void dwc_usb3_pcd_request_done(dwc_usb3_pcd_t *pcd,
          dwc_usb3_pcd_ep_t *ep,
          dwc_usb3_pcd_req_t *req, int status);
void dwc_usb3_pcd_ep_start_transfer(dwc_usb3_pcd_t *pcd,
           dwc_usb3_pcd_ep_t *ep,
           dwc_usb3_pcd_req_t *req, uint32_t event);
void dwc_usb3_pcd_ep_set_stall(dwc_usb3_pcd_t *pcd,
          dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_pcd_ep_clear_stall(dwc_usb3_pcd_t *pcd,
        dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_pcd_ep_set_halt(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
         int value);
/** @} */

/** @addtogroup ep0_api_grp Control Endpoint 0 API Routines
 *
 * These routines are only used for Control endpoint 0.
 */
/** @{ */
void dwc_usb3_pcd_do_setup(dwc_usb3_pcd_t *pcd);
void dwc_usb3_pcd_ep0_out_start(dwc_usb3_pcd_t *pcd);
void dwc_usb3_pcd_ep0_start_transfer(dwc_usb3_pcd_t *pcd,
            dwc_usb3_pcd_req_t *req);
void dwc_usb3_pcd_ep0_continue_transfer(dwc_usb3_pcd_t *pcd,
               dwc_usb3_pcd_req_t *req);
void dwc_usb3_pcd_ep0_data_stage(dwc_usb3_pcd_t *pcd, int length);
/** @} */

/** @addtogroup misc_api_grp Miscellaneous API Routines
 *
 * These are miscellaneous routines that don't fit into any of the other
 * categories.
 */
/** @{ */
dwc_usb3_pcd_ep_t *dwc_usb3_pcd_get_ep_by_addr(dwc_usb3_pcd_t *pcd,
                              uint16_t index);
int dwc_usb3_pcd_get_frame_number(dwc_usb3_pcd_t *pcd);
int dwc_usb3_pcd_isoc_ep_hiber_restart(dwc_usb3_pcd_t *pcd,
                          dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_pcd_stop(dwc_usb3_pcd_t *pcd);

/* OS-specific routines called from core code */
//extern void dwc_usb3_task_schedule(struct tasklet_struct *tasklet);

#ifdef CONFIG_USB3_OTG
extern void dwc_usb3_start_hnp(dwc_usb3_pcd_t *pcd);
extern void dwc_usb3_host_release(dwc_usb3_pcd_t *pcd);
#endif

#ifdef __cplusplus
}
#endif

#endif /* _DWC_USB3_PCD_H_ */

