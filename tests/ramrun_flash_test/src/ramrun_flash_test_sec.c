#if defined(FLASH_SECURITY_REGISTER_TEST)
#include "norflash_gd25q32c.h"
#include "hal_norflaship.h"
#include "norflash_drv.h"
#include "hal_norflash.h"
#include "string.h"

#include "hal_timer.h"
#include "hal_trace.h"
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif
#include "ramrun_flash_test.h"

static enum HAL_FLASH_ID_T cur_flash_id;

#ifdef FLASH_SECURITY_REGISTER
extern uint8_t w_buff[];
extern uint8_t r_buff[];

#ifdef FLASH1_CTRL_BASE
#define SEC_REG_FLASH_CTRL_ID_SHIFT         24
#define SEC_REG_FLASH_CTRL_ID_MASK          0xFF000000
#define FLASH_SEC_REG_ADDR_MASK             (~(SEC_REG_FLASH_CTRL_ID_MASK))

static bool flash_valid[HAL_FLASH_ID_NUM] = {false,};

static int _set_security_register_flash_ctrl_id(unsigned int addr)
{
#if (FLASH_BASE != FLASH1_BASE)
    uint32_t id;

    id = (addr & SEC_REG_FLASH_CTRL_ID_MASK) >> SEC_REG_FLASH_CTRL_ID_SHIFT;
    if (id < HAL_FLASH_ID_NUM) {
        cur_flash_id = id;
    } else {
        cur_flash_id = HAL_FLASH_ID_0;
    }
    if (!flash_valid[cur_flash_id]) {
        return 1;
    }
#endif
    return 0;
}
#endif

int _read_security_register(unsigned int addr, unsigned char *data, unsigned int len)
{
#ifdef FLASH1_CTRL_BASE
    int ret;

    ret = _set_security_register_flash_ctrl_id(addr);
    if (ret) {
        return ret;
    }
    addr &= FLASH_SEC_REG_ADDR_MASK;
#endif
    return hal_norflash_security_register_read(cur_flash_id, addr, data, len);
}

int _erase_security_register(unsigned int addr, unsigned int len) {
#ifdef FLASH1_CTRL_BASE
    int ret;

    ret = _set_security_register_flash_ctrl_id(addr);
    if (ret) {
        return ret;
    }
    addr &= FLASH_SEC_REG_ADDR_MASK;
#endif
    return hal_norflash_security_register_erase(cur_flash_id, addr, len);
}

int _get_security_register_lock_status(unsigned int addr, unsigned int len)
{
#ifdef FLASH1_CTRL_BASE
    int ret;

    ret = _set_security_register_flash_ctrl_id(addr);
    if (ret) {
        return ret;
    }
    addr &= FLASH_SEC_REG_ADDR_MASK;
#endif
    return hal_norflash_security_register_is_locked(cur_flash_id, addr, len);
}

int _lock_security_register(unsigned int addr, unsigned int len)
{
#ifdef FLASH1_CTRL_BASE
    int ret;

    ret = _set_security_register_flash_ctrl_id(addr);
    if (ret) {
        return ret;
    }
    addr &= FLASH_SEC_REG_ADDR_MASK;
#endif
    return hal_norflash_security_register_lock(cur_flash_id, addr, len);
}

int _burn_security_register(unsigned int addr, const unsigned char *data, unsigned int len)
{
#ifdef FLASH1_CTRL_BASE
    int ret;

    ret = _set_security_register_flash_ctrl_id(addr);
    if (ret) {
        return ret;
    }
    addr &= FLASH_SEC_REG_ADDR_MASK;
#endif
    return hal_norflash_security_register_write(cur_flash_id, addr, data, len);
}

int _verify_security_register_data(unsigned int addr, unsigned char *load_buf, const unsigned char *data, unsigned int len)
{
    int ret;
    const unsigned char *fptr;
    const unsigned char *mptr;
    unsigned char fval;
    unsigned char mval;
    int i;
    uint32_t sr_addr;

#ifdef FLASH1_CTRL_BASE
    ret = _set_security_register_flash_ctrl_id(addr);
    if (ret) {
        return ret;
    }
    addr &= FLASH_SEC_REG_ADDR_MASK;
#endif

    sr_addr = addr;
    ret = hal_norflash_security_register_read(cur_flash_id, sr_addr, load_buf, len);
    if (ret) {
        TRACE(1,"*** Failed to read sec reg: %d", ret);
        return 1;
    }

    fptr = load_buf;
    mptr = data;
    for (i = 0; i < len; i++) {
        fval = *fptr++;
        mval = *mptr++;
        if (fval != mval) {
            --fptr;
            --mptr;
            TRACE(0, "*** Verify sec reg data failed: 0x%02X @ %p != 0x%02X @ %p", fval, (void *)(addr + (fptr - load_buf)), mval, (void *)mptr);
            return fval - mval;
        }
    }

    return 0;
}

void set_flash_valid(enum HAL_FLASH_ID_T id)
{
    flash_valid[id] = true;
}
#endif
#define FLASH_SECURITY_SECTOR_SIZE    (1024)
#define FLASH_SECURITY_SIZE (3*FLASH_SECURITY_SECTOR_SIZE)
int _flash_test_sec(enum HAL_FLASH_ID_T id)
{
#ifdef FLASH_SECURITY_REGISTER
    uint32_t i;
    uint32_t addr;
    int ret;

    for(i = 0; i < FLASH_SECURITY_SIZE/FLASH_SECURITY_SECTOR_SIZE; i++)
    {
        addr = i*FLASH_SECURITY_SECTOR_SIZE;

        ret = _get_security_register_lock_status(addr, FLASH_SECURITY_SECTOR_SIZE);
        if(ret) {
            TRACE(1, "%s: (@0x%x,0x%x) is locked! ret = %d", __func__, addr, FLASH_SECURITY_SECTOR_SIZE, ret);
            goto _ERR;
        } else {
            TRACE(1, "%s: (@0x%x,0x%x) is unlocked ret = %d", __func__, addr, FLASH_SECURITY_SECTOR_SIZE, ret);

        }

        ret = _erase_security_register(addr, FLASH_SECURITY_SECTOR_SIZE);
        if(ret) {
            TRACE(1, "%s: _erase_security_register faile! ret = %d", __func__, ret);
            goto _ERR;
        }

        memset(w_buff, i+0xA, FLASH_SECURITY_SECTOR_SIZE);
        ret = _burn_security_register(addr, w_buff, FLASH_SECURITY_SECTOR_SIZE);
        if(ret) {
            TRACE(1, "%s: _burn_security_register faile! ret = %d", __func__, ret);
            goto _ERR;
        }

        ret = _verify_security_register_data(addr, r_buff, w_buff, FLASH_SECURITY_SECTOR_SIZE);
        if(ret) {
            TRACE(1, "%s: _verify_security_register_data faile! ret = %d", __func__, ret);
            goto _ERR;
        }
    }
    TRACE(1, "FLASH SECURITY TEST OK");
    TRACE_FLUSH();
    return 0;
_ERR:
    TRACE(1, "FLASH SECURITY TEST FAIL");
    TRACE_FLUSH();
    return 1;
#else
    TRACE(1, "UDDEFINE FLASH_SECURITY_REGISTER!!!");
    TRACE_FLUSH();
    return 2;
#endif
    return 0;
}

void flash_test_security(enum HAL_FLASH_ID_T id)
{
    int ret = 0;

    cur_flash_id = id;
    SET_TEST_CASE_BMP(id, TEST_CASE_SECURITY);
    TRACE(1, "FLASH TEST SECURITY");
    TRACE_FLUSH();

    ret = _flash_test_sec(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "FLASH TEST SECURITY PASS");
    TRACE_FLUSH();
    SET_TEST_CASE_PASS(id, TEST_CASE_SECURITY);
    return;
_ERR:
    TRACE(1, "FLASH TEST SECURITY NG");
    TRACE_FLUSH();
}

#endif

