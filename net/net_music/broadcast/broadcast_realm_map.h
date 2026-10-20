#ifndef _BROADCAST_REALM_MAP_H_
#define _BROADCAST_REALM_MAP_H_

#include "broadcast.h"
#include "posix_porting.h"

#define REAM_ITEM_MAX_COUNT  1
#define URI_ITEM_MAX_COUNT 32
#define CB_ITEM_MAX_COUNT 32
#define BROADCAST_NAME_MAX 64

typedef struct {
    uint8_t used;
    broadcast_event_callback_t callback;
    void* userdata;
} broadcast_cb_t;

typedef struct {
    uint8_t used;
    uint8_t cb_num;
    char name[BROADCAST_NAME_MAX];
    broadcast_cb_t cb[CB_ITEM_MAX_COUNT];
} broadcast_uri_item_t;

typedef struct {
    uint8_t used;
    char name[BROADCAST_NAME_MAX];
    broadcast_uri_item_t uri[URI_ITEM_MAX_COUNT];
} broadcast_realm_item_t;

typedef struct {
    broadcast_realm_item_t realm[REAM_ITEM_MAX_COUNT];
    pthread_mutex_t mutex;
} broadcast_ctx_t;

broadcast_uri_item_t* find_uri_item_by_name(broadcast_realm_item_t* realm, const char* name);
broadcast_cb_t* find_no_used_cb(broadcast_ctx_t* ctx, const char* realm, const char* uri);
broadcast_realm_item_t* find_realm_item_by_name(broadcast_ctx_t* ctx, const char* name);
int find_uri_and_cb_by_uri_callback(broadcast_realm_item_t* realm_item, const char* uri, broadcast_event_callback_t callback, broadcast_uri_item_t** broadcast_uri_item, broadcast_cb_t** cb);
broadcast_realm_item_t* add_realm_item(broadcast_ctx_t* ctx, const char* realm);
broadcast_uri_item_t* add_uri_item(broadcast_realm_item_t* realm_item, const char* uri);
int delete_uri_and_cb(broadcast_uri_item_t* uri_item, broadcast_cb_t* cb);

#endif //_BROADCAST_REALM_MAP_H_

