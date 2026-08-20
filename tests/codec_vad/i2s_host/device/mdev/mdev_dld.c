#include <string.h>
#include <stdlib.h>
#include "hal_trace.h"
#include "hal_timer.h"
#include "mem_device.h"
#include "host_transport.h"
#ifdef HOST_CMD
#include "host_cmd.h"
#endif
#include "crc32.h"
#include "crc_c.h"
#include "mem_test_app.h"

//#define MDEV_APP_NOT_BOOT

#define MDEV_TRANSPORT_USER HOST_TRANSPORT_USER_0
#define MDEV_TRANSPORT_TYPE HOST_TRANSPORT_SPI

#define MDEV_BOOT_CMD_ADDR   MEM_BOOT_CMD_ADDR
#define MDEV_BOOT_READY      MEM_BOOT_CMD_DUMMY
#define MDEV_BOOT_CRC_CHECK  MEM_BOOT_CRC_CHECK

#define LITTLE_APP_ENTRY_ADDR       0x04042818

#define MDEV_BOOT_CODE_VMA          0x040441A8
#define MDEV_BOOT_CODE_MAX_SIZE     0x2000
#define MDEV_APP_CODE_VMA           (MDEV_BOOT_CODE_VMA + MDEV_BOOT_CODE_MAX_SIZE)

extern char __bes_code_boot_start[];
extern char __bes_code_boot_end[];
extern char __bes_code_app_start[];
extern char __bes_code_app_end[];

struct MDEV_CODE_INFO_T {
    uint32_t code_loc_start_addr;
    uint32_t code_loc_end_addr;
    uint32_t code_size;
    uint32_t code_crc;
    uint32_t code_run_addr;
    uint32_t cpu_pc_loc;
};

enum MDEV_STATUS_T {
    MDEV_STATUS_NULL       = 0,
    MDEV_STATUS_OPEN_CLOSE = (1<<0),
    MDEV_STATUS_BURN_BOOT  = (1<<1),
    MDEV_STATUS_BURN_APP   = (1<<2),
    MDEV_STATUS_BOOT_APP   = (1<<3),

};

static struct MDEV_CODE_INFO_T boot_code_info;
static struct MDEV_CODE_INFO_T app_code_info;

struct MDEV_BOOT_INFO_T boot_info;

static mem_device_t mem_dev_list[MEM_DEVICE_QTY];
static mem_device_t *mem_dev = NULL;

static uint32_t mdev_status = 0;

static uint32_t g_statis_time;
#define MDEV_STATIS_START() {g_statis_time = hal_fast_sys_timer_get();}
#define MDEV_STATIS_END()   {TRACE(1, "[cost time]: %d us", FAST_TICKS_TO_US(hal_fast_sys_timer_get() - g_statis_time));}

int mdev_burn_boot_bin(void);
int mdev_burn_app_bin(void);
int mdev_boot_app_bin(void);

void mdev_delay_ms(uint32_t ms)
{
    hal_sys_timer_delay(MS_TO_TICKS(ms));
}

static void mdev_code_info_dump(const char *title, struct MDEV_CODE_INFO_T *info)
{
    TRACE(1, "-------- %s --------", title);
    TRACE(1, "code_loc_start_addr: %08X", info->code_loc_start_addr);
    TRACE(1, "code_loc_end_addr  : %08X", info->code_loc_end_addr);
    TRACE(1, "code_size          : %08X", info->code_size);
    TRACE(1, "code_crc           : %08X", info->code_crc);
    TRACE(1, "code_run_addr      : %08X", info->code_run_addr);
    TRACE(1, "cpu_pc_loc         : %08X", info->cpu_pc_loc);
    TRACE(1, "----------------");
}

static int mdev_code_info_init(void)
{
    struct MDEV_CODE_INFO_T *info;

    info = &boot_code_info;
    info->code_loc_start_addr = (uint32_t)__bes_code_boot_start;
    info->code_loc_end_addr   = (uint32_t)__bes_code_boot_end;
    info->code_size           = info->code_loc_end_addr - info->code_loc_start_addr;
    info->code_crc            = crc32_c(0, (const unsigned char *)info->code_loc_start_addr, info->code_size);
    info->cpu_pc_loc          = *(uint32_t *)(info->code_loc_start_addr + info->code_size - 4);
    info->code_run_addr       = MDEV_BOOT_CODE_VMA;
    mdev_code_info_dump("BOOT CODE INFO", info);

    info = &app_code_info;
    info->code_loc_start_addr = (uint32_t)__bes_code_app_start;
    info->code_loc_end_addr   = (uint32_t)__bes_code_app_end;
    info->code_size           = info->code_loc_end_addr - info->code_loc_start_addr;
    info->code_crc            = crc32_c(0, (const unsigned char *)info->code_loc_start_addr, info->code_size);
    info->cpu_pc_loc          = *(uint32_t *)(info->code_loc_start_addr + info->code_size - 4);
    info->code_run_addr       = MDEV_APP_CODE_VMA;
    mdev_code_info_dump("APP CODE INFO", info);

    return 0;
}

int mdev_trans_write(uint32_t addr, uint32_t val)
{
    int ret = 0;

    if (mem_dev->trans_ops) {
        ret = mem_dev->trans_ops->write32(addr, val);
    }
    return ret;
}

int mdev_trans_read(uint32_t addr, uint32_t *val)
{
    int ret = 0;

    if (mem_dev->trans_ops) {
        ret = mem_dev->trans_ops->read32(addr, val);
    }
    return ret;
}

int mdev_trans_write_array(uint32_t addr, const uint8_t *buf, uint32_t size)
{
    int ret = 0;

    if (mem_dev->trans_ops) {
        size = (size + 3) / 4;
        ret = mem_dev->trans_ops->write32_array(addr, (const uint32_t *)buf, size);
    }
    return ret;
}

int mdev_recv_boot_info(struct MDEV_BOOT_INFO_T *info)
{
    uint32_t addr = MDEV_BOOT_CMD_ADDR;

    mdev_trans_read(addr+0x04, &info->addr);
    mdev_trans_read(addr+0x08, &info->arg[0]);
    mdev_trans_read(addr+0x0C, &info->arg[1]);
    mdev_trans_read(addr+0x10, &info->arg[2]);
    mdev_trans_read(addr+0x14, &info->arg[3]);
    mdev_trans_read(addr+0x00, &info->cmd);

    return 0;
}

int mdev_trans_boot_info(struct MDEV_BOOT_INFO_T *info)
{
    uint32_t addr = MDEV_BOOT_CMD_ADDR;

    mdev_trans_write(addr+0x04, info->addr);
    mdev_trans_write(addr+0x08, info->arg[0]);
    mdev_trans_write(addr+0x0C, info->arg[1]);
    mdev_trans_write(addr+0x10, info->arg[2]);
    mdev_trans_write(addr+0x14, info->arg[3]);
    mdev_trans_write(addr+0x00, info->cmd);
    return 0;
}

bool mdev_boot_crc_check(uint32_t crc)
{
    uint32_t rmt_crc = 0;
    uint32_t addr = MDEV_BOOT_CMD_ADDR + 0x14;
    volatile int tm = 500;
    bool success = false;
    int crc_check = MDEV_BOOT_CRC_CHECK;

    if (!crc_check) {
        TRACE(1, "[BOOT NO CRC CHECK]");
        return true;
    }
    do {
        mdev_delay_ms(5);
        mdev_trans_read(addr, &rmt_crc);
        if (crc == rmt_crc) {
            success = true;
            TRACE(1, "[CRC CHECK OKAY]");
            break;
        }
        tm--;
        if (tm <= 0) {
            TRACE(1, "[CRC CHECK TIMEOUT], rmt_crc=%x", rmt_crc);
            break;
        }
    } while (1);

    return success;
}

int mdev_boot_remote_app(uint32_t cmd, uint32_t addr, uint32_t arg[])
{
    int ret = 0;

    TRACE(1, "[%s]: addr=%x, arg=[%x/%x/%x/%x]", __func__, addr, arg[0], arg[1], arg[2], arg[3]);

    boot_info.cmd  = cmd;
    boot_info.addr = addr;
    boot_info.arg[0] = arg[0];
    boot_info.arg[1] = arg[1];
    boot_info.arg[2] = arg[2];
    boot_info.arg[3] = arg[3];
    ret = mdev_trans_boot_info(&boot_info);
    return ret;
}

int mdev_boot_remote_app_by_addr(uint32_t addr, uint32_t arg[])
{
    return mdev_boot_remote_app(MDEV_RUN_ADDR, addr, arg);
}

int mdev_boot_remote_app_by_test_addr(uint32_t addr, uint32_t arg[])
{
    return mdev_boot_remote_app(MDEV_RUN_TEST, addr, arg);
}

int mdev_boot_remote_app_by_code_info(struct MDEV_CODE_INFO_T *info)
{
    uint32_t arg[4];
    uint32_t addr;
    bool success;

    addr = info->cpu_pc_loc;
    arg[0] = info->code_run_addr;
    arg[1] = info->code_size;
    arg[2] = info->code_crc;
    arg[3] = 0;
    mdev_boot_remote_app(MDEV_RUN_BOOT, addr, arg);
    success = mdev_boot_crc_check(info->code_crc);
    return (success == true) ? 0 : -1;
}

int mdev_burn_remote_app(void)
{
    int ret = 0;

    uint32_t code_start = app_code_info.code_loc_start_addr;
    uint32_t code_size  = app_code_info.code_size;
    uint32_t code_crc   = app_code_info.code_crc;
    uint32_t addr       = app_code_info.code_run_addr;

    TRACE(1, "[%s]: code_start=%x, code_size=%d, code_crc=%x, addr=%x", __func__,
        code_start, code_size, code_crc, addr);

#if 0
    uint32_t wsize = (code_size + 3) / 4;
    uint32_t *pd = (uint32_t *)code_start;
    uint32_t i;

    for (i = 0; i < wsize; i++) {
        mdev_trans_write(addr, pd[i]);
        addr += 4;
    }
#else
    ret = mdev_trans_write_array(addr, (const uint8_t *)code_start, code_size);
#endif
    return ret;
}

int mdev_list_boot_info(void)
{
    struct MDEV_BOOT_INFO_T info;
    int ret = 0;

    ret = mdev_recv_boot_info(&info);
    TRACE(1, "[BOOT_INFO]: cmd=%x, addr=%x, arg=%x/%x/%x/%x",
        info.cmd, info.addr, info.arg[0], info.arg[1], info.arg[2], info.arg[3]);
    return ret;
}

int mdev_wait_remote_if_ready(void)
{
    uint32_t addr = MDEV_BOOT_CMD_ADDR;
    uint32_t cmd = 0;
    volatile int timeout = 100;
    int ret = 0;

    do {
        mdev_delay_ms(5);
        timeout--;
        if (timeout <= 0) {
            ret = -1;
            TRACE(1, "[%s]: timeout, ret=%d", __func__, ret);
            break;
        }
        mdev_trans_read(addr+0x00, &cmd);
        if (cmd == MDEV_BOOT_READY) {
            TRACE(1, "interface ready");
            break;
        }
    } while (1);
    return ret;
}

void mdev_list_code_info(void)
{
    mdev_code_info_dump("BOOT CODE INFO", &boot_code_info);
    mdev_code_info_dump("APP CODE INFO", &app_code_info);
}

int mem_device_cntl(enum MEM_DEVICE_ID_T id, int cmd, uint32_t addr, uint32_t *arg)
{
    int ret = 0;
    uint32_t val = 0;
    uint32_t n = 0;
    uint32_t i;

    switch (cmd) {
    case MDEV_CMD_OPEN:
        ret = mem_device_open(MEM_DEVICE_ID_0);
        break;
    case MDEV_CMD_CLOSE:
        ret = mem_device_close(MEM_DEVICE_ID_0);
        break;
    case MDEV_CMD_WRITE:
        val = arg[0];
        mdev_trans_write(addr, val);
        TRACE(1, "[MDEV WR]: [%08X] = %08X", addr, val);
        break;
    case MDEV_CMD_READ:
        n = arg[0] > 0 ? arg[0] : 1;
        for (i = 0; i < n; i++) {
            val = 0;
            mdev_trans_read(addr, &val);
            TRACE(1, "[MDEV RD]: [%08X] = %08X", addr, val);
            addr += 4;
        }
        break;
    case MDEV_CMD_BURN_BOOT:
        ret = mdev_burn_boot_bin();
        break;
    case MDEV_CMD_BURN_APP:
        ret = mdev_burn_app_bin();
        break;
    case MDEV_CMD_RUN_APP:
        ret = mdev_boot_app_bin();
        break;
    case MDEV_CMD_RUN_ADDR:
        mdev_boot_remote_app_by_addr(addr, arg);
        break;
    case MDEV_CMD_RUN_TEST:
        addr = LITTLE_APP_ENTRY_ADDR;
        mdev_boot_remote_app_by_test_addr(addr, arg);
        break;
    case MDEV_CMD_LIST_BOOT_INFO:
        mdev_list_boot_info();
        break;
    case MDEV_CMD_LIST_CODE_INFO:
        mdev_list_code_info();
        break;
    case MDEV_CMD_REBOOT:
        n = addr > 0 ? addr : 1;
        mem_device_reboot(MEM_DEVICE_ID_0, n);
        break;
    default:
        break;
    }
    return ret;
}

int mdev_download_firmware(int argc, const char *argv[]);

void mdev_cmd_init(void);

int mem_device_open(enum MEM_DEVICE_ID_T id)
{
    TRACE(1, "[%s]:", __func__);

    if (!(mdev_status & MDEV_STATUS_OPEN_CLOSE)) {
        mem_dev_list[id].name = DEV_NAME;
        mem_dev_list[id].id = id;

        host_transport_open(MDEV_TRANSPORT_TYPE, MDEV_TRANSPORT_USER);
        mem_dev_list[id].trans_ops = host_transport_get(MDEV_TRANSPORT_TYPE);
        mem_dev_list[id].trans_type = MDEV_TRANSPORT_TYPE;

        mem_dev = &mem_dev_list[id];

        mdev_code_info_init();

        mdev_cmd_init();

        mdev_status |= MDEV_STATUS_OPEN_CLOSE;
    }
    return 0;
}

int mem_device_close(enum MEM_DEVICE_ID_T id)
{
    if (mdev_status & MDEV_STATUS_OPEN_CLOSE) {
        host_transport_close(MDEV_TRANSPORT_TYPE, MDEV_TRANSPORT_USER);
        mdev_status = 0;
    }
    return 0;
}

mem_device_t *mem_device_get(enum MEM_DEVICE_ID_T id)
{
    TRACE(1, "[%s]:", __func__);
    if (!(mdev_status & MDEV_STATUS_OPEN_CLOSE)) {
        return NULL;
    }
    return &mem_dev_list[id];
}

int mdev_burn_boot_bin(void)
{
    int ret = 0;

    if ((mdev_status & MDEV_STATUS_OPEN_CLOSE) != MDEV_STATUS_OPEN_CLOSE) {
        return -1;
    }
    if ((mdev_status & MDEV_STATUS_BURN_BOOT) != MDEV_STATUS_BURN_BOOT) {

        MDEV_STATIS_START();
        ret = mdev_download_firmware(0,NULL);
        if (!ret) {
            mdev_status |= MDEV_STATUS_BURN_BOOT;
        }
        MDEV_STATIS_END();
        TRACE(1, "[MDEV]: BOOT DEVICE OKAY !!!");
    }
    return ret;
}

int mdev_burn_app_bin(void)
{
    int ret = 0;
    uint32_t mask = MDEV_STATUS_OPEN_CLOSE | MDEV_STATUS_BURN_BOOT;

    if ((mdev_status & mask) != mask) {
        TRACE(1, "[%s]: Error status %x", __func__, mdev_status);
        return -1;
    }
    if ((mdev_status & MDEV_STATUS_BURN_APP) != MDEV_STATUS_BURN_APP) {
        MDEV_STATIS_START();
        ret = mdev_wait_remote_if_ready();
        if (ret) {
            TRACE(1, "[%s]: interface error, ret=%d", __func__, ret);
            return ret;
        }
        MDEV_STATIS_END();
        TRACE(1, "[MDEV]: INTERFACE READY !!!");

        MDEV_STATIS_START();
        ret = mdev_burn_remote_app();
        if (ret) {
            TRACE(1, "[%s]: burn app failed, ret=%d", __func__, ret);
            return ret;
        }
        MDEV_STATIS_END();
        mdev_status |= MDEV_STATUS_BURN_APP;
        TRACE(1, "[MDEV]: BURN APP CODE OKAY !!!");
    }
    return ret;
}

int mdev_boot_app_bin(void)
{
    int ret = 0;
    uint32_t mask = MDEV_STATUS_OPEN_CLOSE | MDEV_STATUS_BURN_BOOT | MDEV_STATUS_BURN_APP;

    if ((mdev_status & mask) != mask) {
        TRACE(1, "[%s]: Error status %x", __func__, mdev_status);
        return -1;
    }
    if ((mdev_status & MDEV_STATUS_BOOT_APP) != MDEV_STATUS_BOOT_APP) {
        MDEV_STATIS_START();
        ret = mdev_boot_remote_app_by_code_info(&app_code_info);
        if (ret) {
            TRACE(1, "[%s]: boot app failed, ret=%d", __func__, ret);
            return ret;
        }
        MDEV_STATIS_END();
        mdev_status |= MDEV_STATUS_BOOT_APP;
        TRACE(1, "[MDEV]: BOOT APP OKAY !!!");
    }
    return ret;
}

int mem_device_reboot(enum MEM_DEVICE_ID_T id, uint32_t times)
{
    int ret = 0;
    uint32_t i;

    for (i = 1; i <= times; i++) {
        TRACE(1, "========> MDEV REBOOT START: [%d/%d]", i, times);
        if (mdev_status & MDEV_STATUS_OPEN_CLOSE) {
            mem_device_close(id);
        }
        ret = mem_device_open(id);
        if (ret) {
            TRACE(1, "[%s]: open device failed %d", __func__, ret);
            break;
        }
        mem_device_boot(id);
        if (ret) {
            TRACE(1, "[%s]: boot device failed %d", __func__, ret);
            break;
        }
        TRACE(1, "========> MDEV REBOOT SUCCESS: [%d/%d]", i, times);
    }
    return ret;
}

int mem_device_boot(enum MEM_DEVICE_ID_T id)
{
    int ret = 0;
    uint32_t time = 0;

    ASSERT(mem_dev != NULL, "[%s]: null ptr", __func__);
    TRACE(1, "%s: device name:%s", __func__, mem_dev->name);

    if ((uint32_t)mem_dev != (uint32_t)&mem_dev_list[id]) {
        TRACE(1, "[%s]: Invalid id %d", __func__, id);
        return -1;
    }

    time = hal_fast_sys_timer_get();

    ret = mdev_burn_boot_bin();
    if (ret) {
        goto _end;
    }

#ifndef MDEV_APP_NOT_BOOT
    ret = mdev_burn_app_bin();
    if (ret) {
        goto _end;
    }

    ret = mdev_boot_app_bin();
    if (ret) {
        goto _end;
    }
#endif

_end:
    TRACE(1, "[MDEV]: ====> TOTAL BOOT TIME: %d ms", FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - time));
    return ret;
}

