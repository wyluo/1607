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
#ifndef _MTP_STORAGE_H
#define _MTP_STORAGE_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"
#include "stdint.h"
#include "usb_mtp.h"
#include "mtp_thread.h"
#include "mtp_msgque.h"
#include "mtp_semapore.h"
#include "mtp_log.h"
#include "mtp_mutex.h"
#include "mtp_list.h"
#include "mtp_fs_api.h"
#include "mtp_memory.h"

#define MTP_MAX_FILE_SIZE       0x40000000
#define MTP_PARENT_ROOT         0xFFFFFFFF
#define MTP_STORAGE_THREAD_SAFE
#define MTP_STORAGE_MAX_NUM     2

struct mtp_obj_format_t {
    char    *suffix;
    uint8_t  support;
    uint16_t format;
    uint8_t  index;
};

enum mtp_format_e {
    MTP_FORMAT_UNDEFINED = 0,
    MTP_FORMAT_ASSOCIATION = 1,
    MTP_FORMAT_TEXT,
    MTP_FORMAT_HTML,
    MTP_FORMAT_WAV,
    MTP_FORMAT_MP3,
    MTP_FORMAT_MPEG,
    MTP_FORMAT_JPEG,
    MTP_FORMAT_EXIF,
    MTP_FORMAT_EP,
    MTP_FORMAT_BMP,
    MTP_FORMAT_GIF,
    MTP_FORMAT_JFIF,
    MTP_FORMAT_PNG,
    MTP_FORMAT_TIFF,
    MTP_FORMAT_WMA,
    MTP_FORMAT_OGG,
    MTP_FORMAT_AAC,
    MTP_FORMAT_MP4,
    MTP_FORMAT_MP2,
    MTP_FORMAT_3GP,
    MTP_FORMAT_Audio_Video,
    MTP_FORMAT_WPL,
    MTP_FORMAT_M3U,
    MTP_FORMAT_PLS,
    MTP_FORMAT_XML,
    MTP_FORMAT_FLAC,
    MTP_FORMAT_MAX
};


struct mtp_obj_handle_list_ret_t {
    struct mtp_obj_handle_list_t *list_info;
    int32_t                count;
    struct mtp_db_entry_t         cmp_entry;
};

struct mtp_data_base_t {
    uint32_t storage;
    struct mtp_obj_handle_list_t list_info;
};

struct mtp_storage_conf_t {
    uint32_t m_storage_id;
    char     display_name[MTP_MAX_NAME_LEN + 1];
    uint32_t m_max_file_size;
    int8_t   used;
};

enum mtp_storage_id_e {
    MTP_STORAGE_ID1 = 1,
    MTP_STORAGE_ID2 = 2,
    MTP_STORAGE_ID_MAX
};

enum mtp_storage_ev_e {
    MTP_STORAGE_EV_INIT = 0,
    MTP_STORAGE_EV_WRITE,
    MTP_STORAGE_EV_READ
};

#define MAX_EPBULK_RDWR_SIZE   MAX_EPBULK_RECV_SIZE
#define MAX_EPBULK_RDWR_FACTOR 4

struct mtp_storage_cache_t {
    char *buff;
    uint32_t offset;
    uint32_t length;
    uint32_t rlen;

    char *wbuff[MAX_EPBULK_RDWR_FACTOR];
    uint32_t wbufflen[MAX_EPBULK_RDWR_FACTOR];
    uint32_t woffset[MAX_EPBULK_RDWR_FACTOR];
    uint8_t idle[MAX_EPBULK_RDWR_FACTOR];
    uint32_t woindex;
    uint32_t wiindex;
};

struct mtp_storager_entry_t {
    struct mtp_data_base_t    *m_db;
    struct mtp_storage_t      *m_storage;
    struct mtp_storage_conf_t *conf;

    void               *rfp;
    uint32_t            rhandle;
    uint32_t            rlen;
    uint32_t            rleftlen;

    void               *wfp;
    uint32_t            whandle;
    uint32_t            wlen;
    struct mtp_storage_cache_t cache;
    void               *wmutex;
    void               *wque;
    void               *wthread;
    struct mtp_db_entry_t     *wmdbentry;
    uint32_t            wcount;
    uint32_t            doio;
    void               *semapore;
    uint32_t            wait;

    uint32_t            cparhd;
    char                cparpath[MTP_MAX_PATH_LEN + 1];
};

struct mtp_mgr_t {
    void *wsem;
    void *wmutex;
    void *lmutex;
    void *wthread;
    void *wqueue;
    uint32_t counter;
    int32_t  init;
};

void usb_mtp_thread_dio_entry(void const *argument);

uint16_t mtp_format_get(uint8_t idx);
int32_t mtp_format_parse(char *display);
bool    mtp_dbentry_exist(struct mtp_data_base_t *mdb, char *srcdir, struct mtp_db_entry_t **pmdbentry);

int32_t mtp_dbentry_dir_read(struct mtp_data_base_t *mdb, char *srcdir, char *display, bool hidden);

int32_t mtp_storage_bind(char *fs_mount_name, uint32_t max_file_size);
int32_t mtp_storage_session_open(uint32_t storage);
int32_t mtp_storage_session_close(uint32_t storage);
int32_t mtp_storage_info(uint32_t storage, struct mtp_storage_t **mstorage);
int32_t mtp_storage_entry_get(uint32_t storage, struct mtp_storager_entry_t **mstorager);


int32_t mtp_obj_info_receive(struct mtp_obj_info_t *objinfo);
int32_t mtp_obj_info_read(uint32_t storage, uint32_t handle, struct mtp_obj_info_t *objinfo);
int32_t mtp_obj_move(uint32_t storage, uint32_t handle, uint32_t parent, uint16_t format);
int32_t mtp_obj_remove(uint32_t storage, uint32_t handle);
int32_t mtp_obj_content_write_end(uint32_t storage, uint32_t handle);
void    mtp_obj_show(uint32_t storage);
int32_t mtp_obj_rename(uint32_t storage, uint32_t handle, char *name);

void    mtp_obj_handles_destroy(struct mtp_obj_handle_list_t *listinfo);
int32_t mtp_obj_handles_num_get(uint32_t storage, uint32_t parent, uint16_t format);
int32_t mtp_obj_handles_get(uint32_t storage, uint32_t parent, uint16_t format,
                            struct mtp_obj_handle_list_t *listinfo);

int32_t mtp_obj_content_partial_read(uint32_t storage, uint32_t handle,
                                     uint32_t offset, char *buff, uint32_t length);
int32_t mtp_obj_content_partial_write(uint32_t storage, uint32_t handle,
                                      uint32_t offset, char *buff, uint32_t length);

int32_t mtp_obj_content_read_cancel(uint32_t storage, uint32_t handle);

int32_t mtp_obj_content_write_cancel(uint32_t storage, uint32_t handle);

int32_t mtp_callback_register(void);

int32_t mtp_obj_owner(uint32_t handle);
void   *mtp_storage_lmutx_ret();
void    mtp_storage_lmutx_set(void *mutex);
int32_t mtp_storage_id(int index);
int32_t mtp_storage_counter_inc();

#ifdef __cplusplus
}
#endif


#endif
