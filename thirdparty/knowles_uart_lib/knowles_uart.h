/*******************************************************************************
 * @file  knowles_uart.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 ******************************************************************************/
#ifndef __KNOWLES_UART_H__
#define __KNOWLES_UART_H__

#include "knowles_memory.h"
#include "knowles_config.h"

#ifdef __cplusplus
extern "C" {
#endif


#define UART_VM_STOP_BITS           2
#define IA_SYNC_CMD                 0x80000000
#define IACORE_SBL_SYNC_CMD         0x00
#define IACORE_SBL_SYNC_ACK         IACORE_SBL_SYNC_CMD
#define IACORE_SBL_AUTO_DET_CMD     0xB7
#define IACORE_SBL_AUTO_DET_ACK     IACORE_SBL_AUTO_DET_CMD
#define IACORE_SBL_BOOT_CMD         0x01
#define IACORE_SBL_BOOT_ACK         IACORE_SBL_BOOT_CMD

#define UART_RECEIVE_TIMEOUT                100
#define IACORE_UART_SBL_SYNC_WRITE_RETRY    10
#define IACORE_UART_SBL_SYNC_READ_RETRY     10
#define IACORE_UART_SBL_BOOT_ACK_RETRY      10

enum {
    IACORE_UART_RATE_115K2  = 0x480,
    IACORE_UART_RATE_460K8  = 0x1200,
    IACORE_UART_RATE_921K6  = 0x2400,
    IACORE_UART_RATE_1000K0 = 0x2710,
    IACORE_UART_RATE_1024K0 = 0x2800,
    IACORE_UART_RATE_1152K0 = 0x2D00,
    IACORE_UART_RATE_2000K0 = 0x4E20,
    IACORE_UART_RATE_2048K0 = 0x5000,
    IACORE_UART_RATE_3000K0 = 0x7530,
    IACORE_UART_RATE_3072K0 = 0x7800
};

enum {
    HOST_UART_RATE_115K2  = 115200,
    HOST_UART_RATE_460K8  = 460800,
    HOST_UART_RATE_921K6  = 921600,
    HOST_UART_RATE_1000K0 = 1000000,
    HOST_UART_RATE_1024K0 = 1024000,
    HOST_UART_RATE_1152K0 = 1152000,
    HOST_UART_RATE_2000K0 = 2000000,
    HOST_UART_RATE_2048K0 = 2048000,
    HOST_UART_RATE_3000K0 = 3000000,
    HOST_UART_RATE_3072K0 = 3072000
};

struct iacore_uart_device {
    uint32 baudrate_sbl;
    uint32 baudrate_vs;
    uint32 baudrate_vs_cmd;
};

struct file_data {
    uint8 *start;
    uint8 *end;
};

struct iacore_uart_device* iacore_uart_init(void);
void iacore_uart_exit(struct iacore_uart_device *dev_data);
void iacore_configure_uart_dev(uint32 sbl,uint8 stopbits);
int32 iacore_uart_read(void *buf, uint32 len);
int32 iacore_uart_write(void *buf, uint32 len);
void iacore_uart_discard_rxbytes();
void reopen_uart();


/* BES Implementations */
uint32 get_firmware_data(char *filename, uint8 *data, uint32 offset_addr, uint32 want_len, uint32 *total_len);
uint32 smart_mic_configure_uart_dev_register(void (* cb)(uint32, uint8));
uint32 smart_mic_uart_write_register(int32 (* cb)(uint8 *, uint32));
uint32 smart_mic_uart_read_register(int32 (* cb)(uint8 *, uint32, uint32 *));
void smart_mic_uart_discard_rxbytes_register(void (* cb)(void));

#ifdef __cplusplus
}
#endif
#endif // _KNOWLES_UART_H_
