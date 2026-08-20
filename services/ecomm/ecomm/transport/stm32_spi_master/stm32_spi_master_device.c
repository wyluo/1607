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
#if defined(ECOMM_TRANSPORT_STM32_SPI_MASTER)

#include "cmsis_os.h"

#include "stm32l4xx.h"
#include "stm32l4xx_hal.h"
#include "stm32l4xx_it.h"

#include "eplatform_log.h"
#include "ecomm_transport.h"
#include "bes_spi_shm.h"

#include "stm32_spi_master_device.h"
#include "spi_device_state_machine.h"

#define SPI_BUSY_READ_TIMEOUT (100)

// SPI soft CS
#define SOFT_CS_GPIO_PIN                     (GPIO_PIN_0)
#define SOFT_CS_GPIO_BANK                    (GPIOI)

#define MASTER_TX_INDICATE_GPIO_PIN          (GPIO_PIN_15)
#define MASTER_TX_INDICATE_GPIO_BANK         (GPIOH)
#define MASTER_RX_OK_GPIO_PIN                (GPIO_PIN_4)
#define MASTER_RX_OK_GPIO_BANK               (GPIOB)

#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
#define MASTER_RX_NG_GPIO_PIN
#define MASTER_RX_NG_GPIO_BANK
#endif

#define SLAVE_TX_INDICATE_GPIO_PIN           (GPIO_PIN_4)
#define SLAVE_TX_INDICATE_GPIO_BANK          (GPIOA)

#define SLAVE_RX_OK_GPIO_PIN                 (GPIO_PIN_1)
#define SLAVE_RX_OK_GPIO_BANK                (GPIOA)

#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
#define SLAVE_RX_NG_GPIO_PIN                 (GPIO_PIN_3)
#define SLAVE_RX_NG_GPIO_BANK                (GPIOC)
#endif

typedef struct
{
    unsigned int r1; // r1 and r2 are used for SPI read align, 2 32bit dummy word
    unsigned int r2;
    bes_spi_share_memory_struct_t shm_struct;
} bes_spi_share_memory_struct_ext_t;

unsigned char *rx_buff_cache = NULL;
unsigned int rx_buff_cache_len = 0;

extern TIM_HandleTypeDef htim7;

SPI_HandleTypeDef hspi2;

static volatile bes_spi_share_memory_struct_ext_t _spi_shm;
static bes_spi_share_memory_struct_t *spi_shm = &_spi_shm.shm_struct;

//////// BES SPI slave operation
#define MST_SPI_WR (0<<30)
#define MST_SPI_RD (1<<30)

#define MST_SPI_DUMMY_DATA (0xDEADBEEF)

#define MST_SPI_ADDR_WR(a) (((a)>>2)|MST_SPI_WR)
#define MST_SPI_ADDR_RD(a) (((a)>>2)|MST_SPI_RD)

static char spi_device_busy = 0;

//////// porting stuff
int spi_device_open(void)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};

	// soft CS
	GPIO_InitStruct.Pin = SOFT_CS_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(SOFT_CS_GPIO_BANK, &GPIO_InitStruct);

	// master TX indicate
	GPIO_InitStruct.Pin = MASTER_TX_INDICATE_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(MASTER_TX_INDICATE_GPIO_BANK, &GPIO_InitStruct);

	// master RX OK
	GPIO_InitStruct.Pin = MASTER_RX_OK_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(MASTER_RX_OK_GPIO_BANK, &GPIO_InitStruct);

#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
	// master RX NG
	GPIO_InitStruct.Pin = MASTER_RX_NG_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(MASTER_RX_NG_GPIO_BANK, &GPIO_InitStruct);
#endif

	// slave TX indicate
	GPIO_InitStruct.Pin = SLAVE_TX_INDICATE_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(SLAVE_TX_INDICATE_GPIO_BANK, &GPIO_InitStruct);

	// master RX OK
	GPIO_InitStruct.Pin = SLAVE_RX_OK_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
	HAL_GPIO_Init(SLAVE_RX_OK_GPIO_BANK, &GPIO_InitStruct);

#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
	// master RX NG
	GPIO_InitStruct.Pin = SLAVE_RX_NG_GPIO_PIN;
	GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(SLAVE_RX_NG_GPIO_BANK, &GPIO_InitStruct);
#endif

	// SPI
	hspi2.Instance = SPI2;
	hspi2.Init.Mode = SPI_MODE_MASTER;
	hspi2.Init.Direction = SPI_DIRECTION_2LINES;
	hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
	hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
	hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
	hspi2.Init.NSS = SPI_NSS_SOFT;
	hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;
	hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
	hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
	hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
	hspi2.Init.CRCPolynomial = 7;
	hspi2.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
	hspi2.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
	if (HAL_SPI_Init(&hspi2) != HAL_OK)
	{
	  Error_Handler();
	}

	HAL_GPIO_WritePin(SOFT_CS_GPIO_BANK, SOFT_CS_GPIO_PIN, GPIO_PIN_SET);

    spi_device_busy = 0;

    eplatform_logv("stm32 SPI master:spi_device_open!");

    return 0;
}

int spi_device_close(void)
{
    return 0;
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if (GPIO_Pin == SLAVE_TX_INDICATE_GPIO_PIN) {
		spi_device_run_state_machine(SPI_DEVICE_ACTION_RX_INDICATE);
	}
	else if (GPIO_Pin == SLAVE_RX_OK_GPIO_PIN) {
		spi_device_run_state_machine(SPI_DEVICE_ACTION_TX_OK_CONFIRMED);
	}
#if defined(SPI_DEVICE_MASTER_RECV_NG_SIGNAL)
	else if (GPIO_Pin == SLAVE_RX_NG_GPIO_PIN) {
		spi_device_run_state_machine(SPI_DEVICE_ACTION_TX_NG_CONFIRMED);
	}
#endif
}

void spi_device_signal_tx_indicate(char set)
{
	eplatform_logv("tx_ind:set=%d", set);

	if (set)
		HAL_GPIO_WritePin(MASTER_TX_INDICATE_GPIO_BANK, MASTER_TX_INDICATE_GPIO_PIN, GPIO_PIN_SET);
	else
		HAL_GPIO_WritePin(MASTER_TX_INDICATE_GPIO_BANK, MASTER_TX_INDICATE_GPIO_PIN, GPIO_PIN_RESET);
}

void spi_device_signal_rx_ok(char set)
{
	eplatform_logv("rx_ok:set=%d", set);

	if (set)
		HAL_GPIO_WritePin(MASTER_RX_OK_GPIO_BANK, MASTER_RX_OK_GPIO_PIN, GPIO_PIN_SET);
	else
		HAL_GPIO_WritePin(MASTER_RX_OK_GPIO_BANK, MASTER_RX_OK_GPIO_PIN, GPIO_PIN_RESET);
}


void spi_device_signal_rx_ng(char set)
{
#if defined(SPI_DEVICE_SLAVE_RECV_NG_SIGNAL)
	eplatform_logv("rx_ng:set=%d", set)
	if (set)
		HAL_GPIO_WritePin(MASTER_RX_NG_GPIO_BANK, MASTER_RX_NG_GPIO_PIN, GPIO_PIN_SET);
	else
		HAL_GPIO_WritePin(MASTER_RX_NG_GPIO_BANK, MASTER_RX_NG_GPIO_PIN, GPIO_PIN_RESET);
#endif
}

static void spi_invert_data_16bit(unsigned char *buff, unsigned int buff_len)
{
	int i = 0;
	unsigned short *p = (unsigned short *)buff, temp = 0;
	eplatform_assert(((buff_len%4)==0), "invert_data_16bit:bad buff len=%d", buff_len);

	for (i = 0; i < buff_len; i += 2) {
		temp = p[i];
		p[i] = p[i+1];
		p[i+1] = temp;
	}
}

static void spi_invert_data_8bit(unsigned char *buff, unsigned int buff_len)
{
	int i = 0;
	unsigned char *p = (unsigned char *)buff, temp = 0;
	eplatform_assert(((buff_len%4)==0), "invert_data_8bit:bad buff len=%d", buff_len);

	for (i = 0; i < buff_len; i += 4) {
		temp = p[i];
		p[i] = p[i+3];
		p[i+3] = temp;

		temp = p[i+1];
		p[i+1] = p[i+2];
		p[i+2] = temp;
	}
}

static void spi_invert_data(unsigned char *buff, unsigned int buff_len)
{
	spi_invert_data_8bit(buff, buff_len);
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *hspi)
{
	spi_device_busy = 0;
    HAL_GPIO_WritePin(SOFT_CS_GPIO_BANK, SOFT_CS_GPIO_PIN, GPIO_PIN_SET);

    spi_device_run_state_machine(SPI_DEVICE_ACTION_TX_TRANSMIT_DONE);
}

void HAL_SPI_RxCpltCallback(SPI_HandleTypeDef *hspi)
{
	spi_device_busy = 0;
    HAL_GPIO_WritePin(SOFT_CS_GPIO_BANK, SOFT_CS_GPIO_PIN, GPIO_PIN_SET);

	if ( (rx_buff_cache != NULL) && (rx_buff_cache_len > 0) )
		spi_invert_data(rx_buff_cache, rx_buff_cache_len);

	spi_device_run_state_machine(SPI_DEVICE_ACTION_RX_TRANSMIT_DONE);
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	if (htim == &htim7) {
		eplatform_logv("timer_fire:%d", eplatform_get_sys_time_ms());
		HAL_TIM_Base_Stop_IT(&htim7);
		spi_device_run_state_machine(SPI_DEVICE_ACTION_TX_TIMEOUT);
	}
}

void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)
{
	HAL_SPI_RxCpltCallback(hspi);
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)
{
	eplatform_assert(0, "spi error!");
}

void HAL_SPI_AbortCpltCallback(SPI_HandleTypeDef *hspi)
{
	eplatform_assert(0, "spi abort!");
}

void spi_device_start_tx_timer(void)
{
	eplatform_logv("start_timer:%d", eplatform_get_sys_time_ms());
	HAL_TIM_Base_Init(&htim7);
	HAL_TIM_Base_Start_IT(&htim7);
}

void spi_device_stop_tx_timer(void)
{
	HAL_TIM_Base_Stop_IT(&htim7);
}

void spi_device_write_memory(unsigned int address, unsigned char *buf, unsigned int buf_len)
{
	unsigned int lock = 0;
	HAL_StatusTypeDef ret = 0;

    buf[0] = ((MST_SPI_ADDR_WR(address))>>0)&0xFF;
    buf[1] = ((MST_SPI_ADDR_WR(address))>>8)&0xFF;
    buf[2] = ((MST_SPI_ADDR_WR(address))>>16)&0xFF;
    buf[3] = ((MST_SPI_ADDR_WR(address))>>24)&0xFF;
    while (spi_device_busy);

    eplatform_logv("write_mem:busy=%d", spi_device_busy);

    spi_device_busy = 1;
    spi_invert_data(buf, buf_len);
    HAL_GPIO_WritePin(SOFT_CS_GPIO_BANK, SOFT_CS_GPIO_PIN, GPIO_PIN_RESET);
    eplatform_logv("write_mem:buf=0x%x,len=%d", buf, buf_len);

    lock = taskENTER_CRITICAL_FROM_ISR();
    //int _lock = int_lock();
    ret = HAL_SPI_Transmit_DMA(&hspi2, buf, buf_len);
    //int_unlock(_lock);
    taskEXIT_CRITICAL_FROM_ISR(lock);

    eplatform_assert(ret==HAL_OK, "spi_write_mem:spi dma send ret=%d", ret);
}

void spi_device_read_memory(unsigned int address, unsigned char *buf, unsigned int buf_len)
{
	unsigned int lock = 0;
	HAL_StatusTypeDef ret = 0;

    unsigned char *rx_buff = NULL;
    unsigned int rx_buff_len = 0;
    unsigned int tx_buff[4];

    eplatform_logv("read_mem:busy=%d", spi_device_busy);

    while (spi_device_busy);

    spi_device_busy = 1;

    tx_buff[0] = MST_SPI_ADDR_RD(address);
    tx_buff[1] = MST_SPI_DUMMY_DATA;
    tx_buff[2] = MST_SPI_DUMMY_DATA;

    rx_buff_cache = buf;
    rx_buff_cache_len = buf_len;

    eplatform_logv("read_mem:buf=0x%x,len=%d", buf, buf_len);
    spi_invert_data(tx_buff, sizeof(tx_buff));
    HAL_GPIO_WritePin(SOFT_CS_GPIO_BANK, SOFT_CS_GPIO_PIN, GPIO_PIN_RESET);
    lock = taskENTER_CRITICAL_FROM_ISR();
    //int _lock = int_lock();
    ret = HAL_SPI_TransmitReceive_DMA(&hspi2, tx_buff, buf, buf_len);
    //int_unlock(_lock);
    taskEXIT_CRITICAL_FROM_ISR(lock);
    eplatform_assert(ret==HAL_OK, "spi_read_mem:spi dma recv error=%d!",ret);
}

void spi_device_read(unsigned char *buf, unsigned int buf_len)
{
	spi_device_read_memory(spi_shm->slave_tx_address, buf, buf_len);
}

void spi_device_write(unsigned char *buf, unsigned int buf_len)
{
	spi_device_write_memory(spi_shm->master_tx_address, buf, buf_len);
}

void spi_device_dump_info(void)
{
	eplatform_logv("---- SPI device information dump ----");
    eplatform_logv("master TX address=[0x%08x] length=[%d] bytes", spi_shm->master_tx_address, spi_shm->master_tx_len);
    eplatform_logv("slave  TX address=[0x%08x] length=[%d] bytes", spi_shm->slave_tx_address, spi_shm->slave_tx_len);
}

static int spi_device_busy_wait(unsigned int timeout_val)
{
    unsigned int t = eplatform_get_sys_time_ms();
    while (spi_device_busy) {
    	osDelay(10);
        unsigned int n = eplatform_get_sys_time_ms();
        if ((n-t) > timeout_val) {
            return -1;
        }
    }

    return 0;
}

int spi_device_detect(void)
{
	int ret = 0, retry = 3;
    unsigned int buff[2];
    unsigned int ptr[3];

_retry:
    ////////////////////
    // open SPI slave continuous read function
    buff[1] = 0x1;
    spi_device_write_memory(0xfffc0004, (unsigned char *)buff, sizeof(buff));
    if (spi_device_busy_wait(SPI_BUSY_READ_TIMEOUT)) {
    	eplatform_logd("spi_device_detect:error,SPI open slave continuous read timeout!");
        ret = -1;
    }
    else {
    	eplatform_logd("spi_device_detect:SPI open slave continuous read OK.");
    }

    ////////////////////
	// read share memory pointer to get share memory struct
    if (ret == 0) {
		spi_device_read_memory(BEST_SHARE_MEMORY_ADDRESS_POINTER, (unsigned char *)ptr, sizeof(ptr));
		if (spi_device_busy_wait(SPI_BUSY_READ_TIMEOUT)) {
			eplatform_logd("spi_device_detect:error,get share_memory_address timeout!");
			ret = -2;
		}
		else {
			eplatform_logd("spi_device_detect:get share_memory_address=0x%x OK.", ptr[2]);
		}
    }

    ////////////////////
	// read share memory struct
    if (ret == 0) {
    	spi_device_read_memory(ptr[2], (unsigned char *)&_spi_shm, sizeof(_spi_shm));
		if (spi_device_busy_wait(SPI_BUSY_READ_TIMEOUT)) {
			eplatform_logd("spi_device_detect:error,SPI read struct timeout!");
			ret = -3;
		}
		else {
			eplatform_logd("spi_device_detect:get share memory struct OK.");
		}
    }

    ////////////////////
    // check CRC
    if (ret == 0) {
    	unsigned int crc = eplatform_crc32(0, (unsigned char *)spi_shm, sizeof(*spi_shm)-4);

    	if ( (crc != spi_shm->crc) || (crc == 0) ) {
    		eplatform_logd("spi_device_detect:error,share memory struct CRC check failed!");
    		eplatform_logd("spi_device_detect:error,calc_crc=0x%x,spi_shm->crc=0x%x", crc, spi_shm->crc);
    		ret = -4;
    	}
    	else {
    		eplatform_logd("spi_device_detect:share memory struct CRC check OK.");
    	}
    }

    ////////////////////
    // retry
    if ( (ret != 0) && (retry > 0) ) {
    	eplatform_logw("spi_device_detect:warning,ret=%d,retry=%d", ret, retry);
    	--retry;
    	goto _retry;
    }

	return ret;
}

#endif /* ECOMM_TRANSPORT_STM32_SPI_MASTER */
