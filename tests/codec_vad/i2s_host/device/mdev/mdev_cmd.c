#include <string.h>
#include <stdlib.h>
#include "hal_trace.h"
#include "hal_timer.h"
#include "mem_device.h"
#include "host_transport.h"
#ifdef HOST_CMD
#include "host_cmd.h"
#endif

static bool mdev_cmd_inited = false;

#ifdef HOST_CMD
static void mem_device_help(void);
static int mem_device_cmd_handler(int argc, const char *argv[]);

static cmd_desc_t mdev_cmd_desc[] = {
    {"open",   " ",             MDEV_CMD_OPEN, "open device"},
    {"close",  " ",             MDEV_CMD_CLOSE, "close device"},
    {"burn_boot",   " ",        MDEV_CMD_BURN_BOOT, "download boot binary file into device"},
    {"burn_app",    " ",        MDEV_CMD_BURN_APP, "download app binary file into device"},
    {"boot_app",    " ",        MDEV_CMD_RUN_APP, "run app programme"},
    {"write",  "[addr] [val]",  MDEV_CMD_WRITE, "write one 32bit value to device memory"},
    {"read",   "[addr] [n]",    MDEV_CMD_READ, "read n 32bit value frome device memory"},
    {"info",    " ",            MDEV_CMD_LIST_CODE_INFO, "list code info"},
    {"list",    " ",            MDEV_CMD_LIST_BOOT_INFO, "list boot info"},
    {"test",    " ",            MDEV_CMD_RUN_TEST, "test cmd"},
    {"reboot",  "[n]",          MDEV_CMD_REBOOT, "reboot device [n] times"},
};

static host_cmd_t mdev_cmd = {
    .id = 0,
    .name = DEV_NAME,
    .desc = "mem device command",
    .cmd_handler = mem_device_cmd_handler,
    .ack_handler = NULL,
    .help = mem_device_help,
    .priv = NULL,
};

static int mem_device_cmd_handler(int argc, const char *argv[])
{
    const char *key = NULL;
    int cmd = 0;
    uint32_t addr = 0;
    uint32_t arg[4] = {0};
    uint32_t i;

    TRACE(1, "[%s]:", __func__);
    host_cmd_dump(argc, argv);

    if (argc > 0) {
        key = argv[0];
    }
    if (argc > 1) {
        addr = strtoul(argv[1], NULL, 0);
    }
    if (argc > 2) {
        arg[0] = strtoul(argv[2], NULL, 0);
    }
    if (argc > 3) {
        arg[1] = strtoul(argv[3], NULL, 0);
    }
    if (argc > 4) {
        arg[2] = strtoul(argv[4], NULL, 0);
    }
    if (key == NULL) {
        TRACE(1, "[%s]: null key" ,__func__);
        return -1;
    }
    TRACE(1, "key=%s, addr=%x", key, addr);
    for (i = 0; i < ARRAY_SIZE(mdev_cmd_desc); i++) {
        const char *ks = mdev_cmd_desc[i].key;
        if (!strcmp(key, ks)) {
            cmd = mdev_cmd_desc[i].id;
            break;
        }
    }
	mem_device_cntl(MEM_DEVICE_ID_0, cmd, addr, arg);
    return 0;
}

static void mem_device_help(void)
{
    uint32_t i;

    TRACE(1, " ");
    TRACE(1, "%s", mdev_cmd.desc);
    TRACE(1, "usage:");
    for(i = 0; i < ARRAY_SIZE(mdev_cmd_desc); i++) {
        TRACE(1, "%s %s %s - %s", DEV_NAME, mdev_cmd_desc[i].key, mdev_cmd_desc[i].state, mdev_cmd_desc[i].desc);
    }
    TRACE(1, " ");
}
#endif

void mdev_cmd_init(void)
{
    if (!mdev_cmd_inited) {
#ifdef HOST_CMD
        host_cmd_add(&mdev_cmd);
#endif
        mdev_cmd_inited = true;
    }
}
