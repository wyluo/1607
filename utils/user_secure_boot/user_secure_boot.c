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
#include "stdint.h"
#include "stdbool.h"
#include "plat_types.h"
#include "export_fn_rom.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "plat_addr_map.h"
#include "pmu.h"
#include "string.h"
#include "stdio.h"

#include "tool_msg.h"
#include "cmsis_nvic.h"
#include "norflash_cfg.h"
#include "hal_norflash.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "user_secure_boot.h"

#include "ed25519.h"
#include "rsa.h"
#include "rsa_bn.h"

#define USER_SECURE_DEBUG_ENABLE

#ifndef SECURE_BOOT_CHAIN_FLASH_ID
#define SECURE_BOOT_CHAIN_FLASH_ID  (HAL_FLASH_ID_0)
#endif

#ifdef USER_SECURE_DEBUG_ENABLE
#define USER_SECURE_TRACE TRACE
#define USER_SECURE_DUMP8   DUMP8
#define USER_SECURE_ASSERT ASSERT
#else
#define USER_SECURE_TRACE(s,...)
#define USER_SECURE_DUMP8(...)
#define USER_SECURE_ASSERT(s,...)
#endif

typedef void (*FLASH_ENTRY)(void);
typedef void (*funcptr_void) (void) ;

static uint32_t scratch_buf[(sizeof(struct boot_struct_t) + 3) / 4];
static uint32_t vendor_key[(MAX_KEY_LEN + 3) / 4];


//static user_secure_boot_struct *user_secure_boot_p;
static bool user_secure_boot_valid = false;

static const struct boot_struct_t * flash_boot_struct;
//POSSIBLY_UNUSED static FLASH_ENTRY normal_flash_entry;
static union SECURITY_VALUE_T security_value;
static const struct code_sig_struct_t * flash_code_sig;
static const struct norflash_cfg_struct_t * norflash_cfg;
static const struct code_ver_struct_t * flash_code_ver;
static FLASH_ENTRY secure_flash_entry;

static int user_secure_boot_get_efuse_setting(void)
{
    int ret = 0;
    union SECURITY_VALUE_T security;

#ifdef PMU_SIMU_SECURITY_VAL
    security.reg = PMU_SIMU_SECURITY_VAL;
#else
    ret = pmu_get_security_value(&security);
    if (ret) {
        USER_SECURE_ASSERT(0,"%s error ret = %d line %d", __func__, ret, __LINE__);
        return ret;
    }
#endif
    security_value.reg = security.reg;

    return ret;
}

static void user_secure_boot_get_flash_jump_entry_info(uint32_t jump_entry)
{
    flash_boot_struct = (struct boot_struct_t *)jump_entry;
//    normal_flash_entry = (FLASH_ENTRY)((uint32_t)(&flash_boot_struct->hdr + 1) | 1);
    flash_code_sig = (struct code_sig_struct_t *)(flash_boot_struct + 1);
    norflash_cfg = (struct norflash_cfg_struct_t *)(flash_code_sig + 1);
    flash_code_ver = (struct code_ver_struct_t *)((uint32_t)(flash_code_sig + 1) + sizeof(struct norflash_cfg_struct_t));
    secure_flash_entry = (FLASH_ENTRY)((uint32_t)(flash_code_ver + 1) | 1);
}

static int user_secure_boot_struct_jump_entry_check(void)
{
    struct boot_hdr_t hdr;
    struct boot_struct_t *boot;
//    unsigned short ver;

    boot = (struct boot_struct_t *)flash_boot_struct;

    memcpy(&hdr, &boot->hdr, sizeof(hdr));

    if (hdr.magic != BOOT_MAGIC_NUMBER) {
        return -1;
    }
    if ((hdr.flag & BOOT_STRUCT_FLAG_SECURE_BOOT) == 0) {
        return -2;
    }
    if (flash_code_sig->code_size < MIN_SIGNED_CODE_SIZE) {
        return -3;
    }
    if (flash_code_sig->code_size < sizeof(*norflash_cfg) + MIN_SIGNED_CODE_SIZE) {
        return -4;
    }

    return 0;
}

static int user_secure_boot_get_flash_otp_key_base_addr(uint32_t * addr, uint32_t * lenth)
{
    uint32_t reg_base;
    uint32_t reg_size;
    uint32_t reg_offset;
    uint32_t boot_struct_len;
    uint32_t key_len;

    if (security_value.otp.no_key_check) {
#if (SECURE_BOOT_VER >= 3) && !defined(SECURE_BOOT_ED25519_DISABLE)
        if (security_value.otp.sig_type == SECURE_BOOT_SIG_ED25519) {
            key_len = ED25519_KEY_LEN;
        } else
#endif
        {
            key_len = RSA_KEY_LEN;
        }
        boot_struct_len = OFFSETOF(struct boot_struct_t, key) + key_len;
    } else {
        boot_struct_len = sizeof(struct boot_struct_t);
    }

    if (security_value.otp.reg_base == SEC_REG_BASE_0X1000) {
        reg_base = 0x1000;
    } else if (security_value.otp.reg_base == SEC_REG_BASE_0X0000) {
        reg_base = 0;
    } else if (security_value.otp.reg_base == SEC_REG_BASE_0X2000) {
        reg_base = 0x2000;
    } else {
        return 1;
    }
    reg_base += FLASH_NC_BASE;

    if (security_value.otp.reg_size == SEC_REG_SIZE_1024) {
        reg_size = 1024;
    } else if (security_value.otp.reg_size == SEC_REG_SIZE_512) {
        reg_size = 512;
    } else if (security_value.otp.reg_size == SEC_REG_SIZE_256) {
        reg_size = 256;
    } else if (security_value.otp.reg_size == SEC_REG_SIZE_4096) {
        reg_size = 4096;
    } else {
        return 2;
    }

    if (security_value.otp.reg_offset == SEC_REG_OFFSET_0X1000) {
        reg_offset = 0x1000;
    } else if (security_value.otp.reg_offset == SEC_REG_OFFSET_0X0100) {
        reg_offset = 0x0100;
    } else {
        return 3;
    }

    if (reg_size > reg_offset) {
        return 4;
    }

    *addr = reg_base + reg_offset;
    *lenth = boot_struct_len;

    return 0;
}

static int user_secure_boot_verify_signature(unsigned int type, const unsigned char *key, const unsigned char *sig, const unsigned char *data, unsigned int len)
{
    int ret;

    USER_SECURE_TRACE(0, "start verify max_key_len=%u data_len=%u", MAX_KEY_LEN, len);
    USER_SECURE_TRACE(0, "sig_type=%u sig_addr=0x%x verify_addr=0x%x", type, (uint32_t)sig, (uint32_t)data);

#ifdef USER_SECURE_BOOT_ROM_VERIFY

    USER_SECURE_TRACE(0, "verify_func=0x%x", (uint32_t)__export_fn_rom.verify_signature);
#if (SECURE_BOOT_VER == 1) || (SECURE_BOOT_VER == 2)
    ret = ((__VERIFY_SIGNATURE_V1)__export_fn_rom.verify_signature)((uint8_t *)&vendor_key[0], &flash_code_sig->sig[0], (const uint8_t *)(flash_code_sig + 1), flash_code_sig->code_size);
#else
    ret = __export_fn_rom.verify_signature(false, security_value.root.sig_type, (uint8_t *)&vendor_key[0], &flash_code_sig->sig[0], (const uint8_t *)(flash_code_sig + 1), flash_code_sig->code_size);
#endif

#else // !USER_SECURE_BOOT_ROM_VERIFY

    int sec_eng_en = true;

#ifdef NO_SEC_ENG
    sec_eng_en = false;
#endif

#if (SECURE_BOOT_VER >= 3) && !defined(SECURE_BOOT_ED25519_DISABLE)
    if (type == SECURE_BOOT_SIG_ED25519) {
        ret = ed25519_verify(sec_eng_en, sig, data, len, key);
    } else
#endif
    {
        ret = RSA_verify(sec_eng_en, (const RSAPublicKey *)key, sig, RSANUMBYTES, data, len);
    }
    ret = !ret;

#endif // !USER_SECURE_BOOT_ROM_VERIFY

    return ret;
}

static int user_secure_boot_jump_entry_check(void)
{
    USER_SECURE_TRACE(0,"%s enter mode : %d %d", __func__, security_value.root.security_en, security_value.root.mode);
    if ((security_value.root.security_en) &&
        (security_value.root.mode == SECURE_BOOT_MODE_OTP_KEY)) {
        uint32_t addr;
        uint32_t len;

        int ret;
        POSSIBLY_UNUSED uint32_t time[2];

        ret = user_secure_boot_get_flash_otp_key_base_addr(&addr, &len);
        if (ret != 0){
            USER_SECURE_ASSERT(0,"%s error ret = %d line %d", __func__, ret, __LINE__);
        }

        addr = 0; //suggestion : secure-boot using key locate in otp offset 0 is better
        if (len > sizeof(scratch_buf)) {
            len = sizeof(scratch_buf);
        }
        hal_norflash_security_register_read(SECURE_BOOT_CHAIN_FLASH_ID, addr, (uint8_t*)&scratch_buf[0], len);

        memcpy(&vendor_key[0], &((struct boot_struct_t *)scratch_buf)->key[0], MAX_KEY_LEN);

        time[0] = hal_sys_timer_get();

        ret = user_secure_boot_verify_signature(security_value.root.sig_type, (uint8_t *)&vendor_key[0], &flash_code_sig->sig[0], (const uint8_t *)(flash_code_sig + 1), flash_code_sig->code_size);

        time[1] = hal_sys_timer_get();

        if (ret) {
            USER_SECURE_ASSERT(0,"%s error ret = %d line %d", __func__, ret, __LINE__);
            return -1;
        }

        USER_SECURE_TRACE(1,"C-V: %u ms\r\n", TICKS_TO_MS(time[1] - time[0]));
    } else {
        return -1;
    }

    return 0;
}

void user_secure_boot_jump_to_next_entry(void)
{
    if (user_secure_boot_valid == false){
        return ;
    }

    // Disable all IRQs
    NVIC_DisableAllIRQs();

    // Jump
    secure_flash_entry();
}

int user_secure_boot_check(void)
{
    if (user_secure_boot_valid){
        return 0;
    }

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);

    int ret = 0;
    uint32_t jump_entry = USER_SECURE_BOOT_JUMP_ENTRY_ADDR;
    jump_entry += FLASH_NC_BASE;

    USER_SECURE_TRACE(0, "%s addr = 0x%02x 0x%02x ", __func__, USER_SECURE_BOOT_JUMP_ENTRY_ADDR, jump_entry);

    user_secure_boot_get_flash_jump_entry_info(jump_entry);

    if ((ret = user_secure_boot_struct_jump_entry_check()) != 0){
        USER_SECURE_TRACE(0, "security_boot_struct_jump_entry_check error: %d", ret);
        goto error;
    }

    if ((ret = user_secure_boot_get_efuse_setting()) != 0){
        USER_SECURE_TRACE(0, "security_get_efuse_setting error: %d", ret);
        goto error;
    }

    if ((ret = user_secure_boot_jump_entry_check()) != 0){
        USER_SECURE_TRACE(0, "security_boot_jump_entry_check error: %d", ret);
        goto error;
    }

    hal_trace_flush_buffer();

    user_secure_boot_valid = true;

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_24M);

    return 0;

error:
    USER_SECURE_TRACE(0,"%s secure boot check error", __func__);
    hal_trace_flush_buffer();
    pmu_shutdown();

    return -1;
}

void user_secure_boot_checker(void)
{
    USER_SECURE_ASSERT(user_secure_boot_valid, "user_secure !!!");
    if (!user_secure_boot_valid){
        pmu_shutdown();
    }
}

