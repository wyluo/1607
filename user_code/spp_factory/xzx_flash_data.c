#include <string.h>
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_norflash.h"
#include "norflash_api.h"
#include "crc_c.h"
#include "xzx_flash_data.h"

#define SECTOR_SIZE             4096
#define USER_DATA_MAGIC         0x44555A58      // "XZUD"
#define FACTORY_DATA_MAGIC      0x44465A58      // "XZFD"
#define DATA_VERSION            1

extern uint32_t __xzx_user_data_start[];
extern uint32_t __xzx_user_data_end[];
extern uint32_t __xzx_factory_data_start[];
extern uint32_t __xzx_factory_data_end[];

typedef struct {
    uint32_t magic;
    uint16_t version;
    uint16_t len;               // bytes after the head
    uint32_t crc;               // over these bytes
} data_head_t;

typedef struct {
    data_head_t head;
    uint8_t key_dut_enable;
    uint8_t reserved[51];       // 0xFF
} user_data_t;

// Keep the offsets: the units on the line keep this data over OTA. Every field is FF until written.
typedef struct {
    data_head_t head;
    uint8_t sn[XZX_SN_LEN];
    uint8_t color;              // TBD, not used yet
    uint8_t reserved[44];
    uint8_t license_key[256];   // TBD, not used yet
} factory_data_t;

static user_data_t s_user;
static factory_data_t s_factory;
static uint8_t s_sector[SECTOR_SIZE] __attribute__((aligned(4)));
static bool s_ready;

osMutexDef(xzx_flash_mutex);
static osMutexId s_mutex;

static uint32_t body_crc(const data_head_t *head, uint32_t size)
{
    return crc32_c(0, (const uint8_t *)(head + 1), size - sizeof(*head));
}

static void seal(data_head_t *head, uint32_t magic, uint32_t size)
{
    head->magic = magic;
    head->version = DATA_VERSION;
    head->len = size - sizeof(*head);
    head->crc = body_crc(head, size);
}

static bool load(void *dst, uint32_t addr, uint32_t magic, uint32_t size)
{
    data_head_t *head = (data_head_t *)dst;

    memcpy(dst, (const void *)addr, size);
    if (head->magic == magic && head->len == size - sizeof(*head) &&
        head->crc == body_crc(head, size)) {
        return true;
    }
    memset(dst, 0xFF, size);
    return false;
}

static bool register_section(enum NORFLASH_API_MODULE_ID_T id, uint32_t start, uint32_t end)
{
    enum HAL_FLASH_ID_T flash_id = norflash_api_get_dev_id_by_addr(start);
    uint32_t block = 0, sector = 0, page = 0;
    enum NORFLASH_API_RET_T ret;

    hal_norflash_get_size(flash_id, NULL, &block, &sector, &page);
    ret = norflash_api_register(id, flash_id, start, end - start, block, sector, page,
                                SECTOR_SIZE, NULL);
    TRACE(0, "[XZX] flash section 0x%x-0x%x ret=%d", start, end, ret);
    return ret == NORFLASH_API_OK;
}

// Rewrite one sector, then read it back
static bool store(enum NORFLASH_API_MODULE_ID_T id, uint32_t addr, const void *data, uint32_t size)
{
    enum NORFLASH_API_RET_T ret;
    uint32_t lock;

    memset(s_sector, 0xFF, sizeof(s_sector));
    memcpy(s_sector, data, size);

    lock = int_lock_global();
    ret = norflash_api_erase(id, addr, SECTOR_SIZE, false);
    if (ret == NORFLASH_API_OK) {
        ret = norflash_api_write(id, addr, s_sector, SECTOR_SIZE, false);
    }
    int_unlock_global(lock);

    if (ret != NORFLASH_API_OK || memcmp((const void *)addr, s_sector, SECTOR_SIZE) != 0) {
        TRACE(0, "[XZX] flash write 0x%x failed, ret=%d", addr, ret);
        return false;
    }
    return true;
}

// Main first, then backup: one good copy exists at any time
static bool store_user(void)
{
    uint32_t main_addr = (uint32_t)__xzx_user_data_start;
    bool ok;

    seal(&s_user.head, USER_DATA_MAGIC, sizeof(s_user));
    ok = store(NORFLASH_API_MODULE_ID_USER_0, main_addr, &s_user, sizeof(s_user));
    if (ok) {
        ok = store(NORFLASH_API_MODULE_ID_USER_0, main_addr + SECTOR_SIZE, &s_user, sizeof(s_user));
    }
    return ok;
}

void xzx_flash_data_init(void)
{
    uint32_t user = (uint32_t)__xzx_user_data_start;
    uint32_t factory = (uint32_t)__xzx_factory_data_start;
    user_data_t backup;
    bool main_ok, backup_ok, factory_ok;

    if (s_mutex) {
        return;
    }
    s_mutex = osMutexCreate(osMutex(xzx_flash_mutex));
    s_ready = register_section(NORFLASH_API_MODULE_ID_USER_0, user, (uint32_t)__xzx_user_data_end);
    s_ready &= register_section(NORFLASH_API_MODULE_ID_USER_1, factory, (uint32_t)__xzx_factory_data_end);

    main_ok = load(&s_user, user, USER_DATA_MAGIC, sizeof(s_user));
    backup_ok = load(&backup, user + SECTOR_SIZE, USER_DATA_MAGIC, sizeof(backup));
    if (!main_ok && backup_ok) {
        s_user = backup;
    }
    // Repair the copy a power loss left behind. Both invalid means never written: leave it erased.
    if (s_ready && (main_ok || backup_ok) &&
        (main_ok != backup_ok || memcmp(&s_user, &backup, sizeof(backup)) != 0)) {
        store_user();
    }

    factory_ok = load(&s_factory, factory, FACTORY_DATA_MAGIC, sizeof(s_factory));
    TRACE(0, "[XZX] user data main=%d backup=%d, factory data=%d", main_ok, backup_ok, factory_ok);
}

void xzx_factory_data_get_sn(uint8_t sn[XZX_SN_LEN])
{
    memcpy(sn, s_factory.sn, XZX_SN_LEN);
}

bool xzx_factory_data_set_sn(const uint8_t sn[XZX_SN_LEN])
{
    uint8_t old[XZX_SN_LEN];
    bool ok = true;

    if (!s_ready) {
        return false;
    }
    osMutexWait(s_mutex, osWaitForever);
    if (memcmp(s_factory.sn, sn, XZX_SN_LEN) != 0) {
        memcpy(old, s_factory.sn, XZX_SN_LEN);
        memcpy(s_factory.sn, sn, XZX_SN_LEN);
        seal(&s_factory.head, FACTORY_DATA_MAGIC, sizeof(s_factory));
        ok = store(NORFLASH_API_MODULE_ID_USER_1, (uint32_t)__xzx_factory_data_start,
                   &s_factory, sizeof(s_factory));
        if (!ok) {
            memcpy(s_factory.sn, old, XZX_SN_LEN);
        }
    }
    osMutexRelease(s_mutex);
    return ok;
}

bool xzx_user_data_get_key_dut_enable(void)
{
    return s_user.key_dut_enable == 1;
}

bool xzx_user_data_set_key_dut_enable(bool enable)
{
    uint8_t old = s_user.key_dut_enable;
    bool ok = true;

    if (!s_ready) {
        return false;
    }
    osMutexWait(s_mutex, osWaitForever);
    if (xzx_user_data_get_key_dut_enable() != enable) {
        s_user.key_dut_enable = enable;
        ok = store_user();
        if (!ok) {
            s_user.key_dut_enable = old;
        }
    }
    osMutexRelease(s_mutex);
    return ok;
}

bool xzx_user_data_reset(void)
{
    return xzx_user_data_set_key_dut_enable(false);
}
