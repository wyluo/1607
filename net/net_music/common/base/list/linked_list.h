/*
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
 *
 * Date: 2024-05-06
 */

#ifndef __LINKED_LIST_H__
#define __LINKED_LIST_H__

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Create a list instance.
 * @param name list name.
 * @return list instance.
 */
void *linked_list_open(char* name);

/**
 * @brief Distroy a list instance.
 * @param list_handle list instance.
 */
void linked_list_close(void *list_handle);

/**
 * @brief Whether the list is empty or not
 * @param list_handle list instance.
 * @return 1 is empty, 0 not empty.
 */
int linked_list_is_empty(void *list_handle);

/**
 * @brief Get list count.
 * @param list_handle list instance.
 * @return list count. value >= 0.
 */
int linked_list_count(void *list_handle);

/**
 * @brief Insert data into the list header
 * @param list_handle list instance.
 * @param buffer user data.
 * @param len length of user data.
 * @return current user data instance.
 */
void *linked_list_add(void *list_handle, void *buffer, int len);

/**
 * @brief Get a data instance from the list header.
 * @param list_handle list instance.
 * @param buffer [out]:user data, this is point a memory.
 * @param len [out]:length of user data.
 * @return current user data instance.
 */
void *linked_list_first(void *list_handle, void **buffer, int *len);

/**
 * @brief Get a data instance from the end of the list
 * @param list_handle list instance.
 * @param buffer [out]:user data, this is point a memory.
 * @param len [out]:length of user data.
 * @return current user data instance.
 */
void *linked_list_last(void *list_handle, void **buffer, int *len);

/**
 * @brief Remove the corresponding instance from the list instance
 * @param list_handle list instance.
 * @param item current user data node.
 */
void linked_list_del(void *list_handle, void *item);

/**
 * @brief Find the corresponding instance from the list instances and modify the contents of the instance
 * @param list_handle list instance.
 * @param item current user data node.
 * @param buffer replace data instance content.
 * @param len new data length.
 * @return 0:success. -1:failed.
 */
int linked_list_modify(void *list_handle, void *item, void *buffer, int len);

/**
 * @brief do something. process user data ?
 * @param item current user data node.
 * @param buffer user data.
 * @param len user data length.
 * @return 0:success. -1:failed inner will delete current node.
 * @attention Do not call linked_list_xxx api. !!!
 */
typedef int (*linked_list_iter_cb_t)(void *item, void *buffer, int len, void *user_data);

/**
 * @brief Iterate through the list instance and do some processing via callbacks.
 * @param list_handle list instance.
 * @param cb linked_list_iter_cb_t.
 * @param user_data user private data.
 */
void linked_list_foreach(void *list_handle, linked_list_iter_cb_t cb, void *user_data);

/**
 * @brief do something. process user data ?
 * @param item current user data node.
 * @param buffer user data.
 * @param len user data length.
 * @return 1:success. other fail.
 * @attention Do not call linked_list_xxx api. !!!
 */
typedef int (*linked_list_match_cb_t)(void *item, void *buffer, int len, void *condtion, void *user_data);

/**
 * @brief Find content by condition.
 * @param list_handle list instance.
 * @param cb callback function.
 * @param condtion Parameters required by the callback function.
 * @param user_data Private data needed for callback functions.
 * @return Matching content.
 */
void *linked_list_search(void *list_handle, linked_list_match_cb_t cb, void *condtion, void *user_data);

/**
 * @brief Get data information from item
 * @param item data node.
 * @param buffer Mapped item data address.
 * @param len length of data.
 * @return 0:succes, -1:failed.
 * @attention Do not free !!!
 */
int linked_list_item_get_content(void *item, void **buffer, int *len);

#ifdef __cplusplus
}
#endif

#endif /* __LINKED_LIST_H__ */
