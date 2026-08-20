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
#include "plat_types.h"
#include "isp_spi_def.h"
#include "isp_input_api.h"
#include "isp_uart_def.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_spi.h"
#include "hal_gpio.h"
#include "hal_sysfreq.h"
#include "string.h"
#include "hal_location.h"
#include "hal_sysfreq.h"
#include <stdio.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

// GPIO Pin Definitions
#define MASTER_TX_INDICATE_GPIO_PIN     (HAL_GPIO_PIN_P1_0)
#define MASTER_RX_OK_GPIO_PIN           (HAL_GPIO_PIN_P1_1)
#define SLAVE_TX_INDICATE_GPIO_PIN      (HAL_GPIO_PIN_P1_2)
#define SLAVE_RX_OK_GPIO_PIN            (HAL_GPIO_PIN_P1_3)

// Global Variables
SRAM_BSS_LOC volatile bes_spi_share_memory_struct_t spi_shared_memory;
static volatile bes_spi_share_memory_struct_t *spi_shm = &spi_shared_memory;
#ifndef MCU_SPI_SLAVE_SPECIFY_MEM
#define TEST_MTU_SIZE 1024 * 50
SRAM_BSS_LOC static unsigned char master_tx_buffer[TEST_MTU_SIZE];
SRAM_BSS_LOC static unsigned char slave_tx_buffer[TEST_MTU_SIZE];
#else
// #define TEST_MTU_SIZE 1024*50 //MCU_SPI_SLAVE_BUF_SIZE
#define TEST_MTU_SIZE MCU_SPI_SLAVE_BUF_SIZE
extern uint8_t __spi_share_mem_master_tx_start[];
extern uint8_t __spi_share_mem_slave_tx_start[];
static uint8_t *master_tx_buffer = __spi_share_mem_master_tx_start;
static uint8_t *slave_tx_buffer  = __spi_share_mem_slave_tx_start;
#endif

// Constants
#define CRC_SIZE 4
#define HEADER_SIZE 8
#define BUF_SIZE (TEST_MTU_SIZE + CRC_SIZE)

static uint8_t *rx_buffer;//[BUF_SIZE];
static ISP_SPI_HANDLER spi_handler = NULL;
static uint32_t crc_error_count = 0;

static osThreadId spi_task_id = NULL;

// spi slave mailbox
#define SPI_MAILBOX_NUM   10
osMailQDef (spi_mailbox, SPI_MAILBOX_NUM, SPI_MESSAGE_BLOCK_T);
static osMailQId spi_mailbox = NULL;
static uint8_t spi_mailbox_cnt = 0;

// Static function Prototypes
static int spi_slave_device_open(void);
static int spi_slave_device_close(void);
static void spi_slave_read_data(unsigned char *buf, unsigned int buf_len);
static void spi_slave_write_data(unsigned char *buf, unsigned int buf_len);
static void spi_slave_set_tx_indication(uint8_t set);
static void spi_slave_set_rx_ok_indication(uint8_t set);
static uint8_t spi_slave_process_read(void);
static void configure_slave_iomux(void);
static void handle_spi_master_gpio_irq(enum HAL_GPIO_PIN_T pin);
static int spi_mailbox_init(void);

// CRC Table
static const unsigned long crc_table[256] = {
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA,
    0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
    0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE,
    0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC,
    0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
    0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940,
    0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116,
    0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
    0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,
    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A,
    0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818,
    0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
    0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C,
    0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2,
    0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
    0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086,
    0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4,
    0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,
    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
    0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8,
    0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE,
    0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
    0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252,
    0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60,
    0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236,
    0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04,
    0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,
    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A,
    0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38,
    0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E,
    0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C,
    0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2,
    0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0,
    0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6,
    0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94,
    0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};


// Function Implementations

/*******************************************************************
** crc operation
*********************************************************************/
unsigned long calculate_crc32(unsigned long crc, const unsigned char *buf, unsigned int len)
{
    unsigned long c = crc ^ 0xffffffffL;
    while (len) {
        c = crc_table[(c ^ (*buf++)) & 0xff] ^ (c >> 8);
        len--;
    }
    return c ^ 0xffffffffL;
}

/*******************************************************************
** Mailbox operation
*********************************************************************/
static int spi_mailbox_init(void)
{
    TRACE(0,"spi_slave_mailbox_init");
    spi_mailbox = osMailCreate(osMailQ(spi_mailbox), NULL);
    if (spi_mailbox == NULL)  {
        TRACE(0, "Failed to Create spi_slave_mailbox\n");
        return -1;
    }
    return 0;
}

int spi_mailbox_put(SPI_MESSAGE_BLOCK_T *msg_src)
{
    osStatus status;
    SPI_MESSAGE_BLOCK_T *msg_p = NULL;

    msg_p = (SPI_MESSAGE_BLOCK_T *)osMailAlloc(spi_mailbox, 0);
    if (!msg_p) {
        TRACE(0,"spi_mailbox Alloc fail,return!!! spi_mailbox_cnt %d", spi_mailbox_cnt);
        return 0;
    }
    msg_p->opt = msg_src->opt;
    // msg_p->param_len = msg_src->param_len;
    // if (msg_src->param_len > 0) {
    //     memcpy(msg_p->param, msg_src->param, msg_src->param_len);
    // }
    status = osMailPut(spi_mailbox, msg_p);
    if (osOK == status) {
        spi_mailbox_cnt++;
    }
    return (int)status;
}

int spi_mailbox_free(SPI_MESSAGE_BLOCK_T* msg_p)
{
    osStatus status;
    status = osMailFree(spi_mailbox, msg_p);
    if (osOK == status)
        spi_mailbox_cnt--;
    return (int)status;
}

int spi_mailbox_get(SPI_MESSAGE_BLOCK_T** msg_p)
{
    osEvent evt;
    evt = osMailGet(spi_mailbox, osWaitForever); // osWaitForever
    if (evt.status == osEventMail) {
        *msg_p = (SPI_MESSAGE_BLOCK_T *)evt.value.p;
        return 0;
    }
    return -1;
}

/*******************************************************************
** spi slave operation
*********************************************************************/
static int spi_slave_device_open(void)
{
    unsigned int crc = 0;

    // SPI slve configuration
    hal_iomux_set_debug_spi_slave();

    // Shared memory setup
    static uint8_t shm_setuped = 0;
    if (shm_setuped) {
        return 0;
    }
    spi_shm->master_tx_address = (unsigned int)ADDR_CPU_TO_DEV((uint8_t *)master_tx_buffer);
    spi_shm->master_tx_len = TEST_MTU_SIZE;
    spi_shm->slave_tx_address = (unsigned int)ADDR_CPU_TO_DEV((uint8_t *)slave_tx_buffer);
    spi_shm->slave_tx_len = TEST_MTU_SIZE;
    crc = calculate_crc32(0, (unsigned char *)spi_shm, sizeof(*spi_shm) - 4);
    spi_shm->crc = crc;

    //setuped
    shm_setuped = 1;
    TRACE(0, "SPI Slave Open: CRC=0x%x", crc);
    //Offer info to master
    TRACE(3, "m tx addr=0x%x, m tx_len=%d, s tx_addr=0x%x, s tx_len=%d", spi_shm->master_tx_address, spi_shm->master_tx_len, spi_shm->slave_tx_address, spi_shm->slave_tx_len);

    return 0;
}

static int spi_slave_device_close(void)
{
    hal_iomux_clear_debug_spi_slave();
    return 0;
}

static void spi_slave_read_data(unsigned char *buf, unsigned int buf_len)
{
    memcpy(buf, (void *)spi_shm->master_tx_address, buf_len);
}

static void spi_slave_write_data(unsigned char *buf, unsigned int buf_len)
{
    memcpy((void *)spi_shm->slave_tx_address, buf, buf_len);
}

static void spi_slave_set_tx_indication(uint8_t set)
{
    if (set) {
        hal_gpio_pin_set(SLAVE_TX_INDICATE_GPIO_PIN);
    } else {
        hal_gpio_pin_clr(SLAVE_TX_INDICATE_GPIO_PIN);
    }
}

static void spi_slave_set_rx_ok_indication(uint8_t set)
{
    if (set) {
        hal_gpio_pin_set(SLAVE_RX_OK_GPIO_PIN);
    } else {
        hal_gpio_pin_clr(SLAVE_RX_OK_GPIO_PIN);
    }
}

// SPI  数据包格式 frame len(4) + frame index(4) + crc(4) + content
// len + framebuf + len + framebuf
static uint8_t spi_slave_process_read(void)
{
    uint32_t tx_crc;
    uint32_t rx_crc;
    uint32_t cur_frame_size = 0;
    uint32_t cur_frame_num = 0;

    rx_buffer = spi_shm->master_tx_address;
    if (rx_buffer == NULL) {
        ASSERT(NULL, "master_tx_address NULL!");
    }
    // TRACE(0, "rx_buffer %p", rx_buffer);
    // spi_slave_read_data(rx_buffer, BUF_SIZE);

    cur_frame_size = *(uint32_t *)(rx_buffer);
    cur_frame_num = *(uint32_t *)(rx_buffer + 4);
    // TRACE(0, "%s cur_frame_size %d cur_frame_num %d", __func__, cur_frame_size, cur_frame_num);
    if (cur_frame_size >= (BUF_SIZE - HEADER_SIZE)) {
        // Length error
        return SPI_ERR_LEN;
    } else {
        rx_crc = calculate_crc32(0, (const uint8_t *)(rx_buffer + HEADER_SIZE + CRC_SIZE), cur_frame_size);
        tx_crc = *(uint32_t *)(rx_buffer + HEADER_SIZE);

        if (rx_crc == tx_crc) {
            // CRC check passed
            crc_error_count = 0;
            isp_queue_push((rx_buffer + HEADER_SIZE + CRC_SIZE), cur_frame_size);
            TRACE(5, "---[s rx success]crc32:0x%08X,rx size:%d, num %d", rx_crc, cur_frame_size, cur_frame_num);
            return SPI_ERR_NOT;
        } else {
            // CRC check failed
            crc_error_count++;
            TRACE(6, "***[s rx fail]tx crc32:0x%08X,rx crc32:0x%08X,rx size:%d, cur_frame_num = %d, %d",
                  tx_crc, rx_crc, cur_frame_size, cur_frame_num, crc_error_count);
            return SPI_ERR_CRC;
        }
    }
}

static void handle_spi_master_gpio_irq(enum HAL_GPIO_PIN_T pin)
{
    // TRACE(0,"enter %s", __func__);
    if (pin == MASTER_TX_INDICATE_GPIO_PIN) {
        // spi read
        SPI_MESSAGE_BLOCK_T msg_src;
        msg_src.opt = SPI_OPT_READ;
        spi_mailbox_put(&msg_src);
    } else if (pin == MASTER_RX_OK_GPIO_PIN) {
        // TODO: Handle other cases
    }
}

static void configure_slave_iomux(void)
{
    TRACE(0, "%s Enter", __func__);
    struct HAL_GPIO_IRQ_CFG_T gpio_config;
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_pinmux[] = {
        {MASTER_TX_INDICATE_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {MASTER_RX_OK_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {SLAVE_TX_INDICATE_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {SLAVE_RX_OK_GPIO_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
    };
    hal_iomux_init(gpio_pinmux, ARRAY_SIZE(gpio_pinmux));

    // Configure GPIO directions
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_TX_INDICATE_GPIO_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_RX_OK_GPIO_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_TX_INDICATE_GPIO_PIN, HAL_GPIO_DIR_IN, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_RX_OK_GPIO_PIN, HAL_GPIO_DIR_IN, 1);

    // Setup GPIO interrupts
    gpio_config.irq_enable = true;
    gpio_config.irq_debounce = true;
    gpio_config.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    gpio_config.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpio_config.irq_handler = handle_spi_master_gpio_irq;
    hal_gpio_setup_irq(MASTER_TX_INDICATE_GPIO_PIN, &gpio_config);
    hal_gpio_setup_irq(MASTER_RX_OK_GPIO_PIN, &gpio_config);
}

void spi_slave_wakeup(void)
{
    spi_slave_set_tx_indication(1);
}

void spi_slave_reset_wakeup(void)
{
    spi_slave_set_rx_ok_indication(0);
    spi_slave_set_tx_indication(0);
}

static void spi_task(void const *param)
{
    osEvent evt;
    uint32_t signals = 0;

    while (1) {
        SPI_MESSAGE_BLOCK_T *msg_p = NULL;
        if (!spi_mailbox_get(&msg_p)) {
            if (msg_p->opt == SPI_OPT_READ) {
                // Slave RX start
                spi_slave_set_rx_ok_indication(0);
                uint8_t err = spi_slave_process_read();
                if (err == SPI_ERR_CRC) {
                    UART_MESSAGE_BLOCK_T msg_p;
                    msg_p.cmd = (uint8_t)ISP_UART_CMD_DATA_RETRY;
                    msg_p.param_len = 4;
                    memcpy(msg_p.param, (uint8_t*)&crc_error_count, msg_p.param_len);
                    uart_mailbox_put(&msg_p);
                } else if (err == SPI_ERR_LEN) {
                    //len err
                } else if (err == SPI_ERR_NOT) {
                    // Slave RX end
                    spi_slave_set_rx_ok_indication(1);
                }
            }

            if (msg_p->opt == SPI_OPT_OPEN) {
                spi_slave_device_open();
            }

            if (msg_p->opt == SPI_OPT_CLOSE) {
                spi_slave_device_close();
            }

            // free mailbox
            spi_mailbox_free(msg_p);
        }
    }
}

int isp_spi_init(ISP_SPI_HANDLER _handler)
{
    spi_handler = _handler;
    configure_slave_iomux();
    spi_slave_set_tx_indication(0);
    spi_slave_set_rx_ok_indication(0);
    spi_slave_device_open();
    spi_mailbox_init();

    //create process task
    osThreadAttr_t attr = {0};
    attr.stack_size = 8 * 1024;
    attr.priority = osPriorityNormal;
    attr.name = "spi_task";
    spi_task_id = osThreadNew((osThreadFunc_t)spi_task, NULL, &attr);
    if ( spi_task_id == NULL) {
        TRACE(0, "Failed to create spi_task\r\n");
    }

    TRACE(0," === %s end! ", __func__);
    return 0;
}