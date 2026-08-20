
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
#if (defined SPI_MASTER_DEMO)
#include "string.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_spi.h"
#include "hal_gpio.h"
#include "hal_sysfreq.h"
#include "stdlib.h"
#include "isp_spi_def.h"
#include "eshell.h"

// Spi Constants
#define SPI_RATE 6000000
#define SPI_ID 0
#define SPI_WRITE   (0 << 30)
#define SPI_READ    (1 << 30)
#define SPI_DUMMY_DATA 0xDEADBEEF
#define SPI_ADDR_WRITE(a) (((a) >> 2) | SPI_WRITE)
#define SPI_ADDR_READ(a) (((a) >> 2) | SPI_READ)
#define SHARE_MEMORY_ADDRESS_POINTER 0x21300440
#define SPI_WRITE_HEAD  4

// Constants
#define SLAVE_ACTION_RX_INDICATE        0
#define SLAVE_ACTION_TX_OK_CONFIRMED    1
#define FRAM_HEAD_SIZE      8 // fsize fno
#define CRC_SIZE            4
#define PAYLOAD_SIZE        4092
#define BUFFER_SIZE         (SPI_WRITE_HEAD + FRAM_HEAD_SIZE + CRC_SIZE + PAYLOAD_SIZE)
#define USE_SOFT_CS

// GPIO Pin Definitions
#define MASTER_TX_INDICATE_PIN  (HAL_GPIO_PIN_P1_0)
#define MASTER_RX_OK_PIN        (HAL_GPIO_PIN_P1_1)
#define SLAVE_TX_INDICATE_PIN   (HAL_GPIO_PIN_P1_2)
#define SLAVE_RX_OK_PIN         (HAL_GPIO_PIN_P1_3)

// spi master task
#define SPI_MASTER_INIT         (1 << 0)
#define SPI_MASTER_SEND         (1 << 1)
#define SPI_MASTER_RECV         (1 << 2)
#define SPI_MASTER_STOP         (1 << 3)

static osThreadId spi_master_task_id = NULL;
static volatile uint8_t test_spi_master_inited = 0;

// Data Structures
typedef struct {
    unsigned int dummy1;
    unsigned int dummy2;
    bes_spi_share_memory_struct_t shared_memory;
} spi_memory_ext_t;

typedef struct {
    uint32_t cur_frame_size;
    uint32_t cur_frame_num;
} __attribute__((packed))frame_hdr_t;

static spi_memory_ext_t spi_memory_ext;

POSSIBLY_UNUSED
static bes_spi_share_memory_struct_t *spi_memory = &spi_memory_ext.shared_memory;
static frame_hdr_t g_frame_hdr = {0,};

// Global Variables
static uint8_t tx_buffer[BUFFER_SIZE + 4];
static uint8_t rx_buffer[BUFFER_SIZE + 8];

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

// Function Prototypes
void wait_for_spi_transfer(int error);
void write_to_slave_memory(unsigned int address, unsigned char *buffer, unsigned int length);
void read_from_slave_memory(unsigned int address, unsigned char *buffer, unsigned int length);
static unsigned long calculate_crc32(unsigned long crc, const unsigned char *buffer, unsigned int length);
void indicate_master_rx_ok(char set);
void indicate_master_tx(char set);
static void execute_master_write(void);
static void execute_master_read(void);
static void handle_slave_irq(uint8_t status);
static void handle_slave_gpio_irq(enum HAL_GPIO_PIN_T pin);
static void configure_master_iomux(void);
int detect_spi_device(void);
void test_spi_master(void);

// Function Implementations

static unsigned long calculate_crc32(unsigned long crc, const unsigned char *buffer, unsigned int length) {
    unsigned long c = crc ^ 0xffffffffL;
    while (length) {
        c = crc_table[(c ^ (*buffer++)) & 0xff] ^ (c >> 8);
        length--;
    }
    return c ^ 0xffffffffL;
}

POSSIBLY_UNUSED static void rand_generator(uint8_t *dest, uint32_t size)
{
    while (size--) {
        *dest++ = (uint8_t)rand();
    }
}

void wait_for_spi_transfer(int error) {
    if (error != 0) {
        TRACE(3, "SPI transfer error: %d", error);
    }
#if (SPI_ID == 1)
    while (hal_spilcd_busy());
#else
    while (hal_spi_busy());
#endif
}

void write_to_slave_memory(unsigned int address, unsigned char *buffer, unsigned int length) {
    int ret = 0;
    buffer[0] = ((SPI_ADDR_WRITE(address)) >> 0) & 0xFF;
    buffer[1] = ((SPI_ADDR_WRITE(address)) >> 8) & 0xFF;
    buffer[2] = ((SPI_ADDR_WRITE(address)) >> 16) & 0xFF;
    buffer[3] = ((SPI_ADDR_WRITE(address)) >> 24) & 0xFF;
    TRACE(3, "Write to memory: buffer=0x%x, length=%d", (uint32_t)buffer, length);
#if (SPI_ID == 1)
#ifdef SPI_USE_DMA
    ret = hal_spilcd_dma_send((const void *)buffer, length, spi_dma_send_callback);
#else
    ret = hal_spilcd_send((const void *)buffer, length);
#endif
#else
#ifdef SPI_USE_DMA
    ret = hal_spi_dma_send((const void *)buffer, length, spi_dma_send_callback);
#else
    ret = hal_spi_send((const void *)buffer, length);
#endif
#endif
    TRACE(3, "SPI send result = %d", ret);
    wait_for_spi_transfer(ret);
}

void read_from_slave_memory(unsigned int address, unsigned char *buffer, unsigned int length) {
    int ret = 0;
    unsigned int tx_buff[4];
    tx_buff[0] = SPI_ADDR_READ(address);
    tx_buff[1] = SPI_DUMMY_DATA;
    tx_buff[2] = SPI_DUMMY_DATA;
#if (SPI_ID == 1)
#ifdef SPI_USE_DMA
    ret = hal_spilcd_dma_recv(&tx_buff, buffer, length, spi_dma_recv_callback);
#else
    ret = hal_spilcd_recv(&tx_buff, buffer, length);
#endif
#else
#ifdef SPI_USE_DMA
    ret = hal_spi_dma_recv(&tx_buff, buffer, length, spi_dma_recv_callback);
#else
    ret = hal_spi_recv(&tx_buff, buffer, length);
#endif
#endif
    wait_for_spi_transfer(ret);
}

void indicate_master_rx_ok(char set) {
    if (set) {
        hal_gpio_pin_set(MASTER_RX_OK_PIN);
    } else {
        hal_gpio_pin_clr(MASTER_RX_OK_PIN);
    }
}

void indicate_master_tx(char set) {
    if (set) {
        hal_gpio_pin_set(MASTER_TX_INDICATE_PIN);
    } else {
        hal_gpio_pin_clr(MASTER_TX_INDICATE_PIN);
    }
}
// fhead(fsize + fno + fcrc) + fdata
// spi tx: write addr/cmd(4byte) + fhead + fdata
static void execute_master_write(void) {
    uint32_t tx_crc;
    indicate_master_tx(0);
    rand_generator(tx_buffer, BUFFER_SIZE);
    tx_crc = calculate_crc32(0, (const uint8_t *)(tx_buffer + SPI_WRITE_HEAD + FRAM_HEAD_SIZE + CRC_SIZE), (BUFFER_SIZE - (SPI_WRITE_HEAD + FRAM_HEAD_SIZE + CRC_SIZE)));
    g_frame_hdr.cur_frame_size = PAYLOAD_SIZE;
    g_frame_hdr.cur_frame_num++;
    // fill head
    memcpy(tx_buffer + SPI_WRITE_HEAD, &g_frame_hdr, sizeof(g_frame_hdr));
    // fill crc
    memcpy(tx_buffer + SPI_WRITE_HEAD + FRAM_HEAD_SIZE, &tx_crc, sizeof(tx_crc));
    TRACE(0,"%s frame_size %d frame_num %d crc 0x%x", __func__, g_frame_hdr.cur_frame_size, g_frame_hdr.cur_frame_num, tx_crc);
    write_to_slave_memory(spi_memory_ext.shared_memory.master_tx_address, tx_buffer, BUFFER_SIZE + 4);
    indicate_master_tx(1);
}

static void execute_master_read(void) {
    uint32_t rx_crc;
    uint32_t tx_crc;
    indicate_master_rx_ok(0);
    read_from_slave_memory(spi_memory_ext.shared_memory.slave_tx_address, rx_buffer, BUFFER_SIZE + 8);
    rx_crc = calculate_crc32(0, (const uint8_t *)rx_buffer + 8, (BUFFER_SIZE - CRC_SIZE));
    memcpy(&tx_crc, (rx_buffer + 8 + BUFFER_SIZE - CRC_SIZE), CRC_SIZE);
    if (rx_crc == tx_crc) {
        TRACE(5, "---[Master RX Success] CRC32:0x%08X, RX Size:%d", rx_crc, BUFFER_SIZE - CRC_SIZE);
    } else {
        TRACE(6, "***[Master RX Fail] TX CRC32:0x%08X, RX CRC32:0x%08X, RX Size:%d", tx_crc, rx_crc, BUFFER_SIZE - CRC_SIZE);
    }
    indicate_master_rx_ok(1);
}

static void handle_slave_irq(uint8_t status) {
    if (status == SLAVE_ACTION_TX_OK_CONFIRMED) {
        execute_master_read();
    } else if (status == SLAVE_ACTION_RX_INDICATE) {
        // Enable loop write
        // execute_master_write();
    }
}

static void handle_slave_gpio_irq(enum HAL_GPIO_PIN_T pin) {
    TRACE(0, "%s enter, triggered GPIO: %d", __func__, pin);
    if (pin == SLAVE_TX_INDICATE_PIN) {
        handle_slave_irq(SLAVE_ACTION_TX_OK_CONFIRMED);
    } else if (pin == SLAVE_RX_OK_PIN) {
        // handle_slave_irq(SLAVE_ACTION_RX_INDICATE);
    }
}

static void configure_master_iomux(void) {
    struct HAL_GPIO_IRQ_CFG_T gpio_config;
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP gpio_pin_config[] = {
        {MASTER_TX_INDICATE_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {MASTER_RX_OK_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {SLAVE_TX_INDICATE_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {SLAVE_RX_OK_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
    };
    hal_iomux_init(gpio_pin_config, ARRAY_SIZE(gpio_pin_config));
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_TX_INDICATE_PIN, HAL_GPIO_DIR_IN, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLAVE_RX_OK_PIN, HAL_GPIO_DIR_IN, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_TX_INDICATE_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)MASTER_RX_OK_PIN, HAL_GPIO_DIR_OUT, 0);
    gpio_config.irq_enable = true;
    gpio_config.irq_debounce = false;
    gpio_config.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpio_config.irq_handler = handle_slave_gpio_irq;
    gpio_config.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    hal_gpio_setup_irq(SLAVE_TX_INDICATE_PIN, &gpio_config);
    hal_gpio_setup_irq(SLAVE_RX_OK_PIN, &gpio_config);
}

int detect_spi_device(void) {
    int ret = 0, retry = 65535;
    unsigned int buff[2] = {0};
    unsigned int ptr[3] = {0};
    unsigned int spi_shm_cache[16];
_retry:
    buff[1] = 0x1;
    write_to_slave_memory(0xfffc0004, (unsigned char *)buff, sizeof(buff));

    // Shared memory setup from slave
    spi_memory_ext.shared_memory.master_tx_address = (uint8_t *)0x211e0440;
    spi_memory_ext.shared_memory.master_tx_len = 4096;
    spi_memory_ext.shared_memory.slave_tx_address = (uint8_t *)0x211e1440;
    spi_memory_ext.shared_memory.slave_tx_len = 4096;
#if 0
    read_from_slave_memory(SHARE_MEMORY_ADDRESS_POINTER, (unsigned char *)ptr, sizeof(ptr));
    TRACE(3, "Read ptr=0x%x,0x%x,0x%x", ptr[0], ptr[1], ptr[2]);
    read_from_slave_memory(ptr[2], (unsigned char *)spi_shm_cache, sizeof(spi_memory_ext) + 8);
    memcpy((void *)&spi_memory_ext, (void *)&(spi_shm_cache[0]), sizeof(spi_memory_ext));
    TRACE(3, "SPI Device Detected: Share memory struct OK.,0x%x,0x%x,0x%x,0x%x",
          spi_memory_ext.shared_memory.master_tx_address, spi_memory_ext.shared_memory.slave_tx_address,
          spi_memory_ext.shared_memory.master_tx_len, spi_memory_ext.shared_memory.crc);

    // CRC Check
    unsigned int crc = calculate_crc32(0, (unsigned char *)spi_memory, sizeof(*spi_memory) - 4);
    if ((crc != spi_memory->crc) || (crc == 0)) {
        TRACE(3, "SPI Device Detection Error: Share memory struct CRC check failed!");
        TRACE(3, "SPI Device Detection Error: Calculated CRC=0x%x, Expected CRC=0x%x", crc, spi_memory->crc);
        ret = -4;
    } else {
        TRACE(3, "SPI Device Detection: Share memory struct CRC check OK.");
    }

    if ((ret != 0) && (retry > 0)) {
        TRACE(3, "SPI Device Detection Warning: ret=%d, retry=%d", ret, retry);
        ret = 0;
        --retry;
        goto _retry;
    }
#endif
    return ret;
}

static void spi_master_task(void const *param)
{
    osEvent evt;
    uint32_t signals = 0;

    while (1) {
        evt = osSignalWait(0x0, osWaitForever);
        signals = evt.value.signals;

        if (evt.status == osEventSignal) {
            if (signals & SPI_MASTER_SEND) {
                do {
                    execute_master_write();
                    osDelay(500);
                } while(1);
            }

            if (signals & SPI_MASTER_INIT) {
                test_spi_master();
            }

            if (signals & SPI_MASTER_RECV) {
                test_spi_master();
            }
        }
    }
}

void test_spi_master(void) {
    if (test_spi_master_inited) {
        TRACE(0, "init before!!!");
        return;
    }

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    TRACE(2, "%s used id: %s", __FUNCTION__,
          #if (SPI_ID == 1)
              "SPI_ID_SLCD"
          #else
              "SPI_ID_0"
          #endif
    );
    int ret = 0;
    struct HAL_SPI_CFG_T spi_cfg;
    memset(&spi_cfg, 0, sizeof(spi_cfg));
    spi_cfg.clk_delay_half = true;
    spi_cfg.clk_polarity = true;
    spi_cfg.slave = false;
#ifdef SPI_USE_DMA
    spi_cfg.dma_rx = true;
    spi_cfg.dma_tx = true;
#else
    spi_cfg.dma_rx = false;
    spi_cfg.dma_tx = false;
#endif
    spi_cfg.rx_sep_line = false;
    spi_cfg.cs = 0;
    spi_cfg.rate = SPI_RATE;
    spi_cfg.rx_bits = 32;
    spi_cfg.tx_bits = 32;
    spi_cfg.rx_frame_bits = 0;
#if (SPI_ID == 1)
    hal_iomux_set_spilcd();
    ret = hal_spilcd_open(&spi_cfg);
    TRACE(2, "%s hal_spilcd_open ret[%d]", __FUNCTION__, ret);
#else
    hal_iomux_set_spi();
    ret = hal_spi_open(&spi_cfg);
    TRACE(2, "%s hal_spi_open ret[%d]", __FUNCTION__, ret);
#endif

    detect_spi_device();
    configure_master_iomux();
    indicate_master_tx(0);
    indicate_master_rx_ok(0);

    //create process task
    osThreadAttr_t attr = {0};
    attr.stack_size = 8 * 1024;
    attr.priority = osPriorityNormal;
    attr.name = "spi_master_task";
    spi_master_task_id = osThreadNew((osThreadFunc_t)spi_master_task, NULL, &attr);
    if ( spi_master_task_id == NULL) {
        TRACE(0, "Failed to create spi_master_task\r\n");
    }
    if (!test_spi_master_inited)
        test_spi_master_inited = 1;
    osDelay(1);
    return;
}

static void spi_master_test(int argc, char *argv[])
{
    if (argc < 2) {
        eshell_putstring("%s app_ipc_test <on/off/tx/rsp> <mode> <lr>\n", __func__);
        return;
    }

    if (strncmp(argv[1], "init", 2) == 0) {
        test_spi_master();
    }

    if (strncmp(argv[1], "send", 3) == 0) {
        if (!test_spi_master_inited) {
            TRACE(0,"spi master not setup !!!");
            return;
        }
        osSignalSet(spi_master_task_id, SPI_MASTER_SEND);
    }

    if (strcmp(argv[1], "recv") == 0) {
        if (!test_spi_master_inited) {
            TRACE(0,"spi master not setup !!!");
            return;
        }
    }

    if (strcmp(argv[1], "stop") == 0) {

    }
    memset(&g_frame_hdr, 0x00, sizeof(g_frame_hdr));
    eshell_putstring("%s spi_master_test \n", __func__);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_UNIT_TEST, "spi_master_test", "app custom cmd test", spi_master_test);

#endif

