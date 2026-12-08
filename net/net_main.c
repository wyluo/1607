/***************************************************************************
 *
 * Copyright 2015-2013 BES.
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

#include "stdio.h"
#include "stdlib.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_location.h"
#include "hal_trace.h"
#include "net_memory.h"
#if defined(SDIO_WIFI_HOST)
#include "sdio_host_adapter.h"
#elif defined(WIFI_HOST_RPMSG)
#include "rpmsg_host_adapter.h"
#else
#include "bwifi_interface.h"
#endif
#if defined(WIFI_PLAT_INIT_ONLY)
#include "wifi_drv.h"
#endif

#if defined(FHOST_RPMSG_DEVICE)
#include "wifi_device_rpmsg.h"
#endif

#ifdef _WIFI_RF_TEST_MODULE_
#include "factory_mode.h"
#endif

#if defined(NET_EN) && ((NET_HEAP_SIZE) > 0) && !defined(NTS_HEAP_OVERLAY_WFCALI)
#ifdef NET_HEAP_START
#define NET_HEAP_END        (NET_HEAP_START + NET_HEAP_SIZE)
#else
#if defined(RAMV_BASE) && (RAMV_SIZE >= (NET_HEAP_SIZE))
#define NET_HEAP_START      RAMV_BASE
#define NET_HEAP_END        (RAMV_BASE + NET_HEAP_SIZE)
#elif defined(WIFI_ON_BTH) && ((WIFI_BTH_RAM_END-WIFI_BTH_RAM_BASE) >= (NET_HEAP_SIZE))
#define NET_HEAP_START      WIFI_BTH_RAM_BASE
#define NET_HEAP_END        WIFI_BTH_RAM_END
#else
#ifdef NET_HEAP_IN_PSRAM
#if (WIFI_STACK_VER == 2)
// For 1700/2007HS-class chips, use PSRAM NC (Non-Cache) to avoid frequent cache flushes from WiFi DMA.
#define NET_HEAP_LOC PSRAM_NC_BSS_LOC __ALIGNED(64)
#else
#define NET_HEAP_LOC PSRAM_BSS_LOC __ALIGNED(64)
#endif /*WIFI_STACK_VER*/
#else
#define NET_HEAP_LOC SRAM_BSS_LOC
#endif /*NET_HEAP_IN_PSRAM*/
NET_HEAP_LOC static uint32_t  g_heap[(NET_HEAP_SIZE)/4];
#define NET_HEAP_START      (g_heap)
#define NET_HEAP_END        (&g_heap[(NET_HEAP_SIZE)/4])
#endif /*RAMV_BASE*/
#endif /*NET_HEAP_START*/
#endif /*NET_EN*/

#ifdef __NET_MBEDTLS__
void mbedtls_init(void);
#endif

#if defined(FHOST_SDIO_DEVICE)
extern int sdio_device_main(void);
#endif

extern void wifi_rf_none_signal();
extern void wifi_rf_boot_with_dpd();

#ifdef RNDIS_V2
extern void rndis_wifi_setup(void);
#endif

extern void sdio_device_test(void);
extern void usb_wifi_test(void);
extern void pcie_wifi_test(void);
extern void ibus_wifi_test(void);
extern void dspi_device_test(void);
extern void mspi_device_test(void);
extern void sdio_bridge_device_test(void);
extern void conn_device_init(void);
#ifdef WIFI_PRE_CALI
extern void wifi_platform_pre_init(void);
#endif

void net_system_init(void)
{
#ifdef WIFI_CONN

#if (NET_HEAP_SIZE > 0) && !defined(NTS_HEAP_OVERLAY_WFCALI)
    TRACE(0, "init net heap start %p end %p", (void *)NET_HEAP_START,(void *)NET_HEAP_END);
    nts_system_heap_init((void *)NET_HEAP_START, (void *)NET_HEAP_END);
#endif

#if defined(WIFI_PLAT_INIT_ONLY)
    wifi_platform_init();
#endif

#if !defined(PCIE_WIFI_TEST)
#ifdef WIFI_PRE_CALI
    wifi_platform_pre_init();
#endif
    conn_device_init();
#endif

#if defined(SDIO_WIFI_TEST)
    sdio_device_test();
#elif defined(USB_WIFI_TEST)
    usb_wifi_test();
#elif defined(PCIE_WIFI_TEST)
    pcie_wifi_test();
#elif defined(IBUS_WIFI_TEST)
    ibus_wifi_test();
#elif defined(DSPI_WIFI_TEST)
    dspi_device_test();
#elif defined(MSPI_WIFI_TEST)
    mspi_device_test();
#elif defined(SDIO_BRIDGE_WIFI_TEST)
    sdio_bridge_device_test();
#endif

#else // WIFI_CONN
#if (NET_HEAP_SIZE > 0) && !defined(NTS_HEAP_OVERLAY_WFCALI)
    TRACE(0, "init net heap start %p end %p", (void *)NET_HEAP_START,(void *)NET_HEAP_END);
    nts_system_heap_init((void *)NET_HEAP_START, (void *)NET_HEAP_END);
#endif

    /* check if boot with non-sig test mode */
#ifdef _WIFI_RF_TEST_MODULE_
    wifi_rf_test_entry();
#endif

#if defined(FHOST_SDIO_DEVICE)
    /* must be the first one after nts_system_heap_init */
    sdio_device_main();
#elif defined(FHOST_RPMSG_DEVICE)
    wifi_device_rpmsg_main();
#else

#if defined(WIFI_PLAT_INIT_ONLY)
    wifi_platform_init();
#elif defined(SDIO_WIFI_HOST)
    app_sdio_host_init(SDIO_INIT_USER_WIFI);
#elif defined(WIFI_HOST_RPMSG)
    rpmsg_host_wifi_init();
#elif defined(BEST2002_BOOT_FOR_DPD)
    wifi_rf_boot_with_dpd();
#elif defined(__WIFI_RF_TEST_ONLY__)
    wifi_rf_none_signal();
#else
    /* regular wifi init flow */
#if !(defined(__NuttX__) && (WIFI_STACK_VER == 2))
    bwifi_init();
#endif /* (defined(__NuttX__) && (WIFI_STACK_VER == 2)) */
#endif

#ifdef __NET_MBEDTLS__
    mbedtls_init();
#endif

#ifdef RNDIS_V2
    rndis_wifi_setup();
#endif

#endif /* !FHOST_DEVICE */
#endif /* !WIFI_CONN */
}
