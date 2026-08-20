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
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#include "cmsis.h"
#include "crc_c.h"
#include "hal_norflash.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mpu.h"
#include "norflash_api.h"
#include "wifi_section.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

#ifndef RAM_WIFI_SECTION
extern uint32_t __wifi_userdata_start[];
extern uint32_t __wifi_userdata_end[];
#else
uint32_t __wifi_userdata_start[1024 * 2];
#endif

typedef enum {
    WIFI_SECTION_STATE_IDLE,
    WIFI_SECTION_STATE_MAIN_ERASING,
    WIFI_SECTION_STATE_MAIN_ERASED,
    WIFI_SECTION_STATE_MAIN_WRITTING,
    WIFI_SECTION_STATE_MAIN_WRITE_PENDING,
    WIFI_SECTION_STATE_MAIN_WRITTEN,
    WIFI_SECTION_STATE_MAIN_DONE,
    WIFI_SECTION_STATE_BAK_ERASING,
    WIFI_SECTION_STATE_BAK_ERASED,
    WIFI_SECTION_STATE_BAK_WRITTING,
    WIFI_SECTION_STATE_BAK_WRITE_PENDING,
    WIFI_SECTION_STATE_BAK_WRITTEN,
    WIFI_SECTION_STATE_BAK_DONE,
} WIFI_SECTION_STATE;

typedef struct {
    bool is_update;
    WIFI_SECTION_STATE state;
    uint32_t written_size;
} WIFI_SECTION_FLUSH_STATE;

static WIFI_SECTION_FLUSH_STATE wifi_section_flush_state;
static int wifi_section_is_init = 0;
static bool wifi_section_data_is_init = false;
static uint32_t _wifi_section_main_start;
static uint32_t _wifi_section_bak_start;
static uint32_t _wifi_section_sector_size;
#ifndef RAM_WIFI_SECTION
static uint8_t _wifi_section_burn_buf[WIFI_SECTION_SIZE];
#endif

WIFI_SECTION_T* wifi_section_p = NULL;

#ifdef RTOS
static osMutexId_t wifi_section_mutex_id = NULL;
#endif

/*
 *Note: the WIFI_SECTION_MIRROR_RAM_SIZE must be power of 2
 */
#if defined(__ARM_ARCH_8M_MAIN__)
#define __WIFI_SECTION_BUF_MPU_ALIGNED __ALIGNED(0x20)
#else
/*
 * armv7 mpu require the address must be aligned to the section size and
 * the section size must be algined to power of 2
 */
#define __WIFI_SECTION_BUF_MPU_ALIGNED __ALIGNED(WIFI_SECTION_MIRROR_RAM_SIZE)
#endif

#ifndef RAM_WIFI_SECTION
static WIFI_SECTION_MIRROR_BUF_T local_section_data __WIFI_SECTION_BUF_MPU_ALIGNED
    __attribute__((section(".sram_data"))) =
#else
static WIFI_SECTION_MIRROR_BUF_T local_section_data =
#endif
        {
            .wifi_section = {
                {
                    // header
                    WIFI_SECTION_MAGIC_NUMBER,
                    WIFI_SECTION_MAJOR_VERSION,
                    WIFI_SECTION_MINOR_VERSION,
                    WIFI_SECTION_VALID_LEN,
                    0,
                },
                // TODO:
                // If want to extend the wifi section while keeping the history information,
                // append the new items to the tail of WIFI_SECTION_T and
                // set their intial content here
            },
};

STATIC_ASSERT(sizeof(local_section_data) <= WIFI_SECTION_MIRROR_RAM_SIZE, "wifi section local buffer too small");

static int wifi_section_flush(bool is_async);

static bool wifi_section_data_is_valid(WIFI_SECTION_T* wifi_section) {
    bool is_valid = false;

#ifndef RAM_WIFI_SECTION
    WIFI_SECTION_HEADER_T* header = &wifi_section->header;
    uint8_t* pData = (uint8_t*)wifi_section + WIFI_SECTION_HEADER_SIZE;

    TRACE(0, "wifi_section magic 0x%x valid len %d", header->magicNumber,
          header->validLen);
    TRACE(0, "Former major ver %d current major ver %d", header->majorVersion,
          WIFI_SECTION_MAJOR_VERSION);

    if ((WIFI_SECTION_MAJOR_VERSION == header->majorVersion) &&
        (WIFI_SECTION_MAGIC_NUMBER == header->magicNumber)) {
        TRACE(2, "Former wifi_section valid len %d", header->validLen);
        TRACE(2, "Current FW version wifi_section valid len %d", WIFI_SECTION_VALID_LEN);

        // check whether the data length is valid
        if (header->validLen <= _wifi_section_sector_size - WIFI_SECTION_HEADER_SIZE) {
            // check crc32
            uint32_t crc = crc32_c(0, pData, header->validLen);
            TRACE(1, "generated crc32: 0x%x, header crc: 0x%x", crc, header->crc32);
            if (crc == header->crc32) {
                // correct
                TRACE(2, "wifi_section is valid.");

                if (WIFI_SECTION_VALID_LEN < header->validLen) {
                    TRACE(0,
                          "Valid length of wifi_section must be increased,"
                          "use the default value.");
                } else {
                    if (WIFI_SECTION_VALID_LEN > header->validLen) {
                        TRACE(2, "wifi_section is extended! (0x%x) -> (0x%x)",
                              header->validLen, WIFI_SECTION_VALID_LEN);
                    }
                    is_valid = true;
                }
            }
        }
    }
#endif

    return is_valid;
}

static bool wifi_section_items_is_valid(WIFI_SECTION_T* wifi_section) {
    bool is_valid = false;

#ifndef RAM_WIFI_SECTION
    // TODO:  add cheking for wifi_section items.

    is_valid = true;
#endif

    return is_valid;
}

static void wifi_section_reset_sdk_info(WIFI_SECTION_T* wifi_section, WIFI_SECTION_REBUILD_TYPE_E rebuild_type) {
    switch (rebuild_type) {
        case WIFI_SECTION_REBUILD_CUSTOMER_ONLY:
            memset((uint8_t*)wifi_section + (uint32_t) & (((WIFI_SECTION_T*)0)->customer_owned_start), 0,
                   sizeof(WIFI_SECTION_T) - (uint32_t) & (((WIFI_SECTION_T*)0)->customer_owned_start));
            break;
        default:
            break;
    }

    wifi_section->header.magicNumber = WIFI_SECTION_MAGIC_NUMBER;
    wifi_section->header.majorVersion = WIFI_SECTION_MAJOR_VERSION;
    wifi_section->header.minorVersion = WIFI_SECTION_MINOR_VERSION;
    wifi_section->header.validLen = WIFI_SECTION_VALID_LEN;
    wifi_section->header.crc32 =
        crc32_c(0, ((uint8_t*)wifi_section + WIFI_SECTION_HEADER_SIZE),
                WIFI_SECTION_VALID_LEN);
}

static void wifi_section_set_default(WIFI_SECTION_T* wifi_section, WIFI_SECTION_REBUILD_TYPE_E rebuild_type) {
    switch (rebuild_type) {
        case WIFI_SECTION_REBUILD_SDK_ONLY:
            memset((uint8_t*)wifi_section, 0, (uint32_t) & (((WIFI_SECTION_T*)0)->sdk_owned_end));
            break;
        case WIFI_SECTION_REBUILD_CUSTOMER_ONLY:
            memset((uint8_t*)wifi_section + (uint32_t) & (((WIFI_SECTION_T*)0)->customer_owned_start), 0,
                   sizeof(WIFI_SECTION_T) - (uint32_t) & (((WIFI_SECTION_T*)0)->customer_owned_start));
            break;
        default:
            memset((uint8_t*)wifi_section, 0, sizeof(WIFI_SECTION_T));
            break;
    }

    wifi_section->header.magicNumber = WIFI_SECTION_MAGIC_NUMBER;
    wifi_section->header.majorVersion = WIFI_SECTION_MAJOR_VERSION;
    wifi_section->header.minorVersion = WIFI_SECTION_MINOR_VERSION;
    wifi_section->header.validLen = WIFI_SECTION_VALID_LEN;
    wifi_section->header.crc32 =
        crc32_c(0, ((uint8_t*)wifi_section + WIFI_SECTION_HEADER_SIZE),
                WIFI_SECTION_VALID_LEN);
}

#ifdef RTOS
static const osMutexAttr_t wifi_section_mutex_attr = {
    .name = "wifi_section_mutex",
    .attr_bits = osMutexRecursive | osMutexPrioInherit | osMutexRobust,
    .cb_mem = NULL,
    .cb_size = 0U,
};

static void _wifi_section_mutex_init(void) {
    wifi_section_mutex_id = osMutexNew(&wifi_section_mutex_attr);
    ASSERT(wifi_section_mutex_id, "cannot create wifi section mutex");
}

static void _wifi_section_mutex_wait(void) {
    if (wifi_section_mutex_id && !in_int_locked()) {
        osMutexAcquire(wifi_section_mutex_id, osWaitForever);
    }
}

static void _wifi_section_mutex_release(void) {
    if (wifi_section_mutex_id && !in_int_locked()) {
        osMutexRelease(wifi_section_mutex_id);
    }
}

#if !defined(NORFLASH_API_FLUSH_IN_SLEEP_HOOK)
static void async_flush_confirm_timer_callback(void const* param);
osTimerDef(WIFI_SECTION_NORFLASH_ASYNC_CONFIRM_TIMER, async_flush_confirm_timer_callback);
static osTimerId debounce_timer;
static void _wifi_section_async_flush_timer_init(void) {
    debounce_timer = osTimerCreate(osTimer(WIFI_SECTION_NORFLASH_ASYNC_CONFIRM_TIMER), osTimerOnce, NULL);
    if (debounce_timer == NULL) {
        TRACE(1, "Failed to Create async flush timer\n");
    }
}
#endif  // NORFLASH_API_FLUSH_IN_SLEEP_HOOK
#endif  // RTOS

static void wifi_section_norflash_init(void) {
#ifndef RAM_WIFI_SECTION
    enum NORFLASH_API_RET_T result;
    enum HAL_FLASH_ID_T dev_id;
    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;

    dev_id = norflash_api_get_dev_id_by_addr((uint32_t)__wifi_userdata_start);
    block_size = norflash_api_get_block_size(dev_id);
    sector_size = norflash_api_get_sector_size(dev_id);
    page_size = norflash_api_get_page_size(dev_id);

    result = norflash_api_register(NORFLASH_API_MODULE_ID_WIFI,
                                   dev_id,
                                   ((uint32_t)__wifi_userdata_start),
                                   ((uint32_t)__wifi_userdata_end - (uint32_t)__wifi_userdata_start),
                                   block_size,
                                   sector_size,
                                   page_size,
                                   sector_size * 2,
                                   wifi_section_norflash_callback);
    ASSERT(result == NORFLASH_API_OK, "wifi_section_norflash_init: module register failed! result = %d.", result);
#endif
}

uint32_t wifi_section_pre_write_operation(void) {
    int ret = 0;
    uint32_t wifi_section_start = (uint32_t)&local_section_data.wifi_section;
    uint32_t len = WIFI_SECTION_MIRROR_RAM_SIZE;

    _wifi_section_mutex_wait();
    ret = mpu_set(wifi_section_start, len, MPU_ATTR_READ_WRITE, MEM_ATTR_INT_SRAM);
    TRACE(2, "set wifi_section ram RW: 0x%x len %d result %d", wifi_section_start, len, ret);
    return 0;
}

void wifi_section_post_write_operation(uint32_t lock) {
    int ret = 0;
    uint32_t wifi_section_start = (uint32_t)&local_section_data.wifi_section;
    uint32_t len = WIFI_SECTION_MIRROR_RAM_SIZE;

    ret = mpu_set(wifi_section_start, len, MPU_ATTR_READ, MEM_ATTR_INT_SRAM);
    _wifi_section_mutex_release();
    TRACE(2, "set wifi_section ram RO: 0x%x len %d result %d", wifi_section_start, len, ret);
}

static POSSIBLY_UNUSED bool wifi_section_is_crc_check_pass(WIFI_SECTION_T* wifi_section) {
    WIFI_SECTION_HEADER_T* header = &wifi_section->header;
    if (WIFI_SECTION_MAGIC_NUMBER != header->magicNumber) {
        return false;
    }

    if (header->validLen >= (_wifi_section_sector_size - WIFI_SECTION_HEADER_SIZE)) {
        return false;
    }

    uint8_t* pData = (uint8_t*)wifi_section + WIFI_SECTION_HEADER_SIZE;
    uint32_t crc = crc32_c(0, pData, header->validLen);
    TRACE(1, "generated crc32: 0x%x, header crc: 0x%x", crc, header->crc32);
    if (crc == header->crc32) {
        return true;
    } else {
        return false;
    }
}

static void wifi_section_data_init(void) {
    uint32_t lock;
    bool main_is_valid = false;
    bool bak_is_valid = false;
    bool data_is_valid = false;
    enum HAL_FLASH_ID_T dev_id;

    if (wifi_section_data_is_init) {
        return;
    }
    dev_id = norflash_api_get_dev_id_by_addr((uint32_t)__wifi_userdata_start);
    _wifi_section_sector_size = norflash_api_get_sector_size(dev_id);

    _wifi_section_main_start = (uint32_t)__wifi_userdata_start;
    _wifi_section_bak_start = (uint32_t)__wifi_userdata_start + _wifi_section_sector_size;

    TRACE(0, "wifi_section: %p~%p, size: %d", __wifi_userdata_start, __wifi_userdata_end, (uint32_t)__wifi_userdata_end - (uint32_t)__wifi_userdata_start);

    lock = wifi_section_pre_write_operation();
    wifi_section_norflash_init();

    wifi_section_flush_state.is_update = false;
    wifi_section_flush_state.written_size = 0;
    wifi_section_flush_state.state = WIFI_SECTION_STATE_IDLE;

    wifi_section_p = &local_section_data.wifi_section;

    if (wifi_section_p->header.magicNumber != WIFI_SECTION_MAGIC_NUMBER ||
        wifi_section_p->header.majorVersion != WIFI_SECTION_MAJOR_VERSION ||
        wifi_section_p->header.minorVersion != WIFI_SECTION_MINOR_VERSION ||
        wifi_section_p->header.validLen >= (_wifi_section_sector_size - WIFI_SECTION_HEADER_SIZE)) {
        ASSERT(0, "%s: local_section_data error!(0x%x,0x%x,0x%x,0x%x)",
               __func__,
               wifi_section_p->header.magicNumber,
               wifi_section_p->header.majorVersion,
               wifi_section_p->header.minorVersion,
               wifi_section_p->header.validLen);
    }

    // Check main sector.
    if (wifi_section_data_is_valid((WIFI_SECTION_T*)_wifi_section_main_start) && wifi_section_items_is_valid((WIFI_SECTION_T*)_wifi_section_main_start)) {
        // TRACE(2,"%s,main sector is valid.",__func__);
        main_is_valid = true;
    } else {
        TRACE(1, "%s,main sector is invalid!", __func__);
        main_is_valid = false;
    }

    // Check bak secotr.
    if (wifi_section_data_is_valid((WIFI_SECTION_T*)_wifi_section_bak_start) && wifi_section_items_is_valid((WIFI_SECTION_T*)_wifi_section_bak_start)) {
        // TRACE(2,"%s,bak sector is valid.",__func__);
        bak_is_valid = true;
    } else {
        TRACE(1, "%s,bak sector is invalid!", __func__);
        bak_is_valid = false;
    }

    if (main_is_valid) {
        data_is_valid = true;
        if (!bak_is_valid) {
            wifi_section_flush_state.is_update = true;
            wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_DONE;
        }
    } else {
        if (bak_is_valid) {
            data_is_valid = true;
            wifi_section_flush_state.is_update = true;
            wifi_section_flush_state.state = WIFI_SECTION_STATE_IDLE;
        } else {
            data_is_valid = false;
        }
    }

    if (data_is_valid) {
        TRACE(2, "%s,data is valid.", __func__);
        if (main_is_valid) {
            memcpy((uint8_t*)wifi_section_p + WIFI_SECTION_HEADER_SIZE,
                   (uint8_t*)_wifi_section_main_start + WIFI_SECTION_HEADER_SIZE,
                   WIFI_SECTION_VALID_LEN);
        } else {
            memcpy((uint8_t*)wifi_section_p + WIFI_SECTION_HEADER_SIZE,
                   (uint8_t*)_wifi_section_bak_start + WIFI_SECTION_HEADER_SIZE,
                   WIFI_SECTION_VALID_LEN);
        }
        wifi_section_p->header.crc32 =
            crc32_c(0,
                    ((uint8_t*)wifi_section_p + WIFI_SECTION_HEADER_SIZE),
                    wifi_section_p->header.validLen);
    } else {
        TRACE(1, "%s,data invalid, rebuild... ", __func__);
        wifi_section_set_default(wifi_section_p, WIFI_SECTION_REBUILD_ALL);
        TRACE(2, "%s,rebuild crc = 0x%x. ", __func__, wifi_section_p->header.crc32);
        // need to update the content in the flash
        wifi_section_update();
    }

    wifi_section_data_is_init = true;

    wifi_section_post_write_operation(lock);

    if (wifi_section_flush_state.is_update) {
        wifi_section_flush(false);
    }
    TRACE(2, "%s,done.", __func__);

    TRACE(0, "sdk_owned_end: %d customer_owned_start: %d",
          (uint32_t) & (((WIFI_SECTION_T*)0)->sdk_owned_end),
          (uint32_t) & (((WIFI_SECTION_T*)0)->customer_owned_start));
}

int wifi_section_get_ptr(void** ptr, int* size) {
    if (!ptr) { TRACE(0, "Err: !ptr"); return -1; }
    if (!size) { TRACE(0, "Err: !size"); return -1; }

    *ptr = wifi_section_p;
    *size = sizeof(WIFI_SECTION_T);
    return 0;
}

void wifi_section_update(void) {
    wifi_section_flush_state.is_update = true;
#ifndef RAM_WIFI_SECTION
    norflash_api_hook_activate();
#endif
}

#ifndef RAM_WIFI_SECTION
static int wifi_section_flush_main(bool is_async) {
    enum NORFLASH_API_RET_T ret = NORFLASH_API_OK;
    uint32_t crc;
    enum HAL_FLASH_ID_T dev_id;

    ret = norflash_api_get_dev_id(NORFLASH_API_MODULE_ID_WIFI, &dev_id);
    if (ret) {
        TRACE(1, "%s,norflash_api_get_dev_id fail ret = %d.", __func__, ret);
        goto _func_end;
    }

    if (NULL == wifi_section_p) {
        TRACE(1, "%s,wifi_section_p is null.", __func__);
        goto _func_end;
    }

    if (is_async) {
        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE && wifi_section_flush_state.is_update == true) {
            TRACE(3, "%s: async flush begin!", __func__);
        }

        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_ERASING) {
            if (wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_ERASING;
                // TRACE(4,"%s: WIFI_SECTION_STATE_MAIN_ERASING", __func__);
            }

            ret = norflash_api_erase(NORFLASH_API_MODULE_ID_WIFI,
                                     (uint32_t)(__wifi_userdata_start),
                                     _wifi_section_sector_size,
                                     true);
            if (ret == NORFLASH_API_OK) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_ERASED;
                // TRACE(4,"%s: WIFI_SECTION_STATE_MAIN_ERASED", __func__);
                // TRACE(4,"%s: norflash_api_erase ok,addr = 0x%x.",__func__,_wifi_section_main_start);
            } else if (ret == NORFLASH_API_BUFFER_FULL) {
                norflash_api_flush();
            } else {
                ASSERT(0, "%s: norflash_api_erase err,ret = %d,addr = 0x%x.", __func__, ret, _wifi_section_main_start);
            }
        } else if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_ERASED) {
            uint32_t tmpLock = wifi_section_pre_write_operation();

            crc = crc32_c(0, (uint8_t*)wifi_section_p + WIFI_SECTION_HEADER_SIZE,
                          WIFI_SECTION_VALID_LEN);
            wifi_section_p->header.crc32 = crc;
            ASSERT(wifi_section_data_is_valid(wifi_section_p) && wifi_section_items_is_valid(wifi_section_p),
                   "%s wifi_section is invalid!", __func__);
            memcpy(_wifi_section_burn_buf, (uint8_t*)wifi_section_p, _wifi_section_sector_size);
            wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_WRITE_PENDING;
            wifi_section_flush_state.is_update = false;
            wifi_section_post_write_operation(tmpLock);
            // TRACE(4,"%s: WIFI_SECTION_STATE_MAIN_WRITE_PENDING", __func__);
        } else if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_WRITE_PENDING) {
            ret = norflash_api_write(NORFLASH_API_MODULE_ID_WIFI,
                                     (uint32_t)(__wifi_userdata_start),
                                     (uint8_t*)_wifi_section_burn_buf,
                                     _wifi_section_sector_size,
                                     true);

            if (ret == NORFLASH_API_OK) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_WRITTEN;
                // TRACE(4,"%s: WIFI_SECTION_STATE_MAIN_WRITTEN", __func__);
                // TRACE(4,"%s: norflash_api_write ok,addr = 0x%x.",__func__,_wifi_section_main_start);
            } else if (ret == NORFLASH_API_BUFFER_FULL) {
                norflash_api_flush();
            } else {
                ASSERT(0, "%s: norflash_api_write err,ret = %d,addr = 0x%x.", __func__, ret, _wifi_section_main_start);
            }
        } else if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_WRITTEN) {
            if (norflash_api_get_used_buffer_count(NORFLASH_API_MODULE_ID_WIFI, NORFLASH_API_ALL) == 0) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_DONE;
                // TRACE(3,"%s: async flush done.", __func__);
            } else {
                norflash_api_flush();
            }
        } else {
            ASSERT(0, "%s: wifi_section_flush_state.state ERROR stat = %d.",
                   __func__, wifi_section_flush_state.state);
        }
    } else {
        // TRACE(3,"%s: sync flush begin!", __func__);
        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_ERASING) {
            do {
                ret = norflash_api_erase(NORFLASH_API_MODULE_ID_WIFI,
                                         (uint32_t)(__wifi_userdata_start),
                                         _wifi_section_sector_size,
                                         true);
                if (ret == NORFLASH_API_OK) {
                    wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_ERASED;
                    // TRACE(4,"%s: norflash_api_erase ok,addr = 0x%x.",__func__, _wifi_section_main_start);
                } else if (ret == NORFLASH_API_BUFFER_FULL) {
                    do {
                        norflash_api_flush();
                    } while (norflash_api_get_free_buffer_count(dev_id, NORFLASH_API_ERASING) == 0);
                } else {
                    ASSERT(0, "%s: norflash_api_erase err,ret = %d,addr = 0x%x.", __func__, ret, _wifi_section_main_start);
                }

            } while (ret == NORFLASH_API_BUFFER_FULL);
        }

        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_ERASED) {
            uint32_t tmpLock = wifi_section_pre_write_operation();
            crc = crc32_c(0, (uint8_t*)wifi_section_p + WIFI_SECTION_HEADER_SIZE,
                          WIFI_SECTION_VALID_LEN);
            wifi_section_p->header.crc32 = crc;
            ASSERT(wifi_section_data_is_valid(wifi_section_p) && wifi_section_items_is_valid(wifi_section_p),
                   "%s wifi_section is invalid!", __func__);
            memcpy(_wifi_section_burn_buf, (uint8_t*)wifi_section_p, _wifi_section_sector_size);
            wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_WRITE_PENDING;
            wifi_section_flush_state.is_update = false;
            wifi_section_post_write_operation(tmpLock);
        }

        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_WRITE_PENDING) {
            do {
                ret = norflash_api_write(NORFLASH_API_MODULE_ID_WIFI,
                                         (uint32_t)(__wifi_userdata_start),
                                         (uint8_t*)_wifi_section_burn_buf,
                                         _wifi_section_sector_size,
                                         true);
                if (ret == NORFLASH_API_OK) {
                    wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_WRITTEN;
                    // TRACE(4,"%s: norflash_api_write ok,addr = 0x%x.",__func__,_wifi_section_main_start);
                } else if (ret == NORFLASH_API_BUFFER_FULL) {
                    do {
                        norflash_api_flush();
                    } while (norflash_api_get_free_buffer_count(dev_id, NORFLASH_API_WRITTING) == 0);
                } else {
                    ASSERT(0, "%s: norflash_api_write err,ret = %d,addr = 0x%x.", __func__, ret, _wifi_section_main_start);
                }
            } while (ret == NORFLASH_API_BUFFER_FULL);
        }

        do {
            norflash_api_flush();
        } while (norflash_api_get_used_buffer_count(NORFLASH_API_MODULE_ID_WIFI, NORFLASH_API_ALL) > 0);

        wifi_section_flush_state.state = WIFI_SECTION_STATE_MAIN_DONE;

        // TRACE(3,"%s: sync flush done.", __func__);
    }
_func_end:
    return (ret == NORFLASH_API_OK) ? 0 : 1;
}

static int wifi_section_flush_bak(bool is_async) {
    enum NORFLASH_API_RET_T ret = NORFLASH_API_OK;
    uint8_t* burn_buf = (uint8_t*)_wifi_section_burn_buf;
    enum HAL_FLASH_ID_T dev_id;

    ret = norflash_api_get_dev_id(NORFLASH_API_MODULE_ID_WIFI, &dev_id);
    if (ret) {
        TRACE(1, "%s,norflash_api_get_dev_id fail ret = %d.", __func__, ret);
        goto _func_end;
    }

    if (is_async) {
        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_DONE || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_ERASING) {
            if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_DONE) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_ERASING;
                // TRACE(3,"%s: async flush begin", __func__);
            }

            ret = norflash_api_erase(NORFLASH_API_MODULE_ID_WIFI,
                                     _wifi_section_bak_start,
                                     _wifi_section_sector_size,
                                     true);
            if (ret == NORFLASH_API_OK) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_ERASED;
                // TRACE(4,"%s: norflash_api_erase ok,addr = 0x%x.",
                //        __func__,_wifi_section_bak_start);
            } else if (ret == NORFLASH_API_BUFFER_FULL) {
                norflash_api_flush();
            } else {
                ASSERT(0, "%s: norflash_api_erase err,ret = %d,addr = 0x%x.",
                       __func__, ret, _wifi_section_bak_start);
            }
        } else if (wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_ERASED ||
                   wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITTING) {
            wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_WRITTING;
            // TRACE(4,"%s: WIFI_SECTION_STATE_BAK_WRITTING", __func__);

            ret = norflash_api_read(NORFLASH_API_MODULE_ID_WIFI,
                                    _wifi_section_main_start + wifi_section_flush_state.written_size,
                                    burn_buf,
                                    _wifi_section_sector_size);
            ASSERT(ret == NORFLASH_API_OK, "norflash_api_read failed! ret = %d, addr = 0x%x.",
                   (int32_t)ret, _wifi_section_main_start + wifi_section_flush_state.written_size);
            wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_WRITE_PENDING;
        } else if (wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITE_PENDING) {
            ret = norflash_api_write(NORFLASH_API_MODULE_ID_WIFI,
                                     _wifi_section_bak_start + wifi_section_flush_state.written_size,
                                     burn_buf,
                                     _wifi_section_sector_size,
                                     true);

            if (ret == NORFLASH_API_OK) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_WRITTEN;
            } else if (ret == NORFLASH_API_BUFFER_FULL) {
                norflash_api_flush();
            } else {
                ASSERT(0, "%s: norflash_api_write err,ret = %d,addr = 0x%x.",
                       __func__, ret, _wifi_section_bak_start + wifi_section_flush_state.written_size);
            }
        } else if (wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITTEN) {
            if (norflash_api_get_used_buffer_count(NORFLASH_API_MODULE_ID_WIFI, NORFLASH_API_ALL) == 0) {
                wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_DONE;
                // TRACE(3,"%s: async flush done.", __func__);
            } else {
                norflash_api_flush();
            }
        } else {
            ASSERT(0, "%s: wifi_section_flush_state.state ERROR stat = %d.",
                   __func__, wifi_section_flush_state.state);
        }
    } else {
        // TRACE(3,"%s: sync flush begin.", __func__);
        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_DONE || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_ERASING) {
            do {
                ret = norflash_api_erase(NORFLASH_API_MODULE_ID_WIFI,
                                         _wifi_section_bak_start,
                                         _wifi_section_sector_size,
                                         true);
                if (ret == NORFLASH_API_OK) {
                    wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_ERASED;
                    // TRACE(4,"%s: norflash_api_erase ok,addr = 0x%x.",
                    //     __func__, _wifi_section_bak_start);
                    break;
                } else if (ret == NORFLASH_API_BUFFER_FULL) {
                    do {
                        norflash_api_flush();
                    } while (norflash_api_get_free_buffer_count(dev_id, NORFLASH_API_ERASING) == 0);
                } else {
                    ASSERT(0, "%s: norflash_api_erase err,ret = %d,addr = 0x%x.", __func__, ret, _wifi_section_bak_start);
                }
            } while (ret == NORFLASH_API_BUFFER_FULL);
        }

        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_ERASED ||
            wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITTEN) {
            wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_WRITTEN;
            ret = norflash_api_read(NORFLASH_API_MODULE_ID_WIFI,
                                    _wifi_section_main_start + wifi_section_flush_state.written_size,
                                    burn_buf,
                                    _wifi_section_sector_size);
            ASSERT(ret == NORFLASH_API_OK, "norflash_api_read failed! ret = %d, addr = 0x%x.",
                   (int32_t)ret, _wifi_section_main_start + wifi_section_flush_state.written_size);
            wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_WRITE_PENDING;
        }

        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITE_PENDING) {
            do {
                ret = norflash_api_write(NORFLASH_API_MODULE_ID_WIFI,
                                         _wifi_section_bak_start + wifi_section_flush_state.written_size,
                                         burn_buf,
                                         _wifi_section_sector_size,
                                         true);
                if (ret == NORFLASH_API_OK) {
                    wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_WRITTEN;
                    break;
                } else if (ret == NORFLASH_API_BUFFER_FULL) {
                    do {
                        norflash_api_flush();
                    } while (norflash_api_get_free_buffer_count(dev_id, NORFLASH_API_WRITTING) == 0);
                } else {
                    ASSERT(0, "%s: norflash_api_write err,ret = %d,addr = 0x%x.",
                           __func__, ret, _wifi_section_bak_start + wifi_section_flush_state.written_size);
                }
            } while (1);
        }

        do {
            norflash_api_flush();
        } while (norflash_api_get_used_buffer_count(NORFLASH_API_MODULE_ID_WIFI, NORFLASH_API_ALL) > 0);

        // TRACE(3,"%s: sync flush done.", __func__);
        wifi_section_flush_state.state = WIFI_SECTION_STATE_BAK_DONE;
    }

    if (wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_DONE) {
        // TRACE(3,"%s: WIFI_SECTION_STATE_IDLE", __func__);
        wifi_section_flush_state.state = WIFI_SECTION_STATE_IDLE;
    }

_func_end:
    return (ret == NORFLASH_API_OK) ? 0 : 1;
}
#endif

static int wifi_section_flush(bool is_async) {
    int ret = 0;
    uint32_t lk = 0;
#ifdef RTOS
#if defined(__NuttX__)
    if (sched_idletask()) {
        lk = int_lock();
    } else
#endif
    {
        if (norflash_api_flush_is_in_task()) {
            _wifi_section_mutex_wait();
        } else {
            lk = int_lock_global();
        }
    }
#endif
#ifndef RAM_WIFI_SECTION
    do {
        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE && wifi_section_flush_state.is_update == false) {
            break;
        }

        if ((wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE && wifi_section_flush_state.is_update == true) || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_ERASING || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_ERASED || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_WRITTING || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_WRITE_PENDING || wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_WRITTEN) {
            ret = wifi_section_flush_main(is_async);
            if (is_async) {
                break;
            }
        }

        if (wifi_section_flush_state.state == WIFI_SECTION_STATE_MAIN_DONE || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_ERASING || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_ERASED || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITTING || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITE_PENDING || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_WRITTEN || wifi_section_flush_state.state == WIFI_SECTION_STATE_BAK_DONE) {
            ret = wifi_section_flush_bak(is_async);
        }
    } while (!is_async);

#endif
#ifdef RTOS
#if defined(__NuttX__)
    if (sched_idletask())
        int_unlock_global(lk);
    else
#endif
    {
        if (norflash_api_flush_is_in_task()) {
            _wifi_section_mutex_release();
        } else {
            int_unlock_global(lk);
        }
    }
#endif
    return ret;
}

void wifi_section_norflash_callback(void* param) {
    NORFLASH_API_OPERA_RESULT* opera_result;
    opera_result = (NORFLASH_API_OPERA_RESULT*)param;
    TRACE(6, "%s:type=%d,addr=0x%x,len=0x%x,rem=%d,rst=%d,suspend=%d",
          __func__,
          opera_result->type,
          opera_result->addr,
          opera_result->len,
          opera_result->remain_num,
          opera_result->result,
          opera_result->suspend_num);
}

void wifi_section_init(void) {
    if (wifi_section_is_init) {
        return;
    }
#ifdef RTOS
    _wifi_section_mutex_init();
#if !defined(NORFLASH_API_FLUSH_IN_SLEEP_HOOK)
    _wifi_section_async_flush_timer_init();
#endif  // NORFLASH_API_FLUSH_IN_SLEEP_HOOK
#endif  // RTOS
    wifi_section_open();
    wifi_section_is_init = 1;
}

int wifi_section_open() {
    wifi_section_data_init();
    wifi_section_conn_init();
#ifdef XPLAY_INFO_IN_FLASH
    wifi_section_xplay_init();
#endif
#ifdef MALINKER_INFO_IN_FLASH
    wifi_section_malinker_init();
#endif
#ifdef NAN_INFO_IN_FLASH
    wifi_section_nan_init();
#endif
#ifndef RAM_WIFI_SECTION
    norflash_api_set_hook(NORFLASH_API_HOOK_USER_WIFI, wifi_section_flash_flush_in_sleep);
#endif
    return 0;
}

void wifi_section_update_runtime_userdata(void) {
    wifi_section_update();
}

int wifi_section_touch_cause_flush(void) {
    wifi_section_update_runtime_userdata();
    return 0;
}

void wifi_section_sector_clear(void) {
#ifndef RAM_WIFI_SECTION
    enum NORFLASH_API_RET_T ret;

    ret = norflash_api_erase(NORFLASH_API_MODULE_ID_WIFI,
                             (uint32_t)__wifi_userdata_start,
                             _wifi_section_sector_size,
                             false);
    ASSERT(ret == NORFLASH_API_OK,
           "%s: norflash_api_erase(0x%x) failed! ret = %d.",
           __func__, (uint32_t)__wifi_userdata_start, (int32_t)ret);

    ret = norflash_api_erase(NORFLASH_API_MODULE_ID_WIFI,
                             (uint32_t)__wifi_userdata_start + _wifi_section_sector_size,
                             _wifi_section_sector_size,
                             false);
    ASSERT(ret == NORFLASH_API_OK,
           "%s: norflash_api_erase(0x%x) failed! ret = %d.",
           __func__, (uint32_t)__wifi_userdata_start + _wifi_section_sector_size, (int32_t)ret);
#endif
}

void wifi_section_rebuild(WIFI_SECTION_REBUILD_TYPE_E rebuild_type) {
    if (wifi_section_p) {
        TRACE(1, "%s: begin.", __func__);
        uint32_t wifi_section_start;
        wifi_section_start = (uint32_t)&local_section_data.wifi_section;
        uint32_t lock = int_lock_global();
        mpu_set(wifi_section_start, WIFI_SECTION_MIRROR_RAM_SIZE, MPU_ATTR_READ_WRITE, MEM_ATTR_INT_SRAM);
        wifi_section_reset_sdk_info(wifi_section_p, rebuild_type);
        mpu_set(wifi_section_start, WIFI_SECTION_MIRROR_RAM_SIZE, MPU_ATTR_READ, MEM_ATTR_INT_SRAM);
        wifi_section_update();
        int_unlock_global(lock);
        wifi_section_flash_flush();
        TRACE(1, "%s: done.", __func__);
    } else {
        TRACE(1, "%s: begin. wifi_section_p = null.", __func__);
        uint32_t lock = int_lock_global();
        wifi_section_sector_clear();
        wifi_section_data_is_init = false;
        wifi_section_data_init();
        int_unlock_global(lock);
        TRACE(1, "%s: done.", __func__);
    }
}

static uint32_t lastFlushCheckPointInMs = 0;

static void wifi_section_reset_flush_checkpoint(void) {
    lastFlushCheckPointInMs = GET_CURRENT_MS();
}

#if defined(RTOS) && !defined(NORFLASH_API_FLUSH_IN_SLEEP_HOOK)
static void async_flush_confirm_timer_callback(void const* param) {
    norflash_api_hook_activate();
}

static bool wifi_section_norflash_async_flush_check() {
    static bool flush_is_delay = false;
    bool ret = false;

    if (!flush_is_delay) {
        osStatus_t status = osTimerStart(debounce_timer, WIFI_SECTION_ASYNC_FLUSH_CONFIRM_TIME_MS);
        if (status == osOK) {
            flush_is_delay = true;
        } else {
            ret = true;
        }
    } else {
        if (osTimerIsRunning(debounce_timer)) {
            osTimerStop(debounce_timer);
            osStatus_t status = osTimerStart(debounce_timer, WIFI_SECTION_ASYNC_FLUSH_CONFIRM_TIME_MS);
            if (status != osOK) {
                ret = true;
                flush_is_delay = false;
            }
        } else {
            ret = true;
            flush_is_delay = false;
        }
    }
    return ret;
}
#endif

static bool wifi_section_is_timer_expired_to_check(void) {
    uint32_t passedTimerMs;
    uint32_t currentTimerMs = GET_CURRENT_MS();

#if defined(RTOS) && !defined(NORFLASH_API_FLUSH_IN_SLEEP_HOOK)
    return wifi_section_norflash_async_flush_check();
#endif

    if (0 == lastFlushCheckPointInMs) {
        passedTimerMs = currentTimerMs;
    } else {
        if (currentTimerMs >= lastFlushCheckPointInMs) {
            passedTimerMs = currentTimerMs - lastFlushCheckPointInMs;
        } else {
            passedTimerMs = TICKS_TO_MS(0xFFFFFFFF) - lastFlushCheckPointInMs + currentTimerMs + 1;
        }
    }

    if (passedTimerMs > WIFI_SECTION_FLUSH_EXECUTION_INTERVAL_MS) {
        return true;
    } else {
        return false;
    }
}

void wifi_section_flash_flush(void) {
#ifndef RAM_WIFI_SECTION
    wifi_section_flush(false);
    wifi_section_reset_flush_checkpoint();
#endif
}

void wifi_section_execute_async_flush(void) {
    int ret = wifi_section_flush(true);

    if (0 == ret) {
        wifi_section_reset_flush_checkpoint();
    }
}

int wifi_section_flash_flush_in_sleep(void) {
    if ((WIFI_SECTION_STATE_IDLE == wifi_section_flush_state.state) &&
        !wifi_section_is_timer_expired_to_check()) {
        return 0;
    }

    wifi_section_execute_async_flush();
    if (wifi_section_flush_state.state == WIFI_SECTION_STATE_IDLE && wifi_section_flush_state.is_update == false) {
        return 0;
    } else {
        return 1;
    }
}
