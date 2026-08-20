/***************************************************************************
 * Copyright 2015-2024 BES.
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
 ***************************************************************************/
#include "plat_addr_map.h"
#include <stdio.h>
#include "usb_mass_storage.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "string.h"
#include "hal_trace.h"
#if defined(__NuttX__)
#include <nuttx/fs/ioctl.h>
#else
#include "fs/fs.h"
#endif

#define USB_DEVICE_ID 1

static int _device = USB_DEVICE_ID;
static unsigned int _blockCount = 0;
static unsigned int _blockSize = 0;


int fs_device_usb_open()
{
    int ret = SCSIInit(_device);
    if (ret) {
        return ret;
    }
    return MassStorage_ReadCapacity(_device, &_blockCount, &_blockSize);
}

int fs_device_usb_close()
{
    return 0;
}

int fs_device_usb_erase(unsigned int block, unsigned int block_count)
{
    return 0;
}

int fs_device_usb_write(unsigned int block, const void *buffer, unsigned int size, unsigned int block_count)
{
    return MassStorage_Write(_device, block, block_count, (uint8_t *)buffer, _blockSize);
}

int fs_device_usb_read(unsigned int block, void *buffer, unsigned int size, unsigned int block_count)
{
    return MassStorage_Read(_device, block, block_count, (uint8_t *)buffer, _blockSize);
}

int fs_device_usb_get_sector_count()
{
    return _blockCount;
}

int fs_device_usb_get_sector_size()
{
    return _blockSize;
}

int fs_device_usb_get_block_count()
{
    return _blockCount;
}

int fs_device_usb_get_block_size()
{
    return _blockSize;
}

int usb_mass_storage_open(struct inode *inode)
{
    int ret;
    ret = fs_device_usb_open();
    return ret;
}

ssize_t usb_mass_storage_write(struct inode *inode,
                        const unsigned char *buffer,
                        blkcnt_t start_sector, unsigned int nsectors)
{
    int ret;
    ret = fs_device_usb_write(start_sector, buffer, 0, nsectors);
    return (ret == 0) ? nsectors : -1;
}

ssize_t usb_mass_storage_read(struct inode *inode, FAR unsigned char *buffer,
                       blkcnt_t start_sector, unsigned int nsectors)
{
    int ret;
    ret = fs_device_usb_read(start_sector, buffer, 0, nsectors);
    return (ret == 0) ? nsectors : -1;
}

int usb_mass_storage_close(struct inode *inode)
{
    return 0;
}

int usb_mass_storage_ioctl(struct inode *inode, int cmd, unsigned long arg)
{
    switch (cmd) {
        case BIOC_FLUSH:
            return 0;
        default:
            break;
    }
    TRACE(0, "[%s:%d:ERROR] unknown cmd, cmd: %d", __FUNCTION__, __LINE__, cmd);
    return -1;
}

static int usb_mass_storage_geometry(struct inode *inode, struct geometry *geometry)
{
    geometry->geo_available     = true;
    geometry->geo_mediachanged  = false;
    geometry->geo_writeenabled  = true;
    geometry->geo_nsectors      = fs_device_usb_get_sector_count();
    geometry->geo_sectorsize    = fs_device_usb_get_sector_size();
    return 0;
}

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct block_operations g_usb_mass_bops = {
    usb_mass_storage_open,     /* open     */
    usb_mass_storage_close,    /* close    */
    usb_mass_storage_read,     /* read     */
    usb_mass_storage_write,    /* write    */
    usb_mass_storage_geometry, /* geometry */
    usb_mass_storage_ioctl     /* ioctl    */
};

/****************************************************************************
 * Name: bes_usbhost_mass_storage_slotinitialize
 *
 * Description:
 *   Initialize one slot for operation using the USB MASS STORAGE interface
 *
 * Input Parameters:
 *   minor - The USB MASS STORAGE minor device number.  The USB MASS STORAGE will be
 *     registered as /massstorageN where N is the minor number
 *   dev - And instance of an USB MASS STORAGE interface.  The USB MASS STORAGE hardware should
 *     be initialized and ready to use.
 *
 ****************************************************************************/
int bes_usbhost_mass_storage_slotinitialize(int minor)
{
    int ret = -ENOMEM;
    void *priv = NULL;
    char devname[32];

    if (minor < 0 || minor > 255) {
        TRACE(0, "[%s:%d:ERROR] param error, minor: %d", __FUNCTION__, __LINE__, minor);
        return -EINVAL;
    }

    snprintf(devname, sizeof(devname)-1, "/dev/massstorage%d", minor);
    ret = register_blockdriver(devname, &g_usb_mass_bops, 0, priv);
    if (ret < 0) {
        TRACE(0, "[%s:%d:ERROR] register_blockdriver error, ret: %d", __FUNCTION__, __LINE__, ret);
        return ret;
    }
    return 0;
}

