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
#include "stdio.h"
#include "string.h"
#include "mtp_storage.h"
#include "atomic.h"

static struct mtp_mgr_t g_mtp_mgr;

void *mtp_storage_lmutx_ret()
{
    return g_mtp_mgr.lmutex;
}

void mtp_storage_lmutx_set(void *mutex)
{
    g_mtp_mgr.lmutex = mutex;
}

static struct mtp_storager_entry_t g_mtp_storage_entry[MTP_STORAGE_MAX_NUM] = {0};

static struct mtp_storage_conf_t g_mtp_storage_conf[MTP_STORAGE_MAX_NUM] = {
    [0] = {
        .m_storage_id = MTP_STORAGE_ID1,
        .display_name = {'\0'},
        .m_max_file_size = 1024 * 1024 * 1024,
        .used = 0,
    },
    [1] = {
        .m_storage_id = MTP_STORAGE_ID2,
        .display_name = {'\0'},
        .m_max_file_size = 1024 * 1024 * 1024,
        .used = 0,
    },
};

static const struct mtp_obj_format_t g_mtp_format_table[MTP_FORMAT_MAX] = {
    {".", 1, 0x3000, MTP_FORMAT_UNDEFINED  },
    {".", 1, 0x3001, MTP_FORMAT_ASSOCIATION},
    {".txt", 1, 0x3004, MTP_FORMAT_TEXT       },
    {".html", 1, 0x3005, MTP_FORMAT_HTML       },
    {".wav", 1, 0x3008, MTP_FORMAT_WAV        },
    {".mp3", 1, 0x3009, MTP_FORMAT_MP3        },
    {".mpeg", 1, 0x300B, MTP_FORMAT_MPEG       },
    {".jpeg", 1, 0x3801, MTP_FORMAT_JPEG       },
    {".exif", 0, 0, MTP_FORMAT_EXIF       },
    {".ep", 1, 0x3802, MTP_FORMAT_EP         },
    {".bmp", 1, 0x3804, MTP_FORMAT_BMP        },
    {".gif", 1, 0x3807, MTP_FORMAT_GIF        },
    {".jfif", 1, 0x3808, MTP_FORMAT_JFIF       },
    {".png", 1, 0x380B, MTP_FORMAT_PNG        },
    {".tiff", 1, 0x380D, MTP_FORMAT_TIFF       },
    {".wma", 1, 0xB901, MTP_FORMAT_WMA        },
    {".ogg", 1, 0xB902, MTP_FORMAT_OGG        },
    {".aac", 1, 0xB903, MTP_FORMAT_AAC        },
    {".mp4", 1, 0xB982, MTP_FORMAT_MP4        },
    {".mp2", 1, 0xB983, MTP_FORMAT_MP2        },
    {".3gp", 1, 0xB984, MTP_FORMAT_3GP        },
    {".av", 1, 0xBA05, MTP_FORMAT_Audio_Video},
    {".wpl", 1, 0xBA10, MTP_FORMAT_WPL        },
    {".mp3", 1, 0xBA11, MTP_FORMAT_M3U        },
    {".pls", 1, 0xBA14, MTP_FORMAT_PLS        },
    {".xml", 1, 0xBA82, MTP_FORMAT_XML        },
    {".flac", 1, 0xB906, MTP_FORMAT_FLAC       }
};

uint16_t mtp_format_get(uint8_t idx)
{
    if (idx >= MTP_FORMAT_MAX)
        return g_mtp_format_table[MTP_FORMAT_UNDEFINED].format;
    return g_mtp_format_table[idx].format;
}

int32_t mtp_format_parse(char *display)
{
    if (display == NULL || display[0] == '\0')
        return g_mtp_format_table[MTP_FORMAT_UNDEFINED].format;

    const char dstch = '.';
    char *ret;
    ret = strrchr(display, dstch);
    if (ret == NULL)
        return g_mtp_format_table[MTP_FORMAT_UNDEFINED].format;

    int32_t i = 0;
    char suffix[MTP_MAX_NAME_LEN] = {'\0'};
    snprintf(suffix, sizeof(suffix) - 1, "%s", ret);
    for (i = 0; i < strlen(ret); i++) {
        if (suffix[i] >= 'A' && suffix[i] <= 'Z')
            suffix[i] = suffix[i] + ('a' - 'A');
    }

    for (i = 0; i < MTP_FORMAT_MAX; i++) {
        if (strcmp(g_mtp_format_table[i].suffix, suffix) == 0)
            return g_mtp_format_table[i].format;
    }

    return g_mtp_format_table[MTP_FORMAT_UNDEFINED].format;
}

int32_t mtp_storage_max_capacity_get(struct mtp_storage_t *mstorage)
{
    if (mstorage == NULL) {
        MTP_TR_ERROR(0, "%s: param null error.", __FUNCTION__);
        return -1;
    }

    if (mstorage->m_max_capacity != 0) {
        return 0;
    }

    int32_t ret;
    uint64_t freeSpace;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};
    snprintf(path, MTP_MAX_PATH_LEN, "/%s", mstorage->m_description);
    ret = mtp_fs_statfs(path, &mstorage->m_max_capacity, &freeSpace);
    return ret;
}

int32_t mtp_storage_free_capacity_get(struct mtp_storage_t *mstorage)
{
    if (mstorage == NULL) {
        MTP_TR_ERROR(0, "%s: param null error.", __FUNCTION__);
        return -1;
    }

    int32_t ret;
    uint64_t freeSpace;
    uint64_t maxSpace;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};
    snprintf(path, MTP_MAX_PATH_LEN, "/%s", mstorage->m_description);
    ret = mtp_fs_statfs(path, &maxSpace, &freeSpace);
    if (ret == -1) {
        MTP_TR_ERROR(0, "%s: statfs error. path:%s", __FUNCTION__, path);
        return ret;
    }

    if (freeSpace > mstorage->m_reserve_space)
        mstorage->m_free_space = freeSpace - mstorage->m_reserve_space;
    else
        mstorage->m_free_space = 0;

    return 0;
}

int32_t mtp_storage_destroy(struct mtp_storager_entry_t *mstorager)
{
    if (mstorager->m_storage == NULL) {
        return 0;
    }
    MTP_STORAGE_FREE(mstorager->m_storage);
    mstorager->m_storage = NULL;
    MTP_STORAGE_FREE(mstorager->cache.buff);
    mstorager->cache.buff = NULL;
    for (int i = 0; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        MTP_STORAGE_FREE(mstorager->cache.wbuff[i]);
        mstorager->cache.wbuff[i] = NULL;
        mstorager->cache.idle[i] = 1;
        mstorager->cache.wiindex = 0;
        mstorager->cache.woindex = 0;
    }
    return 0;
}

int32_t mtp_storage_conf_set(struct mtp_storage_t *mstorage, struct mtp_storage_conf_t *conf)
{
    mstorage->m_storage_id = conf->m_storage_id;
    mstorage->m_max_file_size = conf->m_max_file_size;
    strcpy(mstorage->m_description, conf->display_name);
    return 0;
}

int32_t mtp_storage_init(struct mtp_storage_t *mstorage)
{
    int32_t ret;
    ret = mtp_storage_free_capacity_get(mstorage);
    if (ret == -1) {
        MTP_TR_ERROR(0, "%s: get freeSpace error, storage:%d", __FUNCTION__, mstorage->m_storage_id);
        return -1;
    }
    ret = mtp_storage_max_capacity_get(mstorage);
    if (ret == -1) {
        MTP_TR_ERROR(0, "%s: get maxSpace error, storage: %d", __FUNCTION__, mstorage->m_storage_id);
        return -1;
    }
    return 0;
}

int32_t mtp_storage_create(struct mtp_storager_entry_t *mstorager)
{
    if (mstorager->m_storage != NULL) {
        return 0;
    }

    mstorager->rfp = NULL;
    mstorager->rhandle = 0;
    mstorager->rlen = 0;
    mstorager->wfp = NULL;
    mstorager->whandle = 0;
    mstorager->wlen = 0;
    mstorager->wait = 0;
    mstorager->wcount = 0;
    mstorager->cache.buff = NULL;
    mstorager->cache.length = 0;
    mstorager->cache.offset = 0;
    mstorager->cache.rlen = 0;
    mstorager->cache.woindex = 0;
    mstorager->cache.wiindex = 0;

    for (int i = 0; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        mstorager->cache.wbuff[i] = NULL;
    }

    struct mtp_storage_t *mstorage = MTP_STORAGE_ZALLOC(sizeof(struct mtp_storage_t));
    if (mstorage == NULL) {
        MTP_TR_ERROR(0, "%s: memory malloc error, storage:%d",
                     __FUNCTION__, mstorager->conf->m_storage_id);
        return -1;
    }

    mtp_storage_conf_set(mstorage, mstorager->conf);
    mstorager->m_storage = mstorage;

    mstorager->wmutex = g_mtp_mgr.wmutex;
    if (mstorager->wmutex == NULL) {
        mstorager->wmutex = MTP_WRITE_LOCK_INIT();
        if (mstorager->wmutex == NULL) {
            MTP_TR_ERROR(0, "%s: mutex error, storage:%d",
                         __FUNCTION__, mstorager->conf->m_storage_id);
            return -1;
        }
        g_mtp_mgr.wmutex = mstorager->wmutex;
    }

    mstorager->wque = g_mtp_mgr.wqueue;
    if (mstorager->wque == NULL) {
        mstorager->wque = MTP_WRITE_MSGQUE_INIT();
        if (mstorager->wque == NULL) {
            MTP_TR_ERROR(0, "%s: storage queue err, storage:%d",
                         __FUNCTION__, mstorager->conf->m_storage_id);
            return -1;
        }
        g_mtp_mgr.wqueue = mstorager->wque;
    }

    mstorager->semapore = g_mtp_mgr.wsem;
    if (mstorager->semapore == NULL) {
        mstorager->semapore = MTP_SEMAPHORE_CREATE();
        if (mstorager->semapore == NULL) {
            MTP_TR_ERROR(0, "%s: storage semapore err, storage:%d",
                         __FUNCTION__, mstorager->conf->m_storage_id);
            return -1;
        }
        g_mtp_mgr.wsem = mstorager->semapore;
    }

    mstorager->cache.buff = MTP_STORAGE_ZALLOC(MAX_EPBULK_RECV_SIZE);
    if (mstorager->cache.buff == NULL) {
        MTP_TR_ERROR(0, "%s: memory malloc error, storage:%d",
                     __FUNCTION__, mstorager->conf->m_storage_id);
        return -1;
    }

    mstorager->wthread = g_mtp_mgr.wthread;
    if (mstorager->wthread == NULL) {
        mstorager->wthread = USB_MTP_THREAD_DIO_INIT(usb_mtp_thread_dio_entry, mstorager);
        if (mstorager->wthread == NULL) {
            MTP_TR_ERROR(0, "%s: thread init error, storage:%d",
                         __FUNCTION__, mstorager->conf->m_storage_id);
            return -1;
        }
        g_mtp_mgr.wthread = mstorager->wthread;
    }

    for (int i = 0; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        mstorager->cache.wbuff[i] = MTP_STORAGE_ZALLOC(MAX_EPBULK_RDWR_SIZE);
        ASSERT(mstorager->cache.wbuff[i] != NULL, "no memory");
        mstorager->cache.idle[i] = 1;
    }

    if (g_mtp_mgr.init == 0) {
        g_mtp_mgr.counter = 1;
        g_mtp_mgr.init = 1;
    }

    return 0;
}

int32_t mtp_database_list_exit(struct mtp_data_base_t *mdb)
{
    mtp_list_free(&mdb->list_info);
    return 0;
}

int32_t mtp_database_list_init(struct mtp_data_base_t *mdb)
{
#ifdef MTP_STORAGE_THREAD_SAFE
    mdb->list_info.mutex_enabled = true;
    mtp_list_new_thread_safe(&mdb->list_info, MTP_OBJ_FREE_FP, ZALLOC_LIST_NODE_FP, FREE_LIST_NODE_FP);
#else
    mdb->list_info.mutex_enabled = false;
    mtp_list_new(&mdb->list_info, MTP_OBJ_FREE_FP, ZALLOC_LIST_NODE_FP, FREE_LIST_NODE_FP);
#endif
    return 0;
}

int32_t mtp_database_init(struct mtp_data_base_t *mdb, struct mtp_storage_conf_t *conf)
{
    int32_t ret;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};
    mdb->storage = conf->m_storage_id;
    mtp_database_list_init(mdb);
    snprintf(path, MTP_MAX_PATH_LEN, "/%s", conf->display_name);
    ret = mtp_dbentry_dir_read(mdb, path, conf->display_name, true);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: read dir error, path:%s", __FUNCTION__, path);
        mtp_database_list_exit(mdb);
        return -1;
    }
    return 0;
}

int32_t mtp_database_destroy(struct mtp_storager_entry_t *mstorager)
{
    if (mstorager->m_db == NULL) {
        return 0;
    }
    mtp_database_list_exit(mstorager->m_db);
    MTP_STORAGE_FREE(mstorager->m_db);
    mstorager->m_db = NULL;
    return 0;
}

int32_t mtp_database_create(struct mtp_storager_entry_t *mstorager)
{
    if (mstorager->m_db != NULL) {
        return 0;
    }

    struct mtp_data_base_t *m_db = NULL;
    m_db = MTP_STORAGE_ZALLOC(sizeof(struct mtp_data_base_t));
    if (m_db == NULL) {
        MTP_TR_ERROR(0, "%s: malloc dbentry error, storage:%d",
                     __FUNCTION__, mstorager->conf->m_storage_id);
        return -1;
    }

    int32_t ret;
    ret = mtp_database_init(m_db, mstorager->conf);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: init error, storage:%d", __FUNCTION__, mstorager->conf->m_storage_id);
        MTP_STORAGE_FREE(m_db);
        m_db = NULL;
        return -1;
    }

    mstorager->m_db = m_db;
    MTP_TR_DEBUG(0, "%s: dbentry init pass storage:%d", __FUNCTION__, m_db->storage);
    return 0;
}

int32_t mtp_storage_entry_get(uint32_t storage, struct mtp_storager_entry_t **mstorager)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        *mstorager = NULL;
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }
    *mstorager = &g_mtp_storage_entry[storage - 1];
    return 0;
}

int32_t mtp_storage_session_close(uint32_t storage)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }
    struct mtp_storager_entry_t *mstorager = NULL;
    mstorager = &g_mtp_storage_entry[storage - 1];
    mtp_storage_destroy(mstorager);
    mtp_database_destroy(mstorager);
    g_mtp_mgr.init = 0;
    g_mtp_storage_conf[storage - 1].used = 0;
    MTP_TR_INFO(0, "%s: storage:%d", __FUNCTION__, storage);
    return 0;
}

int32_t mtp_storage_session_init(uint32_t storage)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    struct mtp_storager_entry_t *mstorager = NULL;
    mstorager = &g_mtp_storage_entry[storage - 1];
    mstorager->conf = (struct mtp_storage_conf_t *)&g_mtp_storage_conf[storage - 1];
    if (mstorager->m_storage != NULL) {
        MTP_TR_INFO(0, "%s: already inited, storage:%d", __FUNCTION__, storage);
        return 0;
    }

    int32_t ret;
    ret = MTP_STORAGE_HEAP_INIT();
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: storage heap err, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    ret = mtp_storage_create(mstorager);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: mstorager init failed, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    MTP_TR_INFO(0, "%s: init pass, storage:%d", __FUNCTION__, storage);
    return 0;
}

int32_t mtp_storage_session_open(uint32_t storage)
{
    MTP_TR_INFO(0, "mtp_storage_session_open");
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    int32_t ret;
    struct mtp_storager_entry_t *mstorager = NULL;
    mstorager = &g_mtp_storage_entry[storage - 1];
    mstorager->conf = (struct mtp_storage_conf_t *)&g_mtp_storage_conf[storage - 1];
    if (mstorager->m_db != NULL) {
        MTP_TR_INFO(0, "%s: already inited, storage:%d", __FUNCTION__, storage);
        return 0;
    }

    mtp_storage_session_init(storage);

    ret = mtp_storage_init(mstorager->m_storage);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: init error, storage:%d", __FUNCTION__, mstorager->conf->m_storage_id);
        return -1;
    }

    ret = mtp_database_create(mstorager);
    if (ret != 0) {
        mtp_storage_destroy(mstorager);
        MTP_TR_ERROR(0, "%s: dbentry init failed, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    MTP_TR_INFO(0, "%s: storage:%d mount:/%s", __FUNCTION__, storage, mstorager->conf->display_name);
    return 0;
}

int32_t mtp_storage_info(uint32_t storage, struct mtp_storage_t **mtp_storage)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    struct mtp_storager_entry_t *storage_enrty = NULL;
    mtp_storage_entry_get(storage, &storage_enrty);
    if (storage_enrty == NULL || storage_enrty->m_storage == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, storage);
        return -1;
    }
    MTP_WRITE_LOCK(storage_enrty->wmutex);
    mtp_storage_free_capacity_get(storage_enrty->m_storage);
    MTP_WRITE_UNLOCK(storage_enrty->wmutex);
    *mtp_storage = storage_enrty->m_storage;
    return 0;
}

int32_t mtp_storage_bind(char *fs_mount_name, uint32_t max_file_size)
{
    if (fs_mount_name == NULL || strlen(fs_mount_name) > MTP_MAX_NAME_LEN) {
        MTP_TR_ERROR(0, "%s: name too long error, name:%s", __FUNCTION__, fs_mount_name);
        return -1;
    }

    int i = 0;
    struct mtp_storage_conf_t *conf;
    for (i  = 0; i < MTP_STORAGE_MAX_NUM; i++) {
        conf = &g_mtp_storage_conf[i];
        if (conf->used == 1) {
            continue;
        }
        conf->used = 1;
        memset(conf->display_name, 0x00, sizeof(conf->display_name));
        snprintf(conf->display_name, sizeof(conf->display_name) - 1, "%s", fs_mount_name);
        if (max_file_size) {
            conf->m_max_file_size = max_file_size;
        }
        MTP_TR_INFO(0, "%s: mtp bind ok, name:%s id:%d",
                    __FUNCTION__, fs_mount_name, conf->m_storage_id);
        return conf->m_storage_id;
    }

    MTP_TR_ERROR(0, "%s: mtp bind too much, name:%s", __FUNCTION__, fs_mount_name);
    return -1;
}

int32_t mtp_storage_counter_inc()
{
    int32_t counter;
    counter = atomic_inc32(&g_mtp_mgr.counter);
    return counter;
}

int32_t mtp_storage_id(int index)
{
    if (index >= MTP_STORAGE_MAX_NUM || index < 0) {
        return -1;
    }
    if (g_mtp_storage_conf[index].used == 0) {
        return -1;
    }
    return g_mtp_storage_conf[index].m_storage_id;
}

static const struct USB_MTP_CALLBACKS callbacks = {
    .bind = mtp_storage_bind,
    .find_storageid = mtp_obj_owner,
    .open_session = mtp_storage_session_open,
    .close_session = mtp_storage_session_close,
    .get_handlesnum = mtp_obj_handles_num_get,
    .get_handles = mtp_obj_handles_get,
    .destroy_handles = mtp_obj_handles_destroy,
    .get_storageinfo = mtp_storage_info,
    .receive_objinfo = mtp_obj_info_receive,
    .read_objinfo = mtp_obj_info_read,
    .read_obj = mtp_obj_content_partial_read,
    .read_cancel = mtp_obj_content_read_cancel,
    .write_cancel = mtp_obj_content_write_cancel,
    .write_obj = mtp_obj_content_partial_write,
    .write_end = mtp_obj_content_write_end,
    .removeobj = mtp_obj_remove,
    .rename_obj = mtp_obj_rename,
};

int mtp_callback_register()
{
    int ret = 0;
    ret = usb_mtp_callback_register(&callbacks);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: mtp callback register err %d\n", __func__, ret);
        return -1;
    }
    return 0;
}
