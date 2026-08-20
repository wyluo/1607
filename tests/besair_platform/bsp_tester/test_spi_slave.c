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
#include "string.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_spi.h"
#include "hal_gpio.h"
#include "hal_sysfreq.h"
#include "test_spi.h"

#define TEST_MTU_SIEZE 4096

static volatile bes_spi_share_memory_struct_t _spi_shm;
static volatile bes_spi_share_memory_struct_t *spi_shm = &_spi_shm;

static unsigned char master_tx_buff[TEST_MTU_SIEZE];
static unsigned char slave_tx_buff[TEST_MTU_SIEZE];


int spi_slave_device_open(void)
{
    unsigned int crc = 0;

    //hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    // spi
    hal_iomux_set_spi_slave();

    // share memory
    spi_shm->master_tx_address = (unsigned int)master_tx_buff;
    spi_shm->master_tx_len = sizeof(master_tx_buff);
    spi_shm->slave_tx_address = (unsigned int)slave_tx_buff;
    spi_shm->slave_tx_len = sizeof(slave_tx_buff);
    crc = pal_crc32(0, (unsigned char *)spi_shm, sizeof(*spi_shm)-4);
    spi_shm->crc = crc;

    *((volatile unsigned int *)BEST_SHARE_MEMORY_ADDRESS_POINTER) = (unsigned int)spi_shm;

    TRACE(3,"bes_spi_slave_open:share_address_content=0x%x,crc=0x%x",
        *((volatile unsigned int *)BEST_SHARE_MEMORY_ADDRESS_POINTER), crc);
    TRACE(3,"m tx addr=0x%x,m tx_len=%d,s tx_addr=0x%x,s tx_len=%d",spi_shm->master_tx_address,spi_shm->master_tx_len\
    ,spi_shm->slave_tx_address,spi_shm->slave_tx_len);

    return 0;
}

void spi_slave_device_read(unsigned char *buf, unsigned int buf_len)
{
	memcpy(buf, (void *)spi_shm->master_tx_address, buf_len);
}

void spi_slave_device_write(unsigned char *buf, unsigned int buf_len)
{
	memcpy((void *)spi_shm->slave_tx_address, buf, buf_len);
}

void spi_slave_test(void)
{
    uint8_t test_buffer[8]={0x5a};
    TRACE(3,"SPI SLAVE TEST");
    spi_slave_device_open();
    
    spi_slave_device_write(test_buffer , 8);
    TRACE(3 , "test spi slave...");
    while(1)
    {
        TRACE(3 , "test spi slave...");
        osDelay(1000);
    }
}
