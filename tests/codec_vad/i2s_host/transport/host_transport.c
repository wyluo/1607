/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "hal_trace.h"
#ifdef HOST_TRANS_SPI
#include "host_trans_spi.h"
#endif
#ifdef HOST_TRANS_I2C
#include "host_trans_i2c.h"
#endif
#include "host_transport.h"

#ifdef HOST_CMD
#include "stdlib.h"
#include "string.h"
#include "host_cmd.h"
#endif

//#define HOST_TRANS_DEBUG

#define ASSERT_INVALID_TRANSPORT(trans) \
    {ASSERT(trans < HOST_TRANSPORT_QTY, "[%s]: Invalid transport %d", __func__, trans);}

static bool transport_status[HOST_TRANSPORT_QTY] = {false};
static uint8_t transport_user_map[HOST_TRANSPORT_QTY] = {0};
static host_trans_ops_t host_trans_ops[HOST_TRANSPORT_QTY];

#ifdef HOST_TRANS_SPI

#ifdef HOST_CMD
enum {
    SPI_CMD_WRITE_32BIT_VALUE,
    SPI_CMD_WRITE_16BIT_VALUE,
    SPI_CMD_WRITE_8BIT_VALUE,
    SPI_CMD_READ_32BIT_VALUE,
    SPI_CMD_READ_16BIT_VALUE,
    SPI_CMD_READ_8BIT_VALUE,
    SPI_CMD_WRITE_32BIT_ARRAY,
    SPI_CMD_READ_32BIT_ARRAY,
    SPI_CMD_RW32_TEST,

    SPI_CMD_QTY,
};

static cmd_desc_t spi_subcmd_desc[] = {
    {"w4",  "[address] [value] [n]",      SPI_CMD_WRITE_32BIT_VALUE, "write 32bit value"},
    {"w2",  "[address] [value] [n]",      SPI_CMD_WRITE_16BIT_VALUE, "write 16bit value"},
    {"w1",  "[address] [value] [n]",      SPI_CMD_WRITE_8BIT_VALUE,  "write 8bit value"},
    {"r4",  "[address] [n]",              SPI_CMD_READ_32BIT_VALUE,  "read 32bit value"},
    {"r2",  "[address] [n]",              SPI_CMD_READ_16BIT_VALUE,  "read 16bit value"},
    {"r1",  "[address] [n]",              SPI_CMD_READ_8BIT_VALUE,   "read 8bit value"},
    {"t1", " ",                           SPI_CMD_RW32_TEST,         "read/write test1"},
};

static void spi_cmd_help(void);
static int spi_cmd_handler(int argc, const char *argv[]);

static host_cmd_t spi_cmd = {
    .id = 0,
    .name = "spi",
    .desc = "spi command:",
    .cmd_handler = spi_cmd_handler,
    .ack_handler = NULL,
    .help = spi_cmd_help,
    .priv = NULL,
};

static void spi_cmd_help(void)
{
    uint32_t i;

    TRACE(1, " ");
    TRACE(1, "%s", spi_cmd.desc);
    TRACE(1, "usage:");
    for(i = 0; i < ARRAY_SIZE(spi_subcmd_desc); i++) {
        TRACE(1, "%s %s %s - %s", spi_cmd.name, spi_subcmd_desc[i].key, spi_subcmd_desc[i].state, spi_subcmd_desc[i].desc);
    }
    TRACE(1, " ");
}

static int spi_cmd_handler(int argc, const char *argv[])
{
    const char *key = NULL;
    uint32_t i;
    uint8_t cmd = SPI_CMD_QTY;
    uint32_t addr = 0;
    uint32_t val = 0;
    uint32_t len = 1;
    int ret = 0;

#ifdef HOST_TRANS_DEBUG
    host_cmd_dump(argc, argv);
#endif

    if (argc > 0) {
        key = argv[0];
    }
    if (key == NULL) {
        TRACE(1, "[%s]: null key", __func__);
        return -1;
    }
#ifdef HOST_TRANS_DEBUG
    TRACE(1, "spi key: %s", key);
#endif
    for (i = 0; i < ARRAY_SIZE(spi_subcmd_desc); i++) {
        const char *ks = spi_subcmd_desc[i].key;
        if (!strcmp(key, ks)) {
            cmd = spi_subcmd_desc[i].id;
            break;
        }
    }
    if (cmd >= SPI_CMD_QTY) {
        TRACE(1, "[%s]: invalid key: %s", __func__, key);
        return -2;
    }
    if ((cmd == SPI_CMD_WRITE_32BIT_VALUE)
        || (cmd == SPI_CMD_WRITE_16BIT_VALUE)
        || (cmd == SPI_CMD_WRITE_8BIT_VALUE)) {

        // argv[0]: w4/w2/w1
        // argv[1]: addr
        // argv[2]: val
        // argv[3]: n

        if (argc < 3) {
            TRACE(1, "[%s]: Bad cmd", __func__);
            return -3;
        }
        if (argc > 1) {
            addr = strtoul(argv[1], NULL, 0);
        }
        if (argc > 2) {
            val = strtoul(argv[2], NULL, 0);
        }
        if (argc > 3) {
            len = strtoul(argv[3], NULL, 0);
        }
    }
    else if ((cmd == SPI_CMD_READ_32BIT_VALUE)
        ||   (cmd == SPI_CMD_READ_16BIT_VALUE)
        ||   (cmd == SPI_CMD_READ_8BIT_VALUE)) {

        // argv[0]: r4/r2/r1
        // argv[1]: addr
        // argv[2]: n
        if (argc > 1) {
            addr = strtoul(argv[1], NULL, 0);
        }
        if (argc > 2) {
            len = strtoul(argv[2], NULL, 0);
        }
    }

#ifdef HOST_TRANS_DEBUG
    TRACE(1, "cmd=%d, addr=0x%x, val=0x%x, len=%d", cmd, addr, val, len);
#endif

    switch (cmd) {
    case SPI_CMD_WRITE_32BIT_VALUE:
        addr &= ~3;
        ret = mst_spi_write32(addr, val);
        if (!ret) {
            TRACE(1, "[W32]: [%08X]=%08X", addr, val);
        }
        break;
    case SPI_CMD_WRITE_16BIT_VALUE:
        addr &= ~1;
        ret = mst_spi_write16(addr, (uint16_t)val);
        if (!ret) {
            TRACE(1, "[W16]: [%08X]=%04X", addr, val);
        }
        break;
    case SPI_CMD_WRITE_8BIT_VALUE:
        ret = mst_spi_write8(addr, (uint8_t)val);
        if (!ret) {
            TRACE(1, "[W8]: [%08X]=%02X", addr, val);
        }
        break;
    case SPI_CMD_READ_32BIT_VALUE:
        addr &= ~3;
        for (i = 0; i < len; i++) {
            val = 0;
            ret = mst_spi_read32(addr, (uint32_t *)&val);
            if (!ret) {
                TRACE(1, "[R32]: [%08X]=%08X", addr, val);
            }
            addr += 4;
        }
        break;
    case SPI_CMD_READ_16BIT_VALUE:
        addr &= ~1;
        for (i = 0; i < len; i++) {
            val = 0;
            ret = mst_spi_read16(addr, (uint16_t *)&val);
            if (!ret) {
                TRACE(1, "[R16]: [%08X]=%04X", addr, val);
            }
            addr += 2;
        }
        break;
    case SPI_CMD_READ_8BIT_VALUE:
        for (i = 0; i < len; i++) {
            val = 0;
            ret = mst_spi_read8(addr, (uint8_t *)&val);
            if (!ret) {
                TRACE(1, "[R8]: [%08X]=%02X", addr, val);
            }
            addr++;
        }
        break;
    case SPI_CMD_RW32_TEST:
        ret = mst_spi_rw32_test();
        break;
    default:
        TRACE(0, "[%s]: invalid cmd %x", __func__, cmd);
        ret = -3;
        break;
    }
    if (ret) {
        TRACE(1, "[%s]: ret=%d", __func__, ret);
    }
    return ret;
}

#endif

static void host_transport_init_spi(host_trans_ops_t *ops)
{
    TRACE(1, "[%s]", __func__);

    mst_spi_init();

    ops->write32       = mst_spi_write32;
    ops->read32        = mst_spi_read32;
    ops->write8        = NULL;
    ops->read8         = NULL;
    ops->write32_array = mst_spi_write32_array;
    ops->read32_array  = mst_spi_read32_array;
    ops->set_speed     = mst_spi_setup_speed;
    ops->set_chip_addr = mst_spi_set_chip_addr;

#ifdef HOST_CMD
    host_cmd_add(&spi_cmd);
#endif
}

static void host_transport_deinit_spi(host_trans_ops_t *ops)
{
    mst_spi_deinit();
    if (ops) {
        memset((void *)ops, 0, sizeof(host_trans_ops_t));
    }
}
#endif

#ifdef HOST_TRANS_I2C
static void host_transport_init_i2c(host_trans_ops_t *ops)
{
    TRACE(1, "[%s]", __func__);

    mst_i2c_init();

    ops->write32       = mst_i2c_write32;
    ops->read32        = mst_i2c_read32;
    ops->write8        = mst_i2c_write8;
    ops->read8         = mst_i2c_read8;
    ops->write32_array = mst_i2c_write32_array;
    ops->read32_array  = mst_i2c_read32_array;
    ops->set_speed     = mst_i2c_setup_speed;
    ops->set_chip_addr = mst_i2c_set_chip_addr;

#ifdef HOST_CMD
//    host_cmd_add(&i2c_cmd);
#endif

}

static void host_transport_deinit_i2c(host_trans_ops_t *ops)
{
    if (ops) {
        memset((void *)ops, 0, sizeof(host_trans_ops_t));
    }
}

#endif

int host_transport_open(enum HOST_TRANSPORT_T transport, enum HOST_TRANSPORT_USER_T user)
{
    ASSERT_INVALID_TRANSPORT(transport);

    if (transport_user_map[transport] == 0) {
        host_trans_ops_t *ops = &host_trans_ops[transport];
        if (transport == HOST_TRANSPORT_SPI) {
#ifdef HOST_TRANS_SPI
            host_transport_init_spi(ops);
#else
            ASSERT(false, "[%s]: HOST_TRANS_SPI should be defined", __func__);
#endif
        }
        if (transport == HOST_TRANSPORT_I2C) {
#ifdef HOST_TRANS_I2C
            host_transport_init_i2c(ops);
#else
            ASSERT(false, "[%s]: HOST_TRANS_I2C should be defined", __func__);
#endif
        }
        transport_status[transport] = true;
    }
    transport_user_map[transport] |= (1<<user);
    TRACE(1, "[%s]: transport=%d, user=%d", __func__, transport, user);
    return 0;
}

int host_transport_close(enum HOST_TRANSPORT_T transport, enum HOST_TRANSPORT_USER_T user)
{
    ASSERT_INVALID_TRANSPORT(transport);

    transport_user_map[transport] &= ~(1<<user);

    if (transport_user_map[transport] == 0) {
        host_trans_ops_t *ops = &host_trans_ops[transport];
        if (transport == HOST_TRANSPORT_SPI) {
#ifdef HOST_TRANS_SPI
            host_transport_deinit_spi(ops);
#else
            ASSERT(false, "[%s]: HOST_TRANS_SPI should be defined", __func__);
#endif
        }
        if (transport == HOST_TRANSPORT_I2C) {
#ifdef HOST_TRANS_I2C
            host_transport_deinit_i2c(ops);
#else
            ASSERT(false, "[%s]: HOST_TRANS_I2C should be defined", __func__);
#endif
        }
        transport_status[transport] = false;
    }
    TRACE(1, "[%s]: transport=%d, user=%d", __func__, transport, user);
    return 0;
}

bool host_transport_is_opened(enum HOST_TRANSPORT_T transport)
{
    ASSERT_INVALID_TRANSPORT(transport);

    return transport_status[transport];
}

host_trans_ops_t *host_transport_get(enum HOST_TRANSPORT_T transport)
{
    ASSERT_INVALID_TRANSPORT(transport);

    if (!transport_status[transport]) {
        return NULL;
    }
    return &host_trans_ops[transport];
}

