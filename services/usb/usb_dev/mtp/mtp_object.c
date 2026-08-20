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
#include "atomic.h"
#include "mtp_storage.h"

#ifdef MTP_SPEED_TEST
#include "hal_timer.h"
static uint32_t g_tvbegin = 0;
static uint32_t g_tvend = 0;
static uint32_t g_doio_us = 0;
static uint32_t g_event_count = 0;
static uint32_t g_doio_count = 0;
#endif

struct mtp_write_message_t {
    uint8_t msgid;
    uint8_t storageid;
    uint8_t reserve[2];
};

static struct mtp_db_entry_t *current_mdbentry = NULL;

void mtp_dbentry_current_set(void *mdbentry)
{
    current_mdbentry = mdbentry;
}

struct mtp_db_entry_t *mtp_dbentry_current_get()
{
    return current_mdbentry;
}

void mtp_obj_show(uint32_t storage)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return;
    }

    MTP_TR_INFO(0, "\n-----------------------storage:%d-----------------------", storage);
    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(storage, &mstorager);
    if (mstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, storage);
        return;
    }

    struct mtp_obj_handle_list_t *listinfo = &mstorager->m_db->list_info;
    struct mtp_db_entry_t *dbentry = NULL;
    listinfo->node = mtp_list_begin(listinfo);
    if (listinfo->node == NULL) {
        MTP_TR_INFO(0, "\n-----------------------storage:%d num:%d-----------------------",
                    storage, 0);
        return;
    }

    MTP_TR_INFO(0, "parent myself format loaded ModifiedTime fileDisplayName sizeByte path");
    do {
        dbentry = (struct mtp_db_entry_t *)list_node_data(listinfo->node);
        MTP_TR_INFO(0, "%-6u %-6u %-6x %-6s %-12u %-15s %-8u",
                    dbentry->parent_handle == MTP_PARENT_ROOT ? 0 : dbentry->parent_handle,
                    dbentry->self_handle, dbentry->object_format,
                    dbentry->scanned == true ? "true" : "false",
                    (uint32_t)dbentry->last_modified, dbentry->display_name,
                    dbentry->object_size);
        listinfo->node = mtp_list_next(listinfo);
    } while (listinfo->node);

    MTP_TR_INFO(0, "\n-----------------------storage:%d num:%d-----------------------",
                storage, mtp_list_length(listinfo));
}

static int32_t mtp_dbentry_counter_inc(struct mtp_data_base_t *mdb)
{
    uint32_t counter;
    counter = mtp_storage_counter_inc();
    return counter;
}

static bool mtp_dbentry_find_child_callback(void *data, void *ret)
{
    bool res;
    struct mtp_obj_handle_t *obj = NULL;
    struct mtp_db_entry_t *iter = (struct mtp_db_entry_t *)data;
    struct mtp_obj_handle_list_ret_t *listret = (struct mtp_obj_handle_list_ret_t *)ret;
    struct mtp_db_entry_t *tgt = &listret->cmp_entry;
    uint16_t format_undef = mtp_format_get(MTP_FORMAT_UNDEFINED);

    MTP_TR_DEBUG(0, "%s: parhd[%u,%u] storage[%u,%u] format[%u,%u]", __FUNCTION__,
                 iter->parent_handle, tgt->parent_handle,
                 iter->storage_id, tgt->storage_id,
                 iter->object_format, tgt->object_format);

    if (iter->parent_handle == tgt->parent_handle && iter->storage_id == tgt->storage_id) {
        if (tgt->object_format == 0
            || tgt->object_format == format_undef
            || iter->object_format == tgt->object_format) {
            obj = MTP_STORAGE_ZALLOC(sizeof(struct mtp_obj_handle_t));
            if (obj == NULL) {
                return false;
            }
            obj->format = iter->object_format;
            obj->handle = iter->self_handle;
            obj->dbentry = iter;
            MTP_TR_DEBUG(0, "%s: handle:%u", __FUNCTION__, obj->handle);
            res = mtp_list_append(listret->list_info, obj);
            if (res != true) {
                MTP_STORAGE_FREE(obj);
                MTP_TR_ERROR(0, "%s: list append error", __FUNCTION__);
                return false;
            }
            listret->count++;
        }
    }
    return true;
}

static bool mtp_dbentry_find_child_num_callback(void *data, void *ret)
{
    struct mtp_db_entry_t *iter = (struct mtp_db_entry_t *)data;
    struct mtp_obj_handle_list_ret_t *listret = (struct mtp_obj_handle_list_ret_t *)ret;
    struct mtp_db_entry_t *tgt = &listret->cmp_entry;
    uint16_t format_undef = mtp_format_get(MTP_FORMAT_UNDEFINED);

    MTP_TR_DEBUG(0, "%s: parhd[%u,%u] storage[%u,%u] format[%u,%u]", __FUNCTION__,
                 iter->parent_handle, tgt->parent_handle,
                 iter->storage_id, tgt->storage_id,
                 iter->object_format, tgt->object_format);

    if (iter->parent_handle == tgt->parent_handle && iter->storage_id == tgt->storage_id) {
        if (tgt->object_format == 0
            || tgt->object_format == format_undef
            || iter->object_format == tgt->object_format) {
            listret->count++;
            return true;
        }
    }
    return false;
}

int32_t mtp_dbentry_find_child_num(struct mtp_data_base_t *mdb,
                                   uint32_t storage, uint32_t parent, uint16_t format)
{
    struct mtp_obj_handle_list_ret_t listret;
    memset(&listret, 0x00, sizeof(struct mtp_obj_handle_list_ret_t));
    listret.count = 0;
    listret.cmp_entry.object_format = format;
    listret.cmp_entry.parent_handle = parent;
    listret.cmp_entry.storage_id = storage;
    mtp_list_find_child(&mdb->list_info, mtp_dbentry_find_child_num_callback, &listret);
    return listret.count;
}

int32_t mtp_dbentry_find_child(struct mtp_obj_handle_list_t *listinfo, struct mtp_data_base_t *mdb,
                               uint32_t storage, uint32_t parent, uint16_t format)
{
    struct mtp_obj_handle_list_ret_t listret;

    memset(&listret, 0x00, sizeof(struct mtp_obj_handle_list_ret_t));
    memset(listinfo, 0x00, sizeof(struct mtp_obj_handle_list_t));
    listret.count = 0;
    listret.list_info = listinfo;
    listret.list_info->mutex_enabled = false;
    listret.cmp_entry.object_format = format;
    listret.cmp_entry.parent_handle = parent;
    listret.cmp_entry.storage_id = storage;

    mtp_list_new(listret.list_info, MTP_STORAGE_FREE_FP, ZALLOC_LIST_NODE_FP, FREE_LIST_NODE_FP);
    mtp_list_find_child(&mdb->list_info, mtp_dbentry_find_child_callback, &listret);
    if (listret.count == 0) {
        mtp_list_free(listret.list_info);
        return 0;
    }

    return listret.count;
}

int32_t mtp_dbentry_find_child_remove(struct mtp_data_base_t *mdb,
                                      uint32_t storage, uint32_t parent, uint16_t format, struct mtp_obj_handle_t *handle)
{
    struct mtp_obj_handle_list_ret_t listret;
    struct mtp_obj_handle_list_t listinfo;

    memset(&listret, 0x00, sizeof(struct mtp_obj_handle_list_ret_t));
    memset(&listinfo, 0x00, sizeof(struct mtp_obj_handle_list_t));
    listret.count = 0;
    listret.list_info = &listinfo;
    listret.list_info->mutex_enabled = false;
    listret.cmp_entry.object_format = format;
    listret.cmp_entry.parent_handle = parent;
    listret.cmp_entry.storage_id = storage;

    mtp_list_new(listret.list_info, MTP_STORAGE_FREE_FP, ZALLOC_LIST_NODE_FP, FREE_LIST_NODE_FP);
    mtp_list_find_child(&mdb->list_info, mtp_dbentry_find_child_callback, &listret);
    if (listret.count == 0) {
        mtp_list_free(listret.list_info);
        return 0;
    }

    int i = 0;
    struct mtp_obj_handle_t *objhd = NULL;
    listinfo.node = mtp_list_begin(&listinfo);
    do {
        objhd = (struct mtp_obj_handle_t *)list_node_data(listinfo.node);
        handle[i].handle = objhd->handle;
        handle[i].dbentry = objhd->dbentry;
        handle[i].format = objhd->format;
        i++;
        listinfo.node = mtp_list_next(&listinfo);
    } while (listinfo.node);

    mtp_list_free(listret.list_info);
    return i;
}

void mtp_dbentry_init(struct mtp_db_entry_t *mdbentry, uint32_t storage, uint32_t selfhandle,
                      uint32_t parhandle, char *display, char *path, uint32_t format, size_t size,
                      uint64_t last_modified_time, bool scanned)
{
    mdbentry->self_handle = selfhandle;
    mdbentry->storage_id = storage;
    mdbentry->parent_handle = parhandle;
    strcpy(mdbentry->display_name, display);
    mdbentry->object_format = format;
    mdbentry->object_size = size;
    mdbentry->last_modified = last_modified_time;
    mdbentry->scanned = scanned;
}

int32_t mtp_dbentry_file_add(struct mtp_data_base_t *mdb, char *pardir,
                             char *name, uint32_t parhandle)
{
    if (strlen(pardir) + strlen(name) + 1 > MTP_MAX_PATH_LEN) {
        MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
        return -1;
    }

    struct mtp_db_entry_t *mdbentry = NULL;
    mdbentry = (struct mtp_db_entry_t *)MTP_OBJ_ZALLOC(sizeof(struct mtp_db_entry_t));
    if (mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: memory malloc error, storage:%d", __FUNCTION__, mdb->storage);
        return -1;
    }

    int32_t ret;
    uint64_t modified = 0;
    uint32_t size = 0;
    char srcdir[MTP_MAX_PATH_LEN] = {'\0'};
    snprintf(srcdir, sizeof(srcdir) - 1, "%s/%s", pardir, name);
    ret = mtp_fs_stat(srcdir, &modified, &size);
    if (ret != 0) {
        MTP_OBJ_FREE(mdbentry);
        MTP_TR_ERROR(0, "%s: file stat error, storage:%d", __FUNCTION__, mdb->storage);
        return -1;
    }

    uint16_t format = mtp_format_parse(name);
    uint32_t selfhandle;
    selfhandle = mtp_dbentry_counter_inc(mdb);
    mtp_dbentry_init(mdbentry, mdb->storage, selfhandle, parhandle,
                     name, srcdir, format, size, modified, true);
    bool res;
    res = mtp_list_append(&mdb->list_info, mdbentry);
    if (res != true) {
        MTP_TR_ERROR(0, "%s: list append error, storage:%d", __FUNCTION__, mdb->storage);
        MTP_OBJ_FREE(mdbentry);
        return -1;
    }

    return 0;
}

int32_t mtp_dbentry_dir_add(struct mtp_data_base_t *mdb, char *pardir,
                            char *name, uint32_t parhandle)
{
    if (strlen(pardir) + strlen(name) + 1 > MTP_MAX_PATH_LEN) {
        MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
        return -1;
    }

    struct mtp_db_entry_t *mdbentry = NULL;
    mdbentry = (struct mtp_db_entry_t *)MTP_OBJ_ZALLOC(sizeof(struct mtp_db_entry_t));
    if (mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: memory malloc error, storage:%d", __FUNCTION__, mdb->storage);
        return -1;
    }

    int32_t ret;
    uint64_t modified = 0;
    uint32_t size = 0;
    char srcdir[MTP_MAX_PATH_LEN + 1] = {'\0'};
    snprintf(srcdir, sizeof(srcdir) - 1, "%s/%s", pardir, name);
    ret = mtp_fs_stat(srcdir, &modified, &size);
    if (ret != 0) {
        MTP_OBJ_FREE(mdbentry);
        MTP_TR_ERROR(0, "%s: file stat error, storage:%d path:%s", __FUNCTION__, mdb->storage, srcdir);
        return -1;
    }

    uint16_t format = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    uint32_t selfhandle;
    selfhandle = mtp_dbentry_counter_inc(mdb);
    mtp_dbentry_init(mdbentry, mdb->storage, selfhandle, parhandle,
                     name, srcdir, format, size, modified, false);
    bool res;
    res = mtp_list_append(&mdb->list_info, mdbentry);
    if (res  != true) {
        MTP_OBJ_FREE(mdbentry);
        MTP_TR_ERROR(0, "%s: liat append error, storage:%d", __FUNCTION__, mdb->storage);
        return -1;
    }

    return 0;
}

int32_t mtp_dbentry_dir_parse(struct mtp_data_base_t *mdb, char *srcdir, uint32_t parent)
{
    void *dir = NULL;
    int32_t ret = -1;
    char name[MTP_MAX_NAME_LEN + 1] = {'\0'};
    uint32_t type = 0;
    int32_t res;

    dir = mtp_fs_opendir(srcdir);
    if (dir == NULL) {
        MTP_TR_ERROR(0, "%s: dir open error, storage:%d path:%s", __FUNCTION__, mdb->storage, srcdir);
        return -1;
    }

    while ((ret = mtp_fs_readdir(dir, name, sizeof(name) - 1, &type)) != -1) {
        if (name[0] == '\0') {
            continue;
        }
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
            continue;
        }
        if (type == MTP_DT_DIR)
            res = mtp_dbentry_dir_add(mdb, srcdir, name, parent);
        else
            res = mtp_dbentry_file_add(mdb, srcdir, name, parent);
        if (res != 0)
            break;
        memset(name, 0x00, sizeof(name));
        type = 0;
    }

    mtp_fs_closedir(dir);
    return 0;
}

int32_t mtp_dbentry_dir_read(struct mtp_data_base_t *mdb, char *srcdir, char *display, bool hidden)
{
    int32_t ret;
    struct mtp_db_entry_t *mdbentry = NULL;

    mdbentry = (struct mtp_db_entry_t *)MTP_OBJ_ZALLOC(sizeof(struct mtp_db_entry_t));
    if (mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: memory malloc error, storage:%d path:%s",
                     __FUNCTION__, mdb->storage, srcdir);
        return -1;
    }

    uint16_t format = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    uint32_t selfhandle;
    selfhandle = 0;
    mtp_dbentry_init(mdbentry, mdb->storage,
                     selfhandle, hidden ? MTP_PARENT_ROOT : 0, display, srcdir, format,
                     0, 0, false);

    bool res;
    res = mtp_list_append(&mdb->list_info, mdbentry);
    if (res != true) {
        MTP_OBJ_FREE(mdbentry);
        MTP_TR_ERROR(0, "%s: list append error, storage:%d path:%s",
                     __FUNCTION__, mdb->storage, srcdir);
        return -1;
    }

    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(mdb->storage, &mstorager);
    if (mstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, mdb->storage);
        return -1;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    ret = mtp_dbentry_dir_parse(mdb, srcdir, hidden ? 0 : selfhandle);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: dir read error, storage:%d path:%s", __FUNCTION__, mdb->storage, srcdir);
        return -1;
    }

    mdbentry->scanned = true;
    MTP_TR_DEBUG(0, "%s: storage:%d path:%s parHandle:%d subObjNum:%d",
                 __FUNCTION__, mdb->storage, srcdir, selfhandle, mtp_list_length(&mdb->list_info) - 1);
    return 0;
}

static bool mtp_dbentry_find_callback(const void *handleiter, const void *handletgt)
{
    struct mtp_db_entry_t *iter = (struct mtp_db_entry_t *)handleiter;
    struct mtp_db_entry_t *tgt = (struct mtp_db_entry_t *)handletgt;

    MTP_TR_DEBUG(0, "[%u][%u] path[%s][%s]", iter->self_handle, tgt->self_handle,
                 iter->display_name, tgt->display_name);

    if (iter->self_handle == tgt->self_handle)
        return true;

    return false;
}

int32_t mtp_dbentry_find(struct mtp_data_base_t *mdb, uint32_t handle, struct mtp_db_entry_t **ppmdbentry)
{
    struct mtp_db_entry_t cmp_mdbentry;
    struct mtp_db_entry_t *dst_mdbentry = NULL;
    struct mtp_db_entry_t *mdbentry_current = NULL;

    mdbentry_current = mtp_dbentry_current_get();
    if (mdbentry_current != NULL && mdbentry_current->self_handle == handle) {
        *ppmdbentry = mdbentry_current;
        return 0;
    }

    memset(&cmp_mdbentry, 0x00, sizeof(cmp_mdbentry));
    cmp_mdbentry.self_handle = handle;
    dst_mdbentry = mtp_list_find(&mdb->list_info, mtp_dbentry_find_callback, &cmp_mdbentry);
    if (dst_mdbentry == NULL) {
        *ppmdbentry = NULL;
        MTP_TR_DEBUG(0, "%s: dbentry find error, storage:%d handle:%u ",
                     __FUNCTION__, mdb->storage, handle);
        return -1;
    }

    *ppmdbentry = dst_mdbentry;
    mtp_dbentry_current_set(dst_mdbentry);
    return 0;
}

int32_t mtp_dbentry_path_get_recursive(struct mtp_storager_entry_t *mstorager,
                                       struct mtp_db_entry_t *mdbentry, struct mtp_db_entry_t *pmdbentry, char *path, int32_t *leftlen)
{
    int32_t res = 0;

    if (pmdbentry->parent_handle == MTP_PARENT_ROOT) {
        snprintf(path, MTP_MAX_PATH_LEN, "/%s", pmdbentry->display_name);
        *leftlen = MTP_MAX_PATH_LEN - strlen(path);
        return 0;
    }

    struct mtp_db_entry_t *pare = NULL;
    mtp_dbentry_find(mstorager->m_db, pmdbentry->parent_handle, &pare);
    if (pare == NULL) {
        MTP_TR_ERROR(0, "%s: dbentry parent error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_storage->m_storage_id, pmdbentry->parent_handle);
        return -1;
    }
    res = mtp_dbentry_path_get_recursive(mstorager, pmdbentry, pare, path, leftlen);
    if (res == 0 && *leftlen >= (strlen(pmdbentry->display_name) + 1)) {
        strcat(path, "/");
        strcat(path, pmdbentry->display_name);
        *leftlen = MTP_MAX_PATH_LEN - strlen(path);
        return 0;
    }
    MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
    return -1;
}

int32_t mtp_dbentry_path_get(struct mtp_storager_entry_t *mstorager, struct mtp_db_entry_t *mdbentry,
                             char *path, char *parpath)
{
    int32_t leftlen = MTP_MAX_PATH_LEN;
    int32_t res;

    if (mstorager == NULL || mdbentry == NULL || path == NULL) {
        return -1;
    }

    struct mtp_db_entry_t *pmdbentry = NULL;
    if (mdbentry->parent_handle == MTP_PARENT_ROOT && mdbentry->self_handle == 0) {
        strcat(path, "/");
        strcat(path, mdbentry->display_name);
        return 0;
    }

    if (mdbentry->parent_handle == mstorager->cparhd && mstorager->cparpath[0] != '\0') {
        strcat(path, mstorager->cparpath);
        strcat(path, "/");
        strcat(path, mdbentry->display_name);
        if (parpath != NULL) {
            strcat(parpath, mstorager->cparpath);
            strcat(parpath, "/");
        }
        MTP_TR_DEBUG(0, "%s:%d path:%s", __FUNCTION__, __LINE__, path);
        return 0;
    }

    mtp_dbentry_find(mstorager->m_db, mdbentry->parent_handle, &pmdbentry);
    if (pmdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: dbentry parent error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_storage->m_storage_id, mdbentry->parent_handle);
        return -1;
    }
    res = mtp_dbentry_path_get_recursive(mstorager, mdbentry, pmdbentry, path, &leftlen);
    if (res == 0 && leftlen >= (strlen(mdbentry->display_name) + 1)) {
        mstorager->cparhd = mdbentry->parent_handle;
        memset(mstorager->cparpath, 0x00, sizeof(mstorager->cparpath));
        strcat(mstorager->cparpath, path);
        strcat(path, "/");
        if (parpath != NULL)
            strcat(parpath, path);
        strcat(path, mdbentry->display_name);
        return 0;
    }
    MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
    return -1;
}

int32_t mtp_dbentry_list_free(struct mtp_obj_handle_list_t *listinfo)
{
    if (listinfo == NULL || listinfo->list == NULL)
        return 0;

    mtp_list_free(listinfo);
    return 0;
}

int32_t mtp_dbentry_remove(struct mtp_data_base_t *mdb, uint32_t handle)
{
    struct mtp_db_entry_t *mdbentry = NULL;
    mtp_dbentry_find(mdb, handle, &mdbentry);
    if (mdbentry) {
        mtp_list_remove(&mdb->list_info, mdbentry);
    }
    return 0;
}

int32_t mtp_obj_owner(uint32_t handle)
{
    int32_t i = 0;
    struct mtp_storager_entry_t *mstorager;
    struct mtp_db_entry_t *mdbentry = NULL;
    int32_t m_storage_id;
    static uint32_t last_storage_id = 0;

    mdbentry = mtp_dbentry_current_get();
    if (mdbentry != NULL && mdbentry->self_handle == handle) {
        return mdbentry->storage_id;
    }

    if (last_storage_id != 0) {
        mtp_storage_entry_get(last_storage_id, &mstorager);
        mtp_dbentry_find(mstorager->m_db, handle, &mdbentry);
        if (mdbentry != NULL) {
            last_storage_id = mdbentry->storage_id;
            return mdbentry->storage_id;
        }
    }

    for (i  = 0; i < MTP_STORAGE_MAX_NUM; i++) {
        m_storage_id = mtp_storage_id(i);
        if (m_storage_id < 0 || m_storage_id == last_storage_id) {
            continue;
        }
        mtp_storage_entry_get(m_storage_id, &mstorager);
        mtp_dbentry_find(mstorager->m_db, handle, &mdbentry);
        if (mdbentry != NULL) {
            break;
        }
    }
    if (mdbentry != NULL) {
        last_storage_id = mdbentry->storage_id;
        return mdbentry->storage_id;
    }
    MTP_TR_ERROR(0, "%s: handle=%d storage not found", __FUNCTION__, handle);
    return -1;
}

void mtp_obj_handles_destroy(struct mtp_obj_handle_list_t *listinfo)
{
    mtp_dbentry_list_free(listinfo);
}

int32_t mtp_obj_handles_sub_parse(struct mtp_storager_entry_t *mstorager, uint32_t parent)
{
    struct mtp_db_entry_t *mdbentry = NULL;
    mtp_dbentry_find(mstorager->m_db, parent, &mdbentry);
    if (mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: dbentry find error, storage:%d handle:%u",
                     __FUNCTION__, mstorager->m_storage->m_storage_id, parent);
        return -1;
    }

    if (mdbentry->scanned == true) {
        return 0;
    }

    uint16_t entryformat = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    if (mdbentry->object_format != entryformat) {
        MTP_TR_ERROR(0, "%s: not dir error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_storage->m_storage_id, parent);
        return -1;
    }

    int32_t ret;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};
    ret = mtp_dbentry_path_get(mstorager, mdbentry, path, NULL);
    if (ret != 0) {
        return -1;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    ret = mtp_dbentry_dir_parse(mstorager->m_db, path, parent);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: dir read error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_storage->m_storage_id, parent);
        return -1;
    }
    mdbentry->scanned = true;

    return 0;
}

int32_t mtp_obj_handles_get(uint32_t storage, uint32_t parent,
                            uint16_t format, struct mtp_obj_handle_list_t *listinfo)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    if (parent == MTP_PARENT_ROOT)
        parent = 0;

    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(storage, &mstorager);
    if (mstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    int32_t ret;
    ret = mtp_obj_handles_sub_parse(mstorager, parent);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: sub dir parse err, storage:%d", __FUNCTION__, storage);
        MTP_WRITE_UNLOCK(mstorager->wmutex);
        return -1;
    }

    ret = mtp_dbentry_find_child(listinfo, mstorager->m_db, storage, parent, format);
    MTP_TR_DEBUG(0, "%s: storage:%d totalNum:%d parHandle:%d subObjNum:%d",
                 __FUNCTION__, storage, mtp_list_length(&mstorager->m_db->list_info), parent, ret);
    return ret;
}

int32_t mtp_obj_handles_num_get(uint32_t storage, uint32_t parent, uint16_t format)
{
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    if (parent == MTP_PARENT_ROOT)
        parent = 0;

    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(storage, &mstorager);
    if (mstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    int32_t ret;
    ret = mtp_obj_handles_sub_parse(mstorager, parent);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: sub dir parse err, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    int32_t num;
    num = mtp_dbentry_find_child_num(mstorager->m_db, storage, parent, format);
    MTP_TR_DEBUG(0, "%s: storage:%d parent:%u subnum:%d", __FUNCTION__, storage, parent, num);
    return num;
}

int32_t mtp_pthread_cond_signal(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    if (mstorager->wait == 0) {
        return 0;
    }
    ret = MTP_SEMAPHORE_POST(mstorager->semapore);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: mtp seamphore wait error", __FUNCTION__);
        return -1;
    }
    return 0;
}

int32_t mtp_pthread_cond_timedwait(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    mstorager->wait = 1;
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    ret = MTP_SEMAPHORE_WAIT(mstorager->semapore);
    mstorager->wait = 0;
    MTP_WRITE_LOCK(mstorager->wmutex);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: mtp seamphore wait error", __FUNCTION__);
        return -1;
    }
    return 0;
}


int32_t mtp_thread_event_write(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    struct mtp_write_message_t msg;
    uint32_t *pmsg = (uint32_t *)&msg;

    msg.msgid = MTP_STORAGE_EV_WRITE;
    msg.storageid = mstorager->conf->m_storage_id;

    ret = MTP_WRITE_MSGQUE_PUT(mstorager->wque, *pmsg);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: mtp write ev pu error", __FUNCTION__);
        return -1;
    }
    return 0;
}

int32_t mtp_thread_event_read(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    size_t left_file_len = 0;
    size_t left_cache_len = 0;
    size_t read_file_len = 0;
    struct mtp_write_message_t msg;

    read_file_len = mstorager->rlen + mstorager->cache.length;
    left_file_len = mstorager->wmdbentry->object_size - read_file_len;
    left_cache_len = MAX_EPBULK_SEND_SIZE - mstorager->cache.length;
    if (left_cache_len >= left_file_len) {
        mstorager->cache.rlen = left_file_len;
    } else {
        mstorager->cache.rlen = left_cache_len;
    }
    MTP_TR_DEBUG(0, "%s: Rev, rlen:%u cachelen:%u neelen:%u",
                 __FUNCTION__, mstorager->rlen, mstorager->cache.length, mstorager->cache.rlen);


    uint32_t *pmsg = (uint32_t *)&msg;

    msg.msgid = MTP_STORAGE_EV_READ;
    msg.storageid = mstorager->conf->m_storage_id;
    ret = MTP_WRITE_MSGQUE_PUT(mstorager->wque, *pmsg);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: mtp write ev pu error", __FUNCTION__);
        return -1;
    }
    return 0;
}

int32_t mtp_obj_mgr_handle(uint32_t storage, uint32_t handle,
                           struct mtp_storager_entry_t **ppmstorager, struct mtp_db_entry_t **ppmdbentry)
{
    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(storage, ppmstorager);
    if (*ppmstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, storage);
        return -1;
    }
    mstorager = *ppmstorager;
    if (mstorager->wmdbentry && mstorager->wmdbentry->self_handle == handle) {
        *ppmdbentry = mstorager->wmdbentry;
        return 0;
    }
    mtp_dbentry_find(mstorager->m_db, handle, ppmdbentry);
    if (*ppmdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: dbentry find error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_db->storage, handle);
        return -1;
    }
    return 0;
}

int32_t mtp_obj_write_open(struct mtp_storager_entry_t *mstorager, struct mtp_db_entry_t *mdbentry)
{
    int ret;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};

    if (mstorager->wfp != NULL) {
        mtp_fs_fclose(mstorager->wfp);
        mstorager->wfp = NULL;
    }

    ret = mtp_dbentry_path_get(mstorager, mdbentry, path, NULL);
    if (ret != 0) {
        return -1;
    }

    mstorager->wfp = mtp_fs_fopen(path);
    if (mstorager->wfp == NULL) {
        MTP_TR_ERROR(0, "%s: file open error, name:%s", __FUNCTION__, mdbentry->display_name);
        return -1;
    }

    mstorager->whandle = mdbentry->self_handle;
    mstorager->wmdbentry = mdbentry;
    mstorager->cache.length = 0;
    mstorager->cache.offset = 0;
    mstorager->wlen = 0;
    MTP_TR_DEBUG(0, "%s handle open %d", __func__, mstorager->whandle);
    return 0;
}

void mtp_obj_write_close(struct mtp_storager_entry_t *mstorager)
{
#ifdef MTP_SPEED_TEST
    double size_MB = ((double)mstorager->wlen / (double)(1024) / (double)(1024));
    g_tvend = hal_fast_sys_timer_get();
    uint32_t us = FAST_TICKS_TO_US(g_tvend - g_tvbegin);

    double speed =  size_MB * 1000 * 1000 / us;
    int mtp_speed_p1 = (int)speed;
    int mtp_speed_p2 = (int)((speed - mtp_speed_p1)*100);

    speed = size_MB * 1000 * 1000 / g_doio_us;
    int fs_speed_p1 = (int)speed;
    int fs_speed_p2 = (int)((speed - fs_speed_p1)*100);

    MTP_TR_INFO(0, "MTP: Wspeed: %d.%dMbyte/s", mtp_speed_p1, mtp_speed_p2);
    MTP_TR_INFO(0, " FS: Wspeed: %d.%dMbyte/s", fs_speed_p1, fs_speed_p2);
    MTP_TR_INFO(0, "LEN:  Wsize: %d g_event_count=%d g_doio_count=%d", mstorager->wlen, g_event_count, g_doio_count);
#endif
    mtp_fs_fclose(mstorager->wfp);
    MTP_TR_DEBUG(0, "%s handle close %d", __func__, mstorager->whandle);
    mstorager->wmdbentry->scanned = true;
    mstorager->wfp = NULL;
    mstorager->wlen = 0;
    mstorager->whandle = 0;
    mstorager->cache.length = 0;
    mstorager->cache.offset = 0;
    mstorager->doio = 0;
    mstorager->cache.wiindex = 0;
    mstorager->cache.woindex = 0;
    mstorager->wcount = 0;
#ifdef MTP_SPEED_TEST
    g_doio_us = 0;
    g_doio_count = 0;
    g_event_count = 0;
#endif
}

void mtp_obj_write_cache(struct mtp_storager_entry_t *mstorager, uint32_t offset,
                         char *buff, uint32_t length)
{
    memcpy(mstorager->cache.buff, buff, length);
    mstorager->cache.length = length;
    mstorager->cache.offset = offset;
}

int32_t mtp_obj_write(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    for (int  i = mstorager->cache.woindex; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        if (mstorager->cache.idle[i] == 1) {
            continue;
        }
        ret = mtp_fs_fwrite(mstorager->wfp, mstorager->cache.wbuff[i],
                            mstorager->wlen, mstorager->cache.wbufflen[i]);
        mstorager->cache.idle[i] = 1;
        mstorager->cache.woindex = i;
        if (ret <= 0) {
            MTP_TR_ERROR(0, "%s: handle:%d write err:%d",
                         __FUNCTION__, mstorager->whandle, mstorager->cache.wbufflen[i]);
            mstorager->cache.length = 0;
            mstorager->cache.offset = 0;
            return -1;
        }
        mstorager->wlen += mstorager->cache.wbufflen[i];
        MTP_TR_DEBUG(0, "mtp_obj_write %d len=%d wlen=%d file=%d",
                     i, mstorager->cache.wbufflen[i], mstorager->wlen, mstorager->wmdbentry->object_size);
        break;
    }
    mstorager->cache.woindex++;
    if (mstorager->cache.woindex == MAX_EPBULK_RDWR_FACTOR)
        mstorager->cache.woindex = 0;
    return 0;
}

int32_t mtp_obj_read_open(struct mtp_storager_entry_t *mstorager, struct mtp_db_entry_t *mdbentry)
{
    int32_t ret;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};

    if (mstorager->rfp != NULL) {
        MTP_TR_INFO(0, "%s:%d: close", __FUNCTION__, __LINE__);
        mtp_fs_fclose(mstorager->rfp);
        mstorager->rfp = NULL;
    }

    ret = mtp_dbentry_path_get(mstorager, mdbentry, path, NULL);
    if (ret != 0) {
        return -1;
    }

#ifdef MTP_SPEED_TEST
    g_tvbegin = hal_fast_sys_timer_get();
#endif

    mstorager->rfp = mtp_fs_fopen(path);
    if (mstorager->rfp == NULL) {
        MTP_TR_ERROR(0, "%s: file open error, path:%s", __FUNCTION__, mdbentry->display_name);
        return -1;
    }

    mstorager->rhandle = mdbentry->self_handle;
    mstorager->wmdbentry = mdbentry;
    mstorager->cache.length = 0;
    mstorager->cache.offset = 0;
    mstorager->rlen = 0;
    mstorager->cache.rlen = 0;
    MTP_TR_DEBUG(0, "%s handle open %d", __func__, mstorager->rhandle);
    return 0;
}

void mtp_obj_read_close(struct mtp_storager_entry_t *mstorager)
{
#ifdef MTP_SPEED_TEST
    double size_MB = ((double)mstorager->wlen / (double)(1024) / (double)(1024));
    g_tvend = hal_fast_sys_timer_get();
    uint32_t us = FAST_TICKS_TO_US(g_tvend - g_tvbegin);

    double speed =  size_MB * 1000 * 1000 / us;
    int mtp_speed_p1 = (int)speed;
    int mtp_speed_p2 = (int)((speed - mtp_speed_p1)*100);

    speed = size_MB * 1000 * 1000 / g_doio_us;
    int fs_speed_p1 = (int)speed;
    int fs_speed_p2 = (int)((speed - fs_speed_p1)*100);

    MTP_TR_INFO(0, "MTP: Rspeed: %d.%dMbyte/s", mtp_speed_p1, mtp_speed_p2);
    MTP_TR_INFO(0, " FS: Rspeed: %d.%dMbyte/s", fs_speed_p1, fs_speed_p2);
    MTP_TR_INFO(0, "LEN:  Rsize: %d g_event_count=%d g_doio_count=%d", mstorager->wlen, g_event_count, g_doio_count);
#endif
    mtp_fs_fclose(mstorager->rfp);
    MTP_TR_DEBUG(0, "%s handle close %d", __func__, mstorager->rhandle);
    mstorager->rfp = NULL;
    mstorager->rhandle = 0;
    mstorager->cache.length = 0;
    mstorager->cache.offset = 0;
    mstorager->rlen = 0;
    mstorager->cache.rlen = 0;
    mstorager->rleftlen = 0;
    mstorager->wlen = 0;
    mstorager->cache.wiindex = 0;
    mstorager->cache.woindex = 0;
    mstorager->wcount = 0;
    for (int i = 0; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        mstorager->cache.woffset[i] = 0;
        mstorager->cache.idle[i] = 1;
    }
#ifdef MTP_SPEED_TEST
    g_doio_us = 0;
    g_doio_count = 0;
    g_event_count = 0;
#endif
}

int32_t mtp_obj_read(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    char *pbuff;
    int32_t offset;

    offset = mstorager->rlen + mstorager->cache.length;
    pbuff = mstorager->cache.buff + mstorager->cache.length;
    ret = mtp_fs_fread(mstorager->rfp, pbuff, offset, mstorager->cache.rlen);
    if (ret <= 0) {
        MTP_TR_ERROR(0, "%s: handle:%d read err", __FUNCTION__, mstorager->rhandle);
        return -1;
    }
    mstorager->cache.length += ret;
    return ret;
}

int32_t mtp_obj_content_partial_write(uint32_t storage, uint32_t handle,
                                      uint32_t offset, char *buff, uint32_t length)
{
    if (buff == NULL || length == 0 || storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: param in error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    int ret;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

    if (mstorager->whandle != handle) {
        ret = mtp_obj_write_open(mstorager, mdbentry);
        if (ret == -1) {
            MTP_TR_ERROR(0, "%s: open error, name: %s", __FUNCTION__, mdbentry->display_name);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            return -1;
        }
    }

partial_write_wait:

    MTP_WRITE_LOCK(mstorager->wmutex);
    if (mstorager->wcount == MAX_EPBULK_RDWR_FACTOR) {
        mtp_pthread_cond_timedwait(mstorager);
        if (mstorager->wcount == MAX_EPBULK_RDWR_FACTOR) {
            MTP_TR_DEBUG(0, "%s:data in wait", __FUNCTION__);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            goto partial_write_wait;
        }
    }

    for (int i = mstorager->cache.wiindex; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        if (mstorager->cache.idle[i] == 1) {
            mstorager->cache.wiindex = i;
            memcpy(mstorager->cache.wbuff[i], buff, length);
            mstorager->cache.wbufflen[i] = length;
            mstorager->cache.idle[i] = 0;
            MTP_TR_DEBUG(0, "%s:inlen=%d offset=%d i=%d", __FUNCTION__, length, offset, i);
            break;
        }
    }

    mstorager->wcount++;
    mstorager->cache.wiindex++;
    if (mstorager->cache.wiindex == MAX_EPBULK_RDWR_FACTOR)
        mstorager->cache.wiindex = 0;

    if (!mstorager->doio) {
        mstorager->doio = 1;
        mtp_thread_event_write(mstorager);
#ifdef MTP_SPEED_TEST
        g_event_count++;
#endif
    }

    MTP_WRITE_UNLOCK(mstorager->wmutex);
    return length;
}


int32_t mtp_obj_content_write_end(uint32_t storage, uint32_t handle)
{
    int ret;
    int num = 0;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }
content_write_end:
    num++;
    MTP_WRITE_LOCK(mstorager->wmutex);
    if (mstorager->wcount > 0) {
        mtp_pthread_cond_timedwait(mstorager);
        if (mstorager->wcount && num < 100) {
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            goto content_write_end;
        }
        if (mstorager->wcount > 0)
            MTP_TR_ERROR(0, "%s: wait error, name: %s", __FUNCTION__, mdbentry->display_name);
    }
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    return 0;
}

int32_t mtp_obj_content_read_cancel(uint32_t storage, uint32_t handle)
{
    int ret;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;
    int num = 0;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

content_read_cance:
    num++;
    MTP_WRITE_LOCK(mstorager->wmutex);
    if (mstorager->doio) {
        mtp_pthread_cond_timedwait(mstorager);
        if (mstorager->doio && num < 100) {
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            goto content_read_cance;
        }
        if (mstorager->doio)
            MTP_TR_ERROR(0, "%s: wait error, name: %s", __FUNCTION__, mdbentry->display_name);
    }
    mtp_obj_read_close(mstorager);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    return 0;
}

int32_t mtp_obj_content_write_cancel(uint32_t storage, uint32_t handle)
{
    int ret;
    int num = 0;

    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

content_write_cancel:
    num++;
    MTP_WRITE_LOCK(mstorager->wmutex);
    if (mstorager->doio) {
        mtp_pthread_cond_timedwait(mstorager);
        if (mstorager->doio && num <  100) {
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            goto content_write_cancel;
        }
        if (mstorager->doio)
            MTP_TR_ERROR(0, "%s: wait error, name: %s", __FUNCTION__, mdbentry->display_name);
    }
    mtp_obj_write_close(mstorager);
    for (int i = 0; i < MAX_EPBULK_RDWR_FACTOR; i++) {
        mstorager->cache.woffset[i] = 0;
        mstorager->cache.idle[i] = 1;
    }
    mstorager->wcount = 0;
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    return 0;
}

int32_t mtp_obj_receive_begin(struct mtp_storager_entry_t *mstorager, struct mtp_obj_info_t *info,
                              char *srcdir)
{
    struct mtp_db_entry_t *mdbentry = NULL;
    mdbentry = (struct mtp_db_entry_t *)MTP_OBJ_ZALLOC(sizeof(struct mtp_db_entry_t));
    if (mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: memory malloc error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_db->storage, info->m_handle);
        return -1;
    }

    info->m_handle = mtp_dbentry_counter_inc(mstorager->m_db);
    mtp_dbentry_init(mdbentry, mstorager->m_db->storage, info->m_handle, info->m_parent,
                     info->m_name, srcdir, info->m_format, info->m_compressed_size,
                     info->m_date_modified, false);
    bool ret;
    ret = mtp_list_append(&mstorager->m_db->list_info, mdbentry);
    if (ret != true) {
        MTP_OBJ_FREE(mdbentry);
        MTP_TR_ERROR(0, "%s: list append error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_db->storage, info->m_handle);
        return -1;
    }

    return 0;
}

int32_t mtp_obj_receive_end(struct mtp_storager_entry_t *mstorager, uint32_t handle,
                            uint16_t format, bool success, char *path)
{
    if (success == false) {
        mtp_dbentry_remove(mstorager->m_db, handle);
        MTP_TR_ERROR(0, "%s: obj dir error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_db->storage, handle);
        return 0;
    }

    struct mtp_db_entry_t *mdbentry = NULL;
    mtp_dbentry_find(mstorager->m_db, handle, &mdbentry);
    if (mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: mdb entry error, storage:%d handle:%d",
                     __FUNCTION__, mstorager->m_db->storage, handle);
        return -1;
    }

    uint16_t dirformat = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    if (format == dirformat) {
        MTP_WRITE_LOCK(mstorager->wmutex);
        mtp_fs_stat(path, &mdbentry->last_modified, &mdbentry->object_size);
        MTP_WRITE_UNLOCK(mstorager->wmutex);
        MTP_TR_DEBUG(0, "%s: storage:%d handle:%d path:%s",
                     __FUNCTION__, mstorager->m_db->storage, handle, path);
        return 0;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    mtp_fs_stat(path, &mdbentry->last_modified, &mdbentry->object_size);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    mdbentry->scanned = true;
    return 0;
}

bool mtp_obj_info_size_check(struct mtp_storager_entry_t *mstorager, struct mtp_obj_info_t *objinfo)
{

    if (objinfo->m_compressed_size > mstorager->m_storage->m_free_space) {
        MTP_TR_ERROR(0, "%s: not space error, storage:%d fsize:%d > free:%d(mb)%d(byte)",
                     __FUNCTION__, objinfo->m_storage_id,
                     objinfo->m_compressed_size,
                     (uint32_t)(mstorager->m_storage->m_free_space / (1024 * 1024)),
                     (uint32_t)(mstorager->m_storage->m_free_space % (1024 * 1024)));
        return false;
    }

    if (objinfo->m_compressed_size > mstorager->conf->m_max_file_size
        || objinfo->m_compressed_size >= MTP_MAX_FILE_SIZE) {
        MTP_TR_ERROR(0, "%s: file size error, storage:%d fsize:%d > %d",
                     __FUNCTION__, objinfo->m_storage_id,
                     objinfo->m_compressed_size, mstorager->conf->m_max_file_size);
        return false;
    }
    return true;
}

int32_t mtp_obj_info_path_build(struct mtp_storager_entry_t *mstorager, struct mtp_obj_info_t *objinfo,
                                char *srcdir, int32_t len)
{
    if (objinfo->m_name[0] == '\0' || objinfo->m_name[0] == '/') {
        MTP_TR_ERROR(0, "%s: name empty error, storage:%d parentHandle:%d",
                     __FUNCTION__, objinfo->m_storage_id, objinfo->m_parent);
        return -1;
    }

    int32_t ret = 0;
    struct mtp_db_entry_t *mdbentry = NULL;
    if (objinfo->m_parent == MTP_PARENT_ROOT) {
        snprintf(srcdir, len - 1, "/%s", mstorager->conf->display_name);
        objinfo->m_parent = 0;
    } else {
        mtp_dbentry_find(mstorager->m_db, objinfo->m_parent, &mdbentry);
        if (mdbentry == NULL) {
            MTP_TR_ERROR(0, "%s: mdb entry error, storage:%d handle:%d",
                         __FUNCTION__, objinfo->m_storage_id, objinfo->m_parent);
            return -1;
        }
        ret = mtp_dbentry_path_get(mstorager, mdbentry, srcdir, NULL);
        if (ret != 0) {
            MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
            return -1;
        }
        if (strlen(objinfo->m_name) + strlen(srcdir) + 1 > MTP_MAX_PATH_LEN) {
            MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
            return -1;
        }
    }
    strcat(srcdir, "/");
    strcat(srcdir, objinfo->m_name);
    return 0;
}

bool mtp_obj_info_exist_check(char *path)
{
    bool exist;
    exist = mtp_fs_file_exist(path);
    if (exist == true)
        return false;
    return true;
}

int32_t mtp_obj_info_receive(struct mtp_obj_info_t *objinfo)
{
    if (objinfo->m_storage_id >= MTP_STORAGE_ID_MAX || objinfo->m_storage_id == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, objinfo->m_storage_id);
        return -1;
    }

    bool check;
    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(objinfo->m_storage_id, &mstorager);
    if (mstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, objinfo->m_storage_id);
        return -1;
    }

    check = mtp_obj_info_size_check(mstorager, objinfo);
    if (check == false) {
        MTP_TR_ERROR(0, "%s: file size error, storage:%d size:%u",
                     __FUNCTION__, objinfo->m_storage_id, objinfo->m_compressed_size);
        return -1;
    }

    char srcdir[MTP_MAX_PATH_LEN + 1] = {'\0'};
    int32_t len = MTP_MAX_PATH_LEN;
    mtp_obj_info_path_build(mstorager, objinfo, srcdir, len);
    if (srcdir[0] == '\0') {
        MTP_TR_ERROR(0, "%s: file name error, storage:%d name:%s",
                     __FUNCTION__, objinfo->m_storage_id, objinfo->m_name);
        return -1;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    check = mtp_obj_info_exist_check(srcdir);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (check == false) {
        MTP_TR_ERROR(0, "%s: path exist error, storage:%d path:%s",
                     __FUNCTION__, objinfo->m_storage_id, srcdir);
        return -1;
    }

    if (objinfo->m_format == 0)
        objinfo->m_format = mtp_format_parse(objinfo->m_name);

    int32_t ret;
    ret = mtp_obj_receive_begin(mstorager, objinfo, srcdir);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: objinfo receive error, storage:%d path:%s",
                     __FUNCTION__, objinfo->m_storage_id, srcdir);
        return -Store_Full;
    }

    uint16_t dirformat = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    if (objinfo->m_format == dirformat) {
        MTP_WRITE_LOCK(mstorager->wmutex);
        ret = mtp_fs_mkdir(srcdir);
        MTP_WRITE_UNLOCK(mstorager->wmutex);
        if (ret != 0) {
            MTP_TR_ERROR(0, "%s: fs error, storage:%d path:%s",
                         __FUNCTION__, objinfo->m_storage_id, srcdir);
            mtp_obj_receive_end(mstorager, objinfo->m_handle, dirformat, false, srcdir);
            return -1;
        }
        mtp_obj_receive_end(mstorager, objinfo->m_handle, dirformat, true, srcdir);
    } else {
#ifdef MTP_SPEED_TEST
        g_tvbegin = hal_fast_sys_timer_get();
#endif
        void *fp;
        MTP_WRITE_LOCK(mstorager->wmutex);
        fp = mtp_fs_fopen(srcdir);
        if (fp)
            mtp_fs_fclose(fp);
        MTP_WRITE_UNLOCK(mstorager->wmutex);
    }

    MTP_TR_DEBUG(0, "%s: storage:%d parHandle:%d handle:%d path:%s",
                 __FUNCTION__, objinfo->m_storage_id, objinfo->m_parent, objinfo->m_handle, srcdir);
    return objinfo->m_handle;
}

int32_t mtp_obj_info_read(uint32_t storage, uint32_t handle, struct mtp_obj_info_t *objinfo)
{
    if (handle == 0 || handle == MTP_PARENT_ROOT || storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: handle id error, storage:%d handle:%u", __FUNCTION__, storage, handle);
        return -1;
    }

    int32_t ret;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

    memset(objinfo, 0x00, sizeof(struct mtp_obj_info_t));
    objinfo->m_handle = handle;
    objinfo->m_storage_id = storage;
    objinfo->m_parent = mdbentry->parent_handle;
    objinfo->m_compressed_size = mdbentry->object_size;
    objinfo->m_date_modified = mdbentry->last_modified;
    objinfo->m_format = mdbentry->object_format;
    strcpy(objinfo->m_name, mdbentry->display_name);

    MTP_TR_DEBUG(0, "%s: storage:%d handle:%u path:%s format:%x",
                 __FUNCTION__, storage, handle, mdbentry->display_name, mdbentry->object_format);

    return 0;
}

int32_t  mtp_obj_content_partial_read(uint32_t storage, uint32_t handle,
                                      uint32_t offset, char *buff, uint32_t length)
{
    if (buff == NULL || length <= 0 || storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: param in error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    int32_t ret;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

    if (mstorager->rhandle != handle) {
        ret = mtp_obj_read_open(mstorager, mdbentry);
        if (ret == -1) {
            MTP_TR_ERROR(0, "%s: open error, name: %s", __FUNCTION__, mdbentry->display_name);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            return -1;
        }
        MTP_TR_DEBUG(0, "%s filelen=%d", __FUNCTION__, mdbentry->object_size);
#ifdef MTP_SPEED_TEST
        g_event_count++;
#endif
        mtp_thread_event_read(mstorager);
    }

content_partial_read:
    MTP_WRITE_LOCK(mstorager->wmutex);
    if (mstorager->rleftlen < length) {
        MTP_TR_DEBUG(0, "%s:%d waiting, offset=%d filelen=%d", __FUNCTION__, __LINE__, offset, mdbentry->object_size);
        mtp_pthread_cond_timedwait(mstorager);
        if (mstorager->rleftlen < length) {
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            goto content_partial_read;
        }
    }

    int32_t bufflen = 0;
    int32_t readlen = 0;
    int32_t leftlen = length;
    int32_t totallen = 0;

    MTP_TR_DEBUG(0, "read: apptotal:%d length=%d totol=%d rlen=%d", offset, length, offset + length, mstorager->rlen);

    do {
        for (int i = mstorager->cache.wiindex; i < MAX_EPBULK_RDWR_FACTOR; i++) {
            if (mstorager->cache.idle[i] != 0 || leftlen == 0) {
                break;
            }

            MTP_TR_DEBUG(0, "read idx=%d woffset[%d]=%d bufflen=%d",
                         i, i, mstorager->cache.woffset[i], mstorager->cache.wbufflen[i]);
            MTP_TR_DEBUG(0, "read before: rdret=%d rdcache=%d gaplen=%d",
                         mstorager->rlen, mstorager->rleftlen, leftlen);

            bufflen = mstorager->cache.wbufflen[i] - mstorager->cache.woffset[i];
            readlen = leftlen > bufflen ? bufflen : leftlen;
            memcpy(buff + totallen, mstorager->cache.wbuff[i] + mstorager->cache.woffset[i], readlen);
            mstorager->cache.woffset[i] += readlen;
            leftlen -= readlen;
            totallen += readlen;
            mstorager->rlen += readlen;
            mstorager->rleftlen -= readlen;

            MTP_TR_DEBUG(0, "read after: rdret=%d rdcache=%d needleft=%d rdlen=%d",
                         mstorager->rlen, mstorager->rleftlen, leftlen, readlen);
            MTP_TR_DEBUG(0, "woffset[%d]=%d bufflen=%d idle=%d",
                         i, mstorager->cache.woffset[i], mstorager->cache.wbufflen[i] - mstorager->cache.woffset[i],
                         mstorager->cache.idle[i]);

            if (mstorager->cache.woffset[i] == mstorager->cache.wbufflen[i]) {
                mstorager->wcount--;
                mstorager->cache.idle[i] = 1;
                mstorager->cache.wiindex = (i + 1 == MAX_EPBULK_RDWR_FACTOR) ? 0 : (i + 1);
                mstorager->cache.woffset[i] = 0;
                break;
            }
        }
    } while (leftlen != 0);


    if (mstorager->doio == 0 && mstorager->wmdbentry->object_size != mstorager->wlen && mstorager->wcount > 0) {
        mstorager->doio = 1;
        mtp_thread_event_read(mstorager);
#ifdef MTP_SPEED_TEST
        g_event_count++;
#endif
    }

    if (mstorager->wmdbentry->object_size == mstorager->rlen) {
        mtp_obj_read_close(mstorager);
    }

    MTP_WRITE_UNLOCK(mstorager->wmutex);
    return length;
}

int32_t mtp_obj_move(uint32_t storage, uint32_t handle, uint32_t parent, uint16_t format)
{
    MTP_TR_ERROR(0, "%s: not support, storage:%d", __FUNCTION__, storage);
    return -1;

    if (handle == 0 || handle == MTP_PARENT_ROOT) {
        MTP_TR_ERROR(0, "%s: handle id error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }
    if (storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: storage id error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    if (parent == MTP_PARENT_ROOT) {
        parent = 0;
    }

    struct mtp_storager_entry_t *mstorager = NULL;
    mtp_storage_entry_get(storage, &mstorager);
    if (mstorager == NULL) {
        MTP_TR_ERROR(0, "%s: storager entry error, storage:%d", __FUNCTION__, storage);
        return -1;
    }

    struct mtp_db_entry_t *self_mdbentry = NULL;
    mtp_dbentry_find(mstorager->m_db, handle, &self_mdbentry);
    if (self_mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: dbentry find error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    if (self_mdbentry->parent_handle == parent) {
        MTP_TR_INFO(0, "%s: same dir error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return 0;
    }

    struct mtp_db_entry_t *par_mdbentry = NULL;
    mtp_dbentry_find(mstorager->m_db, parent, &par_mdbentry);
    if (par_mdbentry == NULL) {
        MTP_TR_ERROR(0, "%s: dbentry find error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    uint16_t dirformat = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    if (par_mdbentry->object_format != dirformat) {
        MTP_TR_ERROR(0, "%s: file format error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    int32_t ret;
    bool exist;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};
    char scrpath[MTP_MAX_PATH_LEN + 1] = {'\0'};
    ret = mtp_dbentry_path_get(mstorager, self_mdbentry, scrpath, path);
    if (ret != 0) {
        return -1;
    }

    if (strlen(path) + strlen(self_mdbentry->display_name) + 1 > MTP_MAX_PATH_LEN) {
        MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
        return -1;
    }

    strcat(path, "/");
    strcat(path, self_mdbentry->display_name);
    MTP_WRITE_LOCK(mstorager->wmutex);
    exist = mtp_fs_file_exist(path);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (exist == true) {
        MTP_TR_ERROR(0, "%s: file exist error, storage:%d path:%s", __FUNCTION__, storage, path);
        return -1;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    ret = mtp_fs_rename(scrpath, path);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: fs error, storage:%d oldPath:%s->newPath:%s",
                     __FUNCTION__, storage, scrpath, path);
        return -1;
    }

    self_mdbentry->parent_handle = parent;
    MTP_TR_DEBUG(0, "%s: storage:%d handle:%d oldPath:%s->newPath:%s",
                 __FUNCTION__, storage, self_mdbentry->self_handle, scrpath, path);
    return 0;
}

int32_t mtp_obj_remove(uint32_t storage, uint32_t handle)
{
    if (handle == MTP_PARENT_ROOT || handle == 0 || storage >= MTP_STORAGE_ID_MAX || storage == 0) {
        MTP_TR_ERROR(0, "%s: handle error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    int32_t ret;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;
    char path[MTP_MAX_PATH_LEN + 1] = {'\0'};

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    if (mstorager->wcount != 0) {
        mtp_pthread_cond_timedwait(mstorager);
        if (mstorager->wcount != 0) {
            MTP_TR_ERROR(0, "%s: wait error, name: %s", __FUNCTION__, mdbentry->display_name);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            return -1;
        }
    }

    ret = mtp_dbentry_path_get(mstorager, mdbentry, path, NULL);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: path error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        MTP_WRITE_UNLOCK(mstorager->wmutex);
        return -1;
    }

    MTP_TR_DEBUG(0, "%s: remove brfore: %d", __FUNCTION__, mtp_list_length(&mstorager->m_db->list_info));
    uint16_t format = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    if (mdbentry->object_format == format) {
        int32_t subnum = 0;
        subnum = mtp_dbentry_find_child_num(mstorager->m_db, storage, handle, 0);
        if(subnum > 0) {
            MTP_TR_ERROR(0, "%s: The dir has sub dir or file, can not remove. num=%d", __FUNCTION__, subnum);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            return -1;
        }
    }
    mtp_dbentry_current_set(NULL);
    mtp_list_remove(&mstorager->m_db->list_info, mdbentry);
    MTP_TR_DEBUG(0, "%s: remove-handle:%d path=%s", __FUNCTION__, handle, path);
    MTP_TR_DEBUG(0, "%s: remove end: %d", __FUNCTION__, mtp_list_length(&mstorager->m_db->list_info));

    ret = mtp_fs_remove(path);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: fs error, storage:%d handle:%d path:%s",
                     __FUNCTION__, storage, handle, path);
        MTP_WRITE_UNLOCK(mstorager->wmutex);
        return -1;
    }

    MTP_TR_DEBUG(0, "%s: storage:%d handle:%d path:%s", __FUNCTION__, storage, handle, path);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    return 0;
}

int32_t mtp_obj_truncate(uint32_t storage, uint32_t handle)
{
    return 0;
}

static int32_t mtp_obj_rename_proc(struct mtp_storager_entry_t *mstorager, struct mtp_db_entry_t *mdbentry,
                                   char *name, uint16_t dirformat)
{
    int32_t ret;
    char newname[MTP_MAX_PATH_LEN] = {'\0'};
    char path[MTP_MAX_PATH_LEN + 1] = {0};
    ret = mtp_dbentry_path_get(mstorager, mdbentry, path, newname);
    if (ret != 0) {
        return -1;
    }

    if (strlen(newname) + strlen(name) + 1 > MTP_MAX_PATH_LEN) {
        MTP_TR_ERROR(0, "%s: path too long error MAX:%d", __FUNCTION__, MTP_MAX_PATH_LEN);
        return -1;
    }

    bool exist;
    strcat(newname, "/");
    strcat(newname, name);
    MTP_WRITE_LOCK(mstorager->wmutex);
    exist = mtp_fs_file_exist(newname);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (exist == true) {
        MTP_TR_ERROR(0, "%s: file exist error, path:%s", __FUNCTION__, name);
        return -1;
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    ret = mtp_fs_rename(path, newname);
    MTP_WRITE_UNLOCK(mstorager->wmutex);
    if (ret != 0) {
        MTP_TR_ERROR(0, "%s: rename error, old:%s->Path:%s", __FUNCTION__, path, newname);
        return -1;
    }

    if (mdbentry->object_format != dirformat) {
        mdbentry->object_format = mtp_format_parse(name);
    }

    MTP_TR_DEBUG(0, "%s: storage:%d handle:%d oldName:%s->newName:%s",
                 __FUNCTION__, mdbentry->storage_id, mdbentry->self_handle, mdbentry->display_name, name);
    MTP_TR_DEBUG(0, "oldPath:%s->newPath:%s", path, newname);
    memset(mdbentry->display_name, 0x00, sizeof(mdbentry->display_name));
    strcpy(mdbentry->display_name, name);
    return 0;
}

int32_t mtp_obj_rename(uint32_t storage, uint32_t handle, char *name)
{
    if (name == NULL || strlen(name) >= MTP_MAX_NAME_LEN) {
        MTP_TR_ERROR(0, "%s: name error, storage:%d handle:%d", __FUNCTION__, storage, handle);
        return -1;
    }

    int32_t ret;
    uint16_t dirformat;
    struct mtp_db_entry_t *mdbentry = NULL;
    struct mtp_storager_entry_t *mstorager = NULL;

    ret = mtp_obj_mgr_handle(storage, handle, &mstorager, &mdbentry);
    if (ret == -1) {
        return -1;
    }

    dirformat = mtp_format_get(MTP_FORMAT_ASSOCIATION);
    ret = mtp_obj_rename_proc(mstorager, mdbentry, name, dirformat);
    if (ret != 0) {
        return -1;
    }
    return 0;
}

void mtp_obj_write_entry(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    int32_t last = 0;
    int32_t count = 0;

#ifdef MTP_SPEED_TEST
    uint32_t starttime, endtime;
    starttime = hal_fast_sys_timer_get();
#endif

    do {
        count = 0;
        last = 0;
        for (int  i = mstorager->cache.woindex; i < MAX_EPBULK_RDWR_FACTOR; i++) {
            if (mstorager->cache.idle[i] == 1) {
                break;
            }
            ret = mstorager->cache.wbufflen[i];
            ret = mtp_fs_fwrite(mstorager->wfp, mstorager->cache.wbuff[i],
                                mstorager->wlen, mstorager->cache.wbufflen[i]);
            ASSERT(ret == mstorager->cache.wbufflen[i], "write error")
            mstorager->wlen += mstorager->cache.wbufflen[i];
            MTP_TR_DEBUG(0, "mtp_obj_write index=%d len=%d wlen=%d file=%d",
                         i, mstorager->cache.wbufflen[i], mstorager->wlen, mstorager->wmdbentry->object_size);
            MTP_WRITE_LOCK(mstorager->wmutex);
            mstorager->wcount--;
            mstorager->cache.idle[i] = 1;
            mtp_pthread_cond_signal(mstorager);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
            last = i;
            count++;
#ifdef MTP_SPEED_TEST
            g_doio_count++;
#endif
        }
        if (count != 0) {
            if ((last + 1) == MAX_EPBULK_RDWR_FACTOR)
                mstorager->cache.woindex = 0;
            else
                mstorager->cache.woindex = last + 1;
        }
        MTP_TR_DEBUG(0, "mstorager->wcount=%d woindex=%d", mstorager->wcount, mstorager->cache.woindex);
    } while (mstorager->wmdbentry->object_size != mstorager->wlen && mstorager->wcount > 0);

#ifdef MTP_SPEED_TEST
    endtime = hal_fast_sys_timer_get();
    g_doio_us = g_doio_us + FAST_TICKS_TO_US(endtime - starttime);
#endif

    if (mstorager->wmdbentry->object_size == mstorager->wlen) {
        mtp_obj_write_close(mstorager);
    }

    MTP_WRITE_LOCK(mstorager->wmutex);
    mstorager->doio = 0;
    MTP_WRITE_UNLOCK(mstorager->wmutex);
}

void mtp_obj_read_entry(struct mtp_storager_entry_t *mstorager)
{
    int32_t ret;
    int32_t readlen = 0;
    int32_t leftlen = 0;

#ifdef MTP_SPEED_TEST
    uint32_t starttime, endtime;
    starttime = hal_fast_sys_timer_get();
#endif

    do {
        for (int  i = mstorager->cache.woindex; i < MAX_EPBULK_RDWR_FACTOR; i++) {
            if (mstorager->cache.idle[i] == 0) {
                break;
            }
            ret = mstorager->cache.wbufflen[i];
            leftlen = mstorager->wmdbentry->object_size - mstorager->wlen;
            readlen = leftlen > MAX_EPBULK_RDWR_SIZE ? MAX_EPBULK_RDWR_SIZE : leftlen;
            if (readlen == 0) {
                break;
            }
            ret = mtp_fs_fread(mstorager->rfp, mstorager->cache.wbuff[i],
                               mstorager->wlen, readlen);
            ASSERT(ret == readlen, "mtp_obj_read index=%d len=%d wlen=%d file=%d rleftlen=%d wcount=%d readlen=%d",
                   i, mstorager->cache.wbufflen[i], mstorager->wlen, mstorager->wmdbentry->object_size,
                   mstorager->rleftlen, mstorager->wcount, readlen);
            MTP_WRITE_LOCK(mstorager->wmutex);
            mstorager->cache.wbufflen[i] = readlen;
            mstorager->wlen += readlen;
            mstorager->rleftlen += readlen;
            mstorager->wcount++;
            mstorager->cache.idle[i] = 0;
            mstorager->cache.woindex = (i + 1 == MAX_EPBULK_RDWR_FACTOR) ? 0 : (i + 1);
            mtp_pthread_cond_signal(mstorager);
            MTP_WRITE_UNLOCK(mstorager->wmutex);
#ifdef MTP_SPEED_TEST
            g_doio_count++;
#endif
            MTP_TR_DEBUG(0, "mtp_obj_read index=%d len=%d wlen=%d file=%d rleftlen=%d wcount=%d",
                         i, mstorager->cache.wbufflen[i], mstorager->wlen, mstorager->wmdbentry->object_size,
                         mstorager->rleftlen, mstorager->wcount);
        }
    } while (mstorager->wmdbentry->object_size != mstorager->wlen && mstorager->wcount != MAX_EPBULK_RDWR_FACTOR);

#ifdef MTP_SPEED_TEST
    endtime = hal_fast_sys_timer_get();
    g_doio_us = g_doio_us + FAST_TICKS_TO_US(endtime - starttime);
#endif

    MTP_WRITE_LOCK(mstorager->wmutex);
    mstorager->doio = 0;
    MTP_WRITE_UNLOCK(mstorager->wmutex);
}

void usb_mtp_thread_dio_entry(void const *argument)
{
    struct mtp_write_message_t *pmsg;
    struct mtp_storager_entry_t *mstorager;
    uint32_t msg;

    //MTP_TR_INFO(0, "CPU freq: %u", hal_sys_timer_calc_cpu_freq(5, 0));
    while (1) {
        msg = MTP_WRITE_MSGQUE_GET((void *)argument);
        pmsg = (struct mtp_write_message_t *)&msg;
        mstorager = NULL;
        mtp_storage_entry_get(pmsg->storageid, &mstorager);
        if (mstorager == NULL) {
            MTP_TR_ERROR(0, "%s error msg!!!!!!!!!\n", __func__);
            continue;
        }
        switch (pmsg->msgid) {
            case MTP_STORAGE_EV_WRITE:
                mtp_obj_write_entry(mstorager);
                break;
            case MTP_STORAGE_EV_READ:
                mtp_obj_read_entry(mstorager);
                break;
            default:
                MTP_TR_ERROR(0, "%s not handle case %d!!!!!!!!!\n", __func__, msg);
                break;
        }
    }
}

