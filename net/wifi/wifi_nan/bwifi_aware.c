/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include <stdio.h>
#include <stdlib.h>
#include "hal_trace.h"
#include "net_list.h"
#include "net_random.h"
#include "net_debug.h"
#include "bwifi_nan_interface.h"
#include "bwifi_aware.h"

/* Local state mask */
#define BWA_INIT_DONE                   BIT(0)
#define BWA_ENABLE_DONE                 BIT(1)
#define BWA_DISABLE_DONE                BIT(2)
#define BWA_SUBSCRIBE                   BIT(3)
#define BWA_PUBLISH                     BIT(4)

/* Peer state mask */
#define BWA_PAIRING_PROG                BIT(5)
#define BWA_DATAPATH_PROG               BIT(6)
#define BWA_BOOTSTRAPPING               BIT(7)
#define BWA_BOOTSTRAPPING_DONE          BIT(8)
#define BWA_PAIRING_SETUP               BIT(9)
#define BWA_PAIRING_SETUP_DONE          BIT(10)
#define BWA_PAIRING_VERIFICATION        BIT(11)
#define BWA_PAIRING_VERIFICATION_DONE   BIT(12)
#define BWA_DATAPATH_CONNECT            BIT(13)
#define BWA_DATAPATH_CONNECT_DONE       BIT(14)
#define BWA_DATAPATH_DISCONN            BIT(15)
#define BWA_DATAPATH_DISCONN_DONE       BIT(16)

typedef uint32_t bwa_state_t;

#define BWA_PMKID_SIZE                  (BWIFI_NAN_PMKID_SIZE)
#define BWA_HOST_TRANSPORT_PORT_BASE    (50200)
#define BWA_VIEW_TRANSPORT_PORT_BASE    (50600)

struct bwa_peer
{
    struct dlist list;

    uint8_t nmi[ETH_ALEN];
    int srv_ins_id;
    bool paired;
    struct bwifi_nan_identify_resolution_attr nira;

    int bp_ins_id;
    int pairing_ins_id;
    char pin_code[BWA_PIN_CODE_MAX_SIZE];
    uint8_t pmkid[BWA_PMKID_SIZE];

    int datapath_ins_id;
    enum bwa_transport_protocol protocol;
    uint16_t port;
    bool connected;
    uint8_t ndi[ETH_ALEN];

    bwa_state_t state;
};

struct bwa_local
{
    enum bwa_role role;
    enum bwa_transport_protocol protocol;
    uint16_t port;
    bool user_set_port;
    struct bwa_event event;
    struct dlist peers;
    int srv_ins_id;
    bwa_state_t state;
};

static struct bwa_local bwa_local;

#ifdef NAN_INFO_IN_FLASH
void wifi_section_init(void);
void wifi_section_flash_flush(void);
int wifi_section_nan_get_size(int *size);
int wifi_section_nan_set_info(uint8_t *info, uint32_t info_len);
int wifi_section_nan_get_info(uint8_t *buff, uint32_t len, uint32_t *used);

struct bwa_nan_storage_file
{
    uint8_t *data;
    uint32_t size;
};

static int bwa_storage_ops_open(const char *path, void **handle, uint32_t *size)
{
    struct bwa_nan_storage_file *file;
    int section_size = 0;

    if (!path || !handle || !size) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }

    /* The wifi_section backend hosts the single "nan_storage" logical file. */
    if (strncmp(path, "nan_storage", strlen("nan_storage")) != 0) {
        TRACE(0, "%s unsupported path %s", __func__, path);
        return -1;
    }

    wifi_section_init();
    if (wifi_section_nan_get_size(&section_size) || section_size <= 0) {
        TRACE(0, "%s get section size error", __func__);
        return -1;
    }

    file = malloc(sizeof(struct bwa_nan_storage_file));
    if (!file) {
        TRACE(0, "%s file alloc error", __func__);
        return -1;
    }
    file->data = malloc(section_size);
    if (!file->data) {
        TRACE(0, "%s file data alloc error", __func__);
        free(file);
        return -1;
    }
    /* Snapshot the current section content into the file buffer. */
    memset(file->data, 0, section_size);
    if (wifi_section_nan_get_info(file->data, section_size, NULL)) {
        TRACE(0, "%s get info error", __func__);
        free(file->data);
        free(file);
        return -1;
    }
    file->size = section_size;
    *handle = file;
    *size = file->size;
    return 0;
}

static int bwa_storage_ops_read(void *handle, uint8_t *buff, uint32_t len, uint32_t *rd)
{
    struct bwa_nan_storage_file *file = (struct bwa_nan_storage_file *)handle;

    if (!file || !buff || !rd) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }
    *rd = 0;
    if (len > file->size) {
        TRACE(0, "%s len %u exceeds file size %u", __func__, len, file->size);
        return -1;
    }
    memcpy(buff, file->data, len);
    *rd = len;
    return 0;
}

static int bwa_storage_ops_write(void *handle, const uint8_t *buff, uint32_t len, uint32_t *wr)
{
    struct bwa_nan_storage_file *file = (struct bwa_nan_storage_file *)handle;

    if (!file || !buff || !wr) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }
    *wr = 0;
    if (len > file->size) {
        TRACE(0, "%s len %u exceeds file size %u", __func__, len, file->size);
        return -1;
    }
    memset(file->data, 0, file->size);
    memcpy(file->data, buff, len);

    *wr = len;
    return 0;
}

static int bwa_storage_ops_flush(void *handle)
{
    struct bwa_nan_storage_file *file = (struct bwa_nan_storage_file *)handle;

    if (!file) {
        TRACE(0, "%s handle NULL error", __func__);
        return -1;
    }
    if (wifi_section_nan_set_info(file->data, file->size)) {
        TRACE(0, "%s set info error", __func__);
        return -1;
    }
    wifi_section_flash_flush();
    return 0;
}

static int bwa_storage_ops_close(void *handle)
{
    struct bwa_nan_storage_file *file = (struct bwa_nan_storage_file *)handle;

    if (!file) {
        TRACE(0, "%s handle NULL error", __func__);
        return -1;
    }
    free(file->data);
    free(file);
    return 0;
}

static struct bwifi_nan_storage_ops bwa_default_storage_ops = {
    .open = bwa_storage_ops_open,
    .read = bwa_storage_ops_read,
    .write = bwa_storage_ops_write,
    .flush = bwa_storage_ops_flush,
    .close = bwa_storage_ops_close,
};
#endif

__attribute__((unused)) static void bwa_peer_dump(struct bwa_peer *peer)
{
    if (!peer)
        return;

    TRACE(0, "bwa_peer role %s", bwa_local.role == BWA_INITIATOR ? "Responder" : "Initiator");
    TRACE(0, "bwa_peer NMI " MACSTR, MAC2STR(peer->nmi));
    TRACE(0, "bwa_peer state 0x%0x", peer->state);
    TRACE(0, "bwa_peer paired %d", peer->paired);
    TRACE(0, "bwa_peer connected %d", peer->connected);
    TRACE(0, "bwa_peer srv_ins_id %d", peer->srv_ins_id);
    TRACE(0, "bwa_peer bp_ins_id %d", peer->bp_ins_id);
    TRACE(0, "bwa_peer pairing_ins_id %d", peer->pairing_ins_id);
    TRACE(0, "bwa_peer datapath_ins_id %d", peer->datapath_ins_id);
    TRACE(0, "bwa_peer port %d", peer->port);
    TRACE(0, "bwa_peer protocol %d", peer->protocol);
    TRACE(0, "bwa_peer NDI " MACSTR, MAC2STR(peer->ndi));
    TRACE(0, "bwa_peer nira nonce");
    DUMP8("0x%02x ", peer->nira.nonce, BWIFI_NIRA_NONCE_SIZE);
    TRACE(0, "bwa_peer nira tag");
    DUMP8("0x%02x ", peer->nira.tag, BWIFI_NIRA_TAG_SIZE);
    TRACE(0, "bwa_peer pmkid");
    DUMP8("0x%02x ", peer->pmkid, BWA_PMKID_SIZE);
    TRACE(0, "bwa_peer pin_code [%s]", peer->pin_code);
}

static uint32_t bwa_gen_sdea_ssi(const char *pairing_name, const char *vendor_name, const char *model_name, uint8_t **ssi_content)
{
    uint32_t offset = 0;
    uint8_t ios_default_content[6] = { 0xdd, 0x03, 0x00, 0x00, 0x17, 0xf2 };
    const char *key_pairing_name = "pairingName=";
    const char *key_vendor_name = "vendorName=";
    const char *key_model_name = "modelName=";

    uint32_t pairing_name_len = strlen(key_pairing_name) + strlen(pairing_name);
    uint32_t vendor_name_len = strlen(key_vendor_name) + strlen(vendor_name);
    uint32_t model_name_len = strlen(key_model_name) + strlen(model_name);
    uint32_t ssi_len = 12 + pairing_name_len + vendor_name_len + model_name_len;
    uint8_t *ssi = malloc(ssi_len);
    if (!ssi) {
        TRACE(0, "%s ssi alloc error", __func__);
        *ssi_content = NULL;
        return 0;
    }
    memset(ssi, 0, ssi_len);
    memcpy(ssi + offset, ios_default_content, 6);
    offset += 6;

    ssi[offset] = 0x04;
    offset += 1;

    ssi[offset] = pairing_name_len + vendor_name_len + model_name_len + 3;
    offset += 1;

    ssi[offset] = 0;
    offset += 1;

    ssi[offset] = pairing_name_len;
    offset += 1;
    memcpy(ssi + offset, key_pairing_name, strlen(key_pairing_name));
    offset += strlen(key_pairing_name);
    memcpy(ssi + offset, pairing_name, strlen(pairing_name));
    offset += strlen(pairing_name);

    ssi[offset] = vendor_name_len;
    offset += 1;
    memcpy(ssi + offset, key_vendor_name, strlen(key_vendor_name));
    offset += strlen(key_vendor_name);
    memcpy(ssi + offset, vendor_name, strlen(vendor_name));
    offset += strlen(vendor_name);

    ssi[offset] = model_name_len;
    offset += 1;
    memcpy(ssi + offset, key_model_name, strlen(key_model_name));
    offset += strlen(key_model_name);
    memcpy(ssi + offset, model_name, strlen(model_name));
    offset += strlen(model_name);

    *ssi_content = ssi;
    return ssi_len;
}

static void bwa_rel_sdea_ssi(uint8_t *ssi)
{
    if (ssi) {
        free(ssi);
    }
}

static void bwa_gen_pin_code(char *pin_code)
{
    uint8_t i;
    uint8_t random[BWA_PIN_CODE_LEN];
    get_random_bytes(random, BWA_PIN_CODE_LEN);
    for (i = 0; i < BWA_PIN_CODE_LEN; i++) {
        pin_code[i] = (random[i] % 10) + '0';
    }
}

static enum bwifi_nan_transport_protocol bwa_protocol_to_bwifi_protocol(enum bwa_transport_protocol protocol)
{
    if (protocol == BWA_TRANSPORT_TCP)
        return BWIFI_NAN_TRANSPORT_PROTO_TCP;

    if (protocol == BWA_TRANSPORT_UDP)
        return BWIFI_NAN_TRANSPORT_PROTO_UDP;

    return BWIFI_NAN_TRANSPORT_PROTO_NOT_SET;
}

static enum bwa_transport_protocol bwifi_protocol_to_bwa_protocol(enum bwifi_nan_transport_protocol protocol)
{
    if (protocol == BWIFI_NAN_TRANSPORT_PROTO_TCP)
        return BWA_TRANSPORT_TCP;

    if (protocol == BWIFI_NAN_TRANSPORT_PROTO_UDP)
        return BWA_TRANSPORT_UDP;

    return 0;
}

static uint16_t bwa_gen_transport_port(enum bwa_role role)
{
    uint8_t random;
    uint16_t port = 0;

    if (bwa_local.user_set_port) {
        return bwa_local.port;
    }

    if (role == BWA_RESPONDER) {
        port = BWA_HOST_TRANSPORT_PORT_BASE;
    }
    if (role == BWA_INITIATOR) {
        port = BWA_VIEW_TRANSPORT_PORT_BASE;
    }
    get_random_bytes(&random, 1);
    port += random;
    return port;
}

static struct bwa_peer *bwa_get_peer_by_nmi(uint8_t *nmi)
{
    struct bwa_peer *iter = NULL, *peer = NULL;

    if (!nmi)
        return NULL;
    dlist_for_each_entry(iter, &bwa_local.peers, struct bwa_peer, list)
    {
        if (memcmp(iter->nmi, nmi, ETH_ALEN) == 0) {
            peer = iter;
            break;
        }
    }
    return peer;
}

static struct bwa_peer *bwa_get_peer_by_bp_ins_id(int id)
{
    struct bwa_peer *iter = NULL, *peer = NULL;

    dlist_for_each_entry(iter, &bwa_local.peers, struct bwa_peer, list)
    {
        if (iter->bp_ins_id == id) {
            peer = iter;
            break;
        }
    }
    return peer;
}

static struct bwa_peer *bwa_get_peer_by_pairing_ins_id(int id)
{
    struct bwa_peer *iter = NULL, *peer = NULL;

    dlist_for_each_entry(iter, &bwa_local.peers, struct bwa_peer, list)
    {
        if (iter->pairing_ins_id == id) {
            peer = iter;
            break;
        }
    }
    return peer;
}

static struct bwa_peer *bwa_get_peer_by_datapath_ins_id(int id)
{
    struct bwa_peer *iter = NULL, *peer = NULL;

    dlist_for_each_entry(iter, &bwa_local.peers, struct bwa_peer, list)
    {
        if (iter->datapath_ins_id == id) {
            peer = iter;
            break;
        }
    }
    return peer;
}

static int bwa_state_transit_check(bwa_state_t checked_state, bwa_state_t transit_state)
{
    bwa_state_t must_set = 0;
    bwa_state_t not_allow = 0;

    switch (transit_state) {
        case BWA_BOOTSTRAPPING:
            not_allow |= (BWA_DATAPATH_PROG);
            break;
        case BWA_BOOTSTRAPPING_DONE:
            must_set |= (BWA_PAIRING_PROG | BWA_BOOTSTRAPPING);
            not_allow |= (BWA_DATAPATH_PROG);
            break;
        case BWA_PAIRING_SETUP:
            must_set |= (BWA_PAIRING_PROG | BWA_BOOTSTRAPPING_DONE);
            not_allow |= (BWA_DATAPATH_PROG);
            break;
        case BWA_PAIRING_SETUP_DONE:
            must_set |= (BWA_PAIRING_PROG | BWA_PAIRING_SETUP);
            not_allow |= (BWA_DATAPATH_PROG);
            break;
        case BWA_PAIRING_VERIFICATION:
            not_allow |= (BWA_PAIRING_PROG);
            break;
        case BWA_PAIRING_VERIFICATION_DONE:
            must_set |= (BWA_DATAPATH_PROG | BWA_PAIRING_VERIFICATION);
            not_allow |= (BWA_PAIRING_PROG);
            break;
        case BWA_DATAPATH_CONNECT:
            if (checked_state & BWA_PAIRING_PROG) {
                must_set |= (BWA_PAIRING_SETUP_DONE);
            } else if (checked_state & BWA_DATAPATH_PROG) {
                must_set |= (BWA_PAIRING_VERIFICATION_DONE);
            } else {
                must_set = 0xFFFFFFFF;
            }
            break;
        case BWA_DATAPATH_CONNECT_DONE:
            must_set |= (BWA_DATAPATH_CONNECT);
            break;
        case BWA_DATAPATH_DISCONN:
            must_set |= (BWA_DATAPATH_CONNECT_DONE);
            break;
        case BWA_DATAPATH_DISCONN_DONE:
            break;
        default:
            break;
    }

    if (must_set && (checked_state & must_set) != must_set) {
        TRACE(0, "%s transit 0x%0x, checked 0x%0x, must_set 0x%0x", __func__, transit_state,
            checked_state, must_set);
        return -1;
    }
    if (not_allow && (checked_state & not_allow)) {
        TRACE(0, "%s transit 0x%0x, checked 0x%0x, not_allow 0x%0x", __func__, transit_state,
            checked_state, not_allow);
        return -1;
    }

    return 0;
}

static int bwa_pairing_prog_initiator_bp_req(struct bwa_peer *peer)
{
    struct bwifi_nan_bootstrapping_req_cfg bp_req;
    uint8_t *sdea_ssi = NULL;
    uint32_t sdea_ssi_len = 0;

    if (bwa_state_transit_check(peer->state, BWA_BOOTSTRAPPING)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    memset(&bp_req, 0, sizeof(struct bwifi_nan_bootstrapping_req_cfg));
    bp_req.local_srv_ins_id = bwa_local.srv_ins_id;
    bp_req.peer_srv_ins_id = peer->srv_ins_id;
    memcpy(bp_req.peer_nmi, peer->nmi, ETH_ALEN);
    bp_req.bp_method = BWIFI_NAN_KEYPAD_PIN_CODE_ONLY;
    sdea_ssi_len = bwa_gen_sdea_ssi("BES Wi-Fi Aware device", "BES", "BES", &sdea_ssi);
    if (sdea_ssi && sdea_ssi_len) {
        if (sdea_ssi_len > sizeof(bp_req.ssi.sdea_ssi))
            sdea_ssi_len = sizeof(bp_req.ssi.sdea_ssi);
        memcpy(bp_req.ssi.sdea_ssi, sdea_ssi, sdea_ssi_len);
        bp_req.ssi.sdea_ssi_len = sdea_ssi_len;
    }
    if (bwifi_nan_bootstrapping_req(&bp_req, &peer->bp_ins_id)) {
        TRACE(0, "%s bwifi_nan_bootstrapping_req error", __func__);
        bwa_rel_sdea_ssi(sdea_ssi);
        return -1;
    }
    bwa_rel_sdea_ssi(sdea_ssi);
    sdea_ssi = NULL;

    peer->state |= (BWA_PAIRING_PROG | BWA_BOOTSTRAPPING);

    return 0;
}

static int bwa_pairing_prog_responder_bp_ind(struct bwifi_event_nan_bootstrapping_indication *arg, uint8_t *nmi, char *pin_code)
{
    struct bwa_peer *peer = NULL;
    struct bwifi_nan_bootstrapping_resp_cfg bp_resp;
    enum bwifi_nan_bootstrapping_status bp_status = BWIFI_NAN_BOOTSTRAPPING_STATUS_ACCEPT;

    peer = bwa_get_peer_by_nmi(arg->peer_nmi);
    if (!peer) {
        peer = malloc(sizeof(struct bwa_peer));
        if (!peer) {
            TRACE(0, "%s alloc peer error", __func__);
            bp_status = BWIFI_NAN_BOOTSTRAPPING_STATUS_REJECT;
            goto resp;
        }
        memset(peer, 0, sizeof(struct bwa_peer));
        memcpy(peer->nmi, arg->peer_nmi, ETH_ALEN);
        dlist_add_tail(&bwa_local.peers, &peer->list);
    }
    peer->srv_ins_id = arg->peer_srv_ins_id;
    peer->bp_ins_id = arg->bp_ins_id;

    if (peer->paired) {
        TRACE(0, "%s peer already paired error", __func__);
        bp_status = BWIFI_NAN_BOOTSTRAPPING_STATUS_REJECT;
        goto resp;
    }
    if (bwa_state_transit_check(peer->state, BWA_BOOTSTRAPPING)) {
        TRACE(0, "%s peer state 0x%0x not support", __func__, peer->state);
        bp_status = BWIFI_NAN_BOOTSTRAPPING_STATUS_REJECT;
        goto resp;
    }

    if (!(arg->bp_method & BWIFI_NAN_KEYPAD_PIN_CODE_ONLY)) {
        TRACE(0, "%s unsupport bp method 0x%0x", __func__, arg->bp_method);
        bp_status = BWIFI_NAN_BOOTSTRAPPING_STATUS_REJECT;
        goto resp;
    }

resp:
    memset(&bp_resp, 0, sizeof(struct bwifi_nan_bootstrapping_resp_cfg));
    bp_resp.local_srv_ins_id = arg->local_srv_ins_id;
    bp_resp.peer_srv_ins_id = arg->peer_srv_ins_id;
    memcpy(bp_resp.peer_nmi, arg->peer_nmi, ETH_ALEN);
    bp_resp.bp_ins_id = arg->bp_ins_id;
    bp_resp.status = bp_status;
    bp_resp.bp_method = BWIFI_NAN_PIN_CODE_DISPLAY;
    if (bwifi_nan_bootstrapping_resp(&bp_resp)) {
        TRACE(0, "%s bwifi_nan_bootstrapping_resp error", __func__);
        return -1;
    }

    if (bp_status == BWIFI_NAN_BOOTSTRAPPING_STATUS_ACCEPT) {
        peer->state |= (BWA_PAIRING_PROG | BWA_BOOTSTRAPPING | BWA_BOOTSTRAPPING_DONE);

        bwa_gen_pin_code(peer->pin_code);
        peer->pin_code[BWA_PIN_CODE_LEN] = 0;
        TRACE(0, "bootstrapping completed and PIN code is (%s) %c %c %c %c %c %c\n",
            peer->pin_code, peer->pin_code[0], peer->pin_code[1], peer->pin_code[2],
            peer->pin_code[3], peer->pin_code[4], peer->pin_code[5]);

        if (nmi) {
            memcpy(nmi, peer->nmi, ETH_ALEN);
        }
        if (pin_code) {
            memcpy(pin_code, peer->pin_code, BWA_PIN_CODE_MAX_SIZE);
        }
        return 0;
    }

    return -1;
}

static int bwa_pairing_prog_initiator_bp_cfm(struct bwa_peer *peer, struct bwifi_event_nan_bootstrapping_confirm *arg, uint8_t *nmi, enum bwa_status *status)
{
    if (bwa_state_transit_check(peer->state, BWA_BOOTSTRAPPING_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->status == BWIFI_NAN_BOOTSTRAPPING_STATUS_REJECT) {
        TRACE(0, "%s bootstrapping rejected", __func__);
        if (status) {
            *status = BWA_FAIL;
        }
    } else {
        TRACE(0, "%s bootstrapping accepted", __func__);
        if (status) {
            *status = BWA_SUCCESS;
        }
        peer->state |= BWA_BOOTSTRAPPING_DONE;
    }

    if (nmi) {
        memcpy(nmi, peer->nmi, ETH_ALEN);
    }

    return 0;
}

static int bwa_pairing_prog_initiator_pairing_req(struct bwa_peer *peer, const char *pin_code)
{
    struct bwifi_nan_pairing_req_cfg pairing_req;

    if (bwa_state_transit_check(peer->state, BWA_PAIRING_SETUP)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    memset(&pairing_req, 0, sizeof(struct bwifi_nan_pairing_req_cfg));
    pairing_req.local_srv_ins_id = bwa_local.srv_ins_id;
    pairing_req.peer_srv_ins_id = peer->srv_ins_id;
    memcpy(pairing_req.peer_nmi, peer->nmi, ETH_ALEN);
    pairing_req.type = BWIFI_NAN_PAIRING_SETUP;
    pairing_req.is_opportunistic = false;
    pairing_req.key_info.key_type = BWIFI_NAN_SECURITY_KEY_INPUT_PASSPHRASE;
    snprintf((char *)pairing_req.key_info.key, BWIFI_NAN_KEY_MAX_SIZE, "%s", pin_code);
    pairing_req.key_info.key_len = strlen(pin_code) + 1;
    pairing_req.enable_pairing_cache = true;
    if (bwifi_nan_pairing_req(&pairing_req, &peer->pairing_ins_id)) {
        TRACE(0, "%s bwifi_nan_pairing_req error", __func__);
        return -1;
    }

    peer->state |= BWA_PAIRING_SETUP;

    return 0;
}

static int bwa_pairing_prog_responder_pairing_ind(struct bwa_peer *peer, struct bwifi_event_nan_pairing_indication *arg)
{
    struct bwifi_nan_pairing_resp_cfg pairing_resp;
    enum bwifi_nan_pairing_response_code resp_code = BWIFI_NAN_PAIRING_ACCEPT;

    if (bwa_state_transit_check(peer->state, BWA_PAIRING_SETUP)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        resp_code = BWIFI_NAN_PAIRING_REJECT;
    }

    memset(&pairing_resp, 0, sizeof(struct bwifi_nan_pairing_resp_cfg));
    pairing_resp.pairing_ins_id = arg->pairing_ins_id;
    pairing_resp.type = BWIFI_NAN_PAIRING_SETUP;
    pairing_resp.resp_code = resp_code;
    pairing_resp.is_opportunistic = false;
    pairing_resp.key_info.key_type = BWIFI_NAN_SECURITY_KEY_INPUT_PASSPHRASE;
    snprintf((char *)pairing_resp.key_info.key, BWIFI_NAN_KEY_MAX_SIZE, "%s", peer->pin_code);
    pairing_resp.key_info.key_len = strlen(peer->pin_code) + 1;
    pairing_resp.enable_pairing_cache = true;

    if (bwifi_nan_pairing_resp(&pairing_resp)) {
        TRACE(0, "%s bwifi_nan_pairing_resp error", __func__);
        return -1;
    }

    if (resp_code == BWIFI_NAN_PAIRING_ACCEPT) {
        peer->state |= BWA_PAIRING_SETUP;
        peer->pairing_ins_id = arg->pairing_ins_id;
    }

    return 0;
}

static int bwa_pairing_prog_initiator_pairing_cfm(struct bwa_peer *peer, struct bwifi_event_nan_pairing_confirm *arg)
{
    struct bwifi_nan_datapath_req_cfg datapath_req;

    if (bwa_state_transit_check(peer->state, BWA_PAIRING_SETUP_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->resp_code == BWIFI_NAN_PAIRING_REJECT) {
        TRACE(0, "%s resp_code reject error", __func__);
        return -1;
    }

    memcpy(peer->pmkid, arg->pmkid, BWA_PMKID_SIZE);

    peer->state |= BWA_PAIRING_SETUP_DONE;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    memset(&datapath_req, 0, sizeof(struct bwifi_nan_datapath_req_cfg));
    datapath_req.local_srv_ins_id = bwa_local.srv_ins_id;
    datapath_req.peer_srv_ins_id = peer->srv_ins_id;
    memcpy(datapath_req.peer_nmi, peer->nmi, ETH_ALEN);
    datapath_req.sec_cfg.security = BWIFI_NDP_TKSA_SUPPORT | BWIFI_NDP_GTKSA_SUPPORT | BWIFI_NDP_IGTKSA_SUPPORT | BWIFI_NDP_BIGTKSA_SUPPORT;
    datapath_req.sec_cfg.tksa_csid = BWIFI_NCS_PK_PASN_128;
    datapath_req.sec_cfg.gtksa_csid = BWIFI_NCS_GTK_CCMP_128;
    datapath_req.sec_cfg.igtksa_csid = BWIFI_NCS_BIP_128;
    datapath_req.sec_cfg.bigtksa_csid = BWIFI_NCS_BIP_128;
    datapath_req.key_info.key_type = BWIFI_NAN_SECURITY_KEY_INPUT_PMKID;
    memcpy(datapath_req.key_info.key, peer->pmkid, BWA_PMKID_SIZE);
    datapath_req.key_info.key_len = BWA_PMKID_SIZE;
    datapath_req.qos_required = false;
    datapath_req.transport_protocol = BWIFI_NAN_TRANSPORT_PROTO_NOT_SET;

    if (bwifi_nan_datapath_req(&datapath_req, &peer->datapath_ins_id)) {
        TRACE(0, "%s bwifi_nan_datapath_req error", __func__);
        return -1;
    }

    peer->state |= BWA_DATAPATH_CONNECT;

    return 0;
}

static int bwa_pairing_prog_responder_pairing_cfm(struct bwa_peer *peer, struct bwifi_event_nan_pairing_confirm *arg)
{
    if (bwa_state_transit_check(peer->state, BWA_PAIRING_SETUP_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->resp_code == BWIFI_NAN_PAIRING_REJECT) {
        TRACE(0, "%s resp_code reject error", __func__);
        peer->paired = false;
        return -1;
    }

    memcpy(peer->pmkid, arg->pmkid, BWA_PMKID_SIZE);
    peer->paired = true;
    peer->state |= BWA_PAIRING_SETUP_DONE;

    return 0;
}

static int bwa_pairing_prog_responder_datapath_ind(struct bwa_peer *peer, struct bwifi_event_nan_datapath_indication *arg)
{
    struct bwifi_nan_datapath_resp_cfg datapath_resp;
    enum bwifi_nan_datapath_response_code resp_code = BWIFI_NDP_ACCEPT;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        resp_code = BWIFI_NDP_REJECT;
        goto resp;
    }

    if (!(arg->sec_cfg.security == (BWIFI_NDP_TKSA_SUPPORT | BWIFI_NDP_GTKSA_SUPPORT | BWIFI_NDP_IGTKSA_SUPPORT | BWIFI_NDP_BIGTKSA_SUPPORT) &&
        arg->sec_cfg.tksa_csid == BWIFI_NCS_PK_PASN_128 &&
        arg->sec_cfg.gtksa_csid == BWIFI_NCS_GTK_CCMP_128 &&
        arg->sec_cfg.igtksa_csid == BWIFI_NCS_BIP_128 &&
        arg->sec_cfg.bigtksa_csid == BWIFI_NCS_BIP_128)) {
        TRACE(0, "%s security config not match error", __func__);
        resp_code = BWIFI_NDP_REJECT;
        goto resp;
    }

    if (arg->transport_protocol != BWIFI_NAN_TRANSPORT_PROTO_NOT_SET &&
        arg->transport_protocol != bwa_protocol_to_bwifi_protocol(bwa_local.protocol)) {
        TRACE(0, "%s transport protocol not match error", __func__);
        resp_code = BWIFI_NDP_REJECT;
        goto resp;
    }

resp:
    memset(&datapath_resp, 0, sizeof(struct bwifi_nan_datapath_resp_cfg));
    datapath_resp.peer_srv_ins_id = arg->peer_srv_ins_id;
    memcpy(datapath_resp.peer_nmi, arg->peer_nmi, ETH_ALEN);
    datapath_resp.ndp_ins_id = arg->ndp_ins_id;
    datapath_resp.resp_code = resp_code;
    datapath_resp.sec_cfg.security = BWIFI_NDP_TKSA_SUPPORT | BWIFI_NDP_GTKSA_SUPPORT | BWIFI_NDP_IGTKSA_SUPPORT | BWIFI_NDP_BIGTKSA_SUPPORT;
    datapath_resp.sec_cfg.tksa_csid = BWIFI_NCS_PK_PASN_128;
    datapath_resp.sec_cfg.gtksa_csid = BWIFI_NCS_GTK_CCMP_128;
    datapath_resp.sec_cfg.igtksa_csid = BWIFI_NCS_BIP_128;
    datapath_resp.sec_cfg.bigtksa_csid = BWIFI_NCS_BIP_128;
    datapath_resp.key_info.key_type = BWIFI_NAN_SECURITY_KEY_INPUT_PMKID;
    memcpy(datapath_resp.key_info.key, peer->pmkid, BWA_PMKID_SIZE);
    datapath_resp.key_info.key_len = BWA_PMKID_SIZE;
    datapath_resp.qos_required = false;

    datapath_resp.transport_protocol = BWIFI_NAN_TRANSPORT_PROTO_NOT_SET;

    if (bwifi_nan_datapath_resp(&datapath_resp)) {
        TRACE(0, "%s bwifi_nan_datapath_resp error", __func__);
        return -1;
    }
    if (resp_code == BWIFI_NDP_ACCEPT) {
        peer->state |= BWA_DATAPATH_CONNECT;
        peer->port = arg->transport_port;
        peer->protocol = bwifi_protocol_to_bwa_protocol(arg->transport_protocol);
        peer->datapath_ins_id = arg->ndp_ins_id;
    }

    return 0;
}

static int bwa_pairing_prog_initiator_datapath_cfm(struct bwa_peer *peer, struct bwifi_event_nan_datapath_confirm *arg, uint8_t *nmi, enum bwa_status *status)
{
    struct bwifi_nan_datapath_end_cfg data_end;
    enum bwa_status op_status = BWA_FAIL;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        op_status = BWA_FAIL;
        goto exit;
    }

    if (arg->resp_code == BWIFI_NDP_REJECT) {
        op_status = BWA_FAIL;
        goto exit;
    }

    if (arg->resp_code == BWIFI_NDP_ACCEPT) {
        op_status = BWA_SUCCESS;
        peer->paired = true;
        peer->connected = true;
        peer->state |= BWA_DATAPATH_CONNECT_DONE;
        bwa_service_stop();
        if (bwa_state_transit_check(peer->state, BWA_DATAPATH_DISCONN)) {
            TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
            op_status = BWA_FAIL;
            goto exit;
        }
        memset(&data_end, 0, sizeof(struct bwifi_nan_datapath_end_cfg));
        data_end.ndp_ins_id = arg->ndp_ins_id;
        if (bwifi_nan_datapath_end(&data_end)) {
            TRACE(0, "%s bwifi_nan_datapath_end error", __func__);
            op_status = BWA_FAIL;
            goto exit;
        }
        peer->state |= BWA_DATAPATH_DISCONN;
    }

exit:
    if (op_status != BWA_SUCCESS) {
        peer->paired = false;
        peer->connected = false;
        peer->state &= ~BWA_PAIRING_PROG;
    }

    if (status) {
        *status = op_status;
    }
    if (nmi) {
        memcpy(nmi, peer->nmi, ETH_ALEN);
    }

    return 0;
}

static int bwa_pairing_prog_responder_datapath_cfm(struct bwa_peer *peer, struct bwifi_event_nan_datapath_confirm *arg, uint8_t *nmi, enum bwa_status *status)
{
    enum bwa_status op_status = BWA_FAIL;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        op_status = BWA_FAIL;
        goto exit;
    }

    if (arg->resp_code == BWIFI_NDP_REJECT) {
        op_status = BWA_FAIL;
        goto exit;
    }

    if (arg->resp_code == BWIFI_NDP_ACCEPT) {
        op_status = BWA_SUCCESS;
        peer->paired = true;
        peer->connected = true;
        peer->state |= BWA_DATAPATH_CONNECT_DONE;
        bwa_service_stop();
    }

exit:
    if (op_status != BWA_SUCCESS) {
        peer->paired = false;
        peer->connected = false;
        peer->state &= ~BWA_PAIRING_PROG;
    }

    if (status) {
        *status = op_status;
    }
    if (nmi) {
        memcpy(nmi, peer->nmi, ETH_ALEN);
    }

    return 0;
}

static int bwa_datapath_prog_initiator_pairing_req(struct bwa_peer *peer)
{
    struct bwifi_nan_pairing_req_cfg pairing_req;

    if (bwa_state_transit_check(peer->state, BWA_PAIRING_VERIFICATION)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    memset(&pairing_req, 0, sizeof(struct bwifi_nan_pairing_req_cfg));
    pairing_req.local_srv_ins_id = bwa_local.srv_ins_id;
    pairing_req.peer_srv_ins_id = peer->srv_ins_id;
    memcpy(pairing_req.peer_nmi, peer->nmi, ETH_ALEN);
    pairing_req.type = BWIFI_NAN_PAIRING_VERIFICATION;
    pairing_req.is_opportunistic = false;
    pairing_req.enable_pairing_cache = true;
    memcpy(pairing_req.nira.nonce, peer->nira.nonce, BWIFI_NIRA_NONCE_SIZE);
    memcpy(pairing_req.nira.tag, peer->nira.tag, BWIFI_NIRA_TAG_SIZE);
    if (bwifi_nan_pairing_req(&pairing_req, &peer->pairing_ins_id)) {
        TRACE(0, "%s bwifi_nan_pairing_req verification error", __func__);
        return -1;
    }

    peer->state |= (BWA_DATAPATH_PROG | BWA_PAIRING_VERIFICATION);

    return 0;
}

static int bwa_datapath_prog_responder_pairing_ind(struct bwifi_event_nan_pairing_indication *arg)
{
    struct bwa_peer *peer = NULL;
    struct bwifi_nan_pairing_resp_cfg pairing_resp_cfg;
    enum bwifi_nan_pairing_response_code resp_code = BWIFI_NAN_PAIRING_ACCEPT;

    peer = bwa_get_peer_by_nmi(arg->peer_nmi);
    if (!peer) {
        peer = malloc(sizeof(struct bwa_peer));
        if (!peer) {
            TRACE(0, "%s alloc peer error", __func__);
            resp_code = BWIFI_NAN_PAIRING_REJECT;
            goto resp;
        }
        memset(peer, 0, sizeof(struct bwa_peer));
        memcpy(peer->nmi, arg->peer_nmi, ETH_ALEN);
        dlist_add_tail(&bwa_local.peers, &peer->list);
    }

    if (bwa_state_transit_check(peer->state, BWA_PAIRING_VERIFICATION)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        resp_code = BWIFI_NAN_PAIRING_REJECT;
        goto resp;
    }

resp:
    memset(&pairing_resp_cfg, 0, sizeof(struct bwifi_nan_pairing_resp_cfg));
    pairing_resp_cfg.pairing_ins_id = arg->pairing_ins_id;
    pairing_resp_cfg.type = BWIFI_NAN_PAIRING_VERIFICATION;
    pairing_resp_cfg.resp_code = resp_code;
    pairing_resp_cfg.is_opportunistic = false;
    pairing_resp_cfg.enable_pairing_cache = true;
    memcpy(&pairing_resp_cfg.nira, &arg->nira, sizeof(struct bwifi_nan_identify_resolution_attr));

    if (bwifi_nan_pairing_resp(&pairing_resp_cfg)) {
        TRACE(0, "%s bwifi_nan_pairing_resp error", __func__);
        return -1;
    }

    if (resp_code == BWIFI_NAN_PAIRING_ACCEPT) {
        peer->state |= (BWA_DATAPATH_PROG | BWA_PAIRING_VERIFICATION);
        peer->pairing_ins_id = arg->pairing_ins_id;
        memcpy(&peer->nira, &arg->nira, sizeof(struct bwifi_nan_identify_resolution_attr));
    }

    return 0;
}

static int bwa_datapath_prog_initiator_pairing_cfm(struct bwa_peer *peer, struct bwifi_event_nan_pairing_confirm *arg)
{
    struct bwifi_nan_datapath_req_cfg datapath_req;

    if (bwa_state_transit_check(peer->state, BWA_PAIRING_VERIFICATION_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->resp_code != BWIFI_NAN_PAIRING_ACCEPT) {
        TRACE(0, "%s resp reject error", __func__);
        return -1;
    }

    if (arg->pmkid_len != BWA_PMKID_SIZE) {
        TRACE(0, "%s pmkid len %d error", __func__, arg->pmkid_len);
        return -1;
    }

    memcpy(peer->pmkid, arg->pmkid, arg->pmkid_len);

    peer->state |= BWA_PAIRING_VERIFICATION_DONE;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    bwa_local.port = bwa_gen_transport_port(BWA_INITIATOR);

    memset(&datapath_req, 0, sizeof(struct bwifi_nan_datapath_req_cfg));
    datapath_req.local_srv_ins_id = bwa_local.srv_ins_id;
    datapath_req.peer_srv_ins_id = peer->srv_ins_id;
    memcpy(datapath_req.peer_nmi, peer->nmi, ETH_ALEN);
    datapath_req.sec_cfg.security = BWIFI_NDP_TKSA_SUPPORT | BWIFI_NDP_GTKSA_SUPPORT | BWIFI_NDP_IGTKSA_SUPPORT | BWIFI_NDP_BIGTKSA_SUPPORT;
    datapath_req.sec_cfg.tksa_csid = BWIFI_NCS_PK_PASN_128;
    datapath_req.sec_cfg.gtksa_csid = BWIFI_NCS_GTK_CCMP_128;
    datapath_req.sec_cfg.igtksa_csid = BWIFI_NCS_BIP_128;
    datapath_req.sec_cfg.bigtksa_csid = BWIFI_NCS_BIP_128;
    datapath_req.key_info.key_type = BWIFI_NAN_SECURITY_KEY_INPUT_PMKID;
    memcpy(datapath_req.key_info.key, peer->pmkid, BWA_PMKID_SIZE);
    datapath_req.key_info.key_len = BWA_PMKID_SIZE;
    datapath_req.qos_required = false;
    datapath_req.transport_protocol = bwa_protocol_to_bwifi_protocol(bwa_local.protocol);
    datapath_req.transport_port = bwa_local.port;

    if (bwifi_nan_datapath_req(&datapath_req, &peer->datapath_ins_id)) {
        TRACE(0, "%s bwifi_nan_datapath_req error", __func__);
        return -1;
    }

    peer->state |= BWA_DATAPATH_CONNECT;

    return 0;
}

static int bwa_datapath_prog_responder_pairing_cfm(struct bwa_peer *peer, struct bwifi_event_nan_pairing_confirm *arg)
{
    if (bwa_state_transit_check(peer->state, BWA_PAIRING_VERIFICATION_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->resp_code != BWIFI_NAN_PAIRING_ACCEPT) {
        TRACE(0, "%s resp reject error", __func__);
        peer->paired = false;
        return -1;
    }

    if (arg->pmkid_len != BWA_PMKID_SIZE) {
        TRACE(0, "%s pmkid len %d error", __func__, arg->pmkid_len);
        return -1;
    }

    memcpy(peer->pmkid, arg->pmkid, arg->pmkid_len);
    peer->paired = true;
    peer->state |= BWA_PAIRING_VERIFICATION_DONE;

    return 0;
}

static int bwa_datapath_prog_responder_datapath_ind(struct bwa_peer *peer, struct bwifi_event_nan_datapath_indication *arg)
{
    struct bwifi_nan_datapath_resp_cfg datapath_resp;
    enum bwifi_nan_datapath_response_code resp_code = BWIFI_NDP_ACCEPT;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        resp_code = BWIFI_NDP_REJECT;
        goto resp;
    }

    if (!(arg->sec_cfg.security == (BWIFI_NDP_TKSA_SUPPORT | BWIFI_NDP_GTKSA_SUPPORT | BWIFI_NDP_IGTKSA_SUPPORT | BWIFI_NDP_BIGTKSA_SUPPORT) &&
        arg->sec_cfg.tksa_csid == BWIFI_NCS_PK_PASN_128 &&
        arg->sec_cfg.gtksa_csid == BWIFI_NCS_GTK_CCMP_128 &&
        arg->sec_cfg.igtksa_csid == BWIFI_NCS_BIP_128 &&
        arg->sec_cfg.bigtksa_csid == BWIFI_NCS_BIP_128)) {
        TRACE(0, "%s security config not match error", __func__);
        resp_code = BWIFI_NDP_REJECT;
        goto resp;
    }

    if (arg->transport_protocol != BWIFI_NAN_TRANSPORT_PROTO_NOT_SET &&
        arg->transport_protocol != bwa_protocol_to_bwifi_protocol(bwa_local.protocol)) {
        TRACE(0, "%s transport protocol not match error", __func__);
        resp_code = BWIFI_NDP_REJECT;
        goto resp;
    }

resp:
    bwa_local.port = bwa_gen_transport_port(BWA_RESPONDER);

    memset(&datapath_resp, 0, sizeof(struct bwifi_nan_datapath_resp_cfg));
    datapath_resp.peer_srv_ins_id = arg->peer_srv_ins_id;
    memcpy(datapath_resp.peer_nmi, arg->peer_nmi, ETH_ALEN);
    datapath_resp.ndp_ins_id = arg->ndp_ins_id;
    datapath_resp.resp_code = resp_code;
    datapath_resp.sec_cfg.security = BWIFI_NDP_TKSA_SUPPORT | BWIFI_NDP_GTKSA_SUPPORT | BWIFI_NDP_IGTKSA_SUPPORT | BWIFI_NDP_BIGTKSA_SUPPORT;
    datapath_resp.sec_cfg.tksa_csid = BWIFI_NCS_PK_PASN_128;
    datapath_resp.sec_cfg.gtksa_csid = BWIFI_NCS_GTK_CCMP_128;
    datapath_resp.sec_cfg.igtksa_csid = BWIFI_NCS_BIP_128;
    datapath_resp.sec_cfg.bigtksa_csid = BWIFI_NCS_BIP_128;
    datapath_resp.key_info.key_type = BWIFI_NAN_SECURITY_KEY_INPUT_PMKID;
    memcpy(datapath_resp.key_info.key, peer->pmkid, BWA_PMKID_SIZE);
    datapath_resp.key_info.key_len = BWA_PMKID_SIZE;
    datapath_resp.qos_required = false;
    datapath_resp.transport_protocol = bwa_protocol_to_bwifi_protocol(bwa_local.protocol);
    datapath_resp.transport_port = bwa_local.port;

    if (bwifi_nan_datapath_resp(&datapath_resp)) {
        TRACE(0, "%s bwifi_nan_datapath_resp error", __func__);
        return -1;
    }

    if (resp_code == BWIFI_NDP_ACCEPT) {
        peer->state |= BWA_DATAPATH_CONNECT;
        peer->port = arg->transport_port;
        peer->protocol = bwifi_protocol_to_bwa_protocol(arg->transport_protocol);
        peer->datapath_ins_id = arg->ndp_ins_id;
    }

    return 0;
}

static int bwa_datapath_prog_initiator_datapath_cfm(struct bwa_peer *peer, struct bwifi_event_nan_datapath_confirm *arg,
                                                    uint8_t *nmi, enum bwa_status *status,
                                                    uint8_t *peer_ndi, uint8_t *local_ndi, uint16_t *peer_port)
{
    struct bwifi_nan_datapath_end_cfg data_end;
    enum bwa_status op_status = BWA_FAIL;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->transport_protocol == bwa_protocol_to_bwifi_protocol(bwa_local.protocol)) {
        peer->port = arg->transport_port;
    } else {
        TRACE(0, "%s transport local %d not match with peer %d, terminate the datapath",
            __func__, bwa_protocol_to_bwifi_protocol(bwa_local.protocol), arg->transport_protocol);
        memset(&data_end, 0, sizeof(data_end));
        data_end.ndp_ins_id = arg->ndp_ins_id;
        if (bwifi_nan_datapath_end(&data_end)) {
            TRACE(0, "%s bwifi_nan_datapath_end error", __func__);
            return -1;
        }
        return -1;
    }

    if (arg->resp_code == BWIFI_NDP_ACCEPT) {
        op_status = BWA_SUCCESS;
    }

    if (nmi) {
        memcpy(nmi, peer->nmi, ETH_ALEN);
    }
    if (status) {
        *status = op_status;
    }
    if (peer_ndi) {
        memcpy(peer_ndi, arg->peer_ndi, ETH_ALEN);
    }
    if (local_ndi) {
        memcpy(local_ndi, arg->local_ndi, ETH_ALEN);
    }
    if (peer_port) {
        *peer_port = arg->transport_port;
    }

    if (op_status == BWA_SUCCESS) {
        peer->state |= BWA_DATAPATH_CONNECT_DONE;
        peer->connected = true;
        memcpy(peer->ndi, arg->peer_ndi, ETH_ALEN);
        bwa_service_stop();
    }

    return 0;
}

static int bwa_datapath_prog_responder_datapath_cfm(struct bwa_peer *peer, struct bwifi_event_nan_datapath_confirm *arg,
                                                    uint8_t *nmi, enum bwa_status *status,
                                                    uint8_t *peer_ndi, uint8_t *local_ndi, uint16_t *peer_port)
{
    enum bwa_status op_status = BWA_FAIL;

    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_CONNECT_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    if (arg->resp_code == BWIFI_NDP_ACCEPT) {
        op_status = BWA_SUCCESS;
    }

    if (nmi) {
        memcpy(nmi, peer->nmi, ETH_ALEN);
    }
    if (status) {
        *status = op_status;
    }
    if (peer_ndi) {
        memcpy(peer_ndi, arg->peer_ndi, ETH_ALEN);
    }
    if (local_ndi) {
        memcpy(local_ndi, arg->local_ndi, ETH_ALEN);
    }
    if (peer_port) {
        *peer_port = peer->port;
    }

    if (op_status == BWA_SUCCESS) {
        peer->state |= BWA_DATAPATH_CONNECT_DONE;
        peer->connected = true;
        memcpy(peer->ndi, arg->peer_ndi, ETH_ALEN);
        bwa_service_stop();
    }

    return 0;
}

static void bwa_srv_disc_result_evt_cb(struct bwifi_event_nan_srv_disc_result *arg)
{
    if (!arg) {
        TRACE(0, "%s arg error", __func__);
        return;
    }

    if (bwa_local.role != BWA_INITIATOR) {
        TRACE(0, "%s local role error", __func__);
        return;
    }

    struct bwa_peer *peer = NULL;
    peer = bwa_get_peer_by_nmi(arg->peer_nmi);
    if (!peer) {
        peer = malloc(sizeof(struct bwa_peer));
        if (!peer) {
            TRACE(0, "%s alloc peer error", __func__);
            return;
        }
        memset(peer, 0, sizeof(struct bwa_peer));
        memcpy(peer->nmi, arg->peer_nmi, ETH_ALEN);
        dlist_add_tail(&bwa_local.peers, &peer->list);
    }
    peer->srv_ins_id = arg->peer_srv_ins_id;
    peer->paired = arg->pairing_param.already_paired;
    memcpy(&peer->nira, &arg->pairing_param.nira, sizeof(struct bwifi_nan_identify_resolution_attr));

    bwa_peer_dump(peer);

    if (bwa_local.event.bwa_discover_peer) {
        bwa_local.event.bwa_discover_peer(peer->nmi, peer->paired, peer->connected);
    }
}

static void bwa_bootstrapping_indication_evt_cb(struct bwifi_event_nan_bootstrapping_indication *arg)
{
    uint8_t nmi[ETH_ALEN];
    char pin_code[BWA_PIN_CODE_MAX_SIZE];

    if (!arg) {
        TRACE(0, "%s arg error", __func__);
        return;
    }

    if (bwa_local.role != BWA_RESPONDER) {
        TRACE(0, "%s local role error", __func__);
        return;
    }

    if (bwa_pairing_prog_responder_bp_ind(arg, nmi, pin_code)) {
        TRACE(0, "%s bwa_pairing_prog_responder_bp_ind error", __func__);
        return;
    }

    if (bwa_local.event.bwa_gen_pin_code) {
        bwa_local.event.bwa_gen_pin_code(nmi, pin_code);
    }
}

static void bwa_bootstrapping_confirm_evt_cb(struct bwifi_event_nan_bootstrapping_confirm *arg)
{
    struct bwa_peer *peer = NULL;
    uint8_t nmi[ETH_ALEN];
    enum bwa_status status;

    if (!arg) {
        TRACE(0, "%s arg NULL error", __func__);
        return;
    }

    if (bwa_local.role != BWA_INITIATOR) {
        TRACE(0, "%s local role error", __func__);
        return;
    }

    peer = bwa_get_peer_by_bp_ins_id(arg->bp_ins_id);
    if (!peer) {
        TRACE(0, "%s not find peer error", __func__);
        return;
    }

    if (bwa_pairing_prog_initiator_bp_cfm(peer, arg, nmi, &status)) {
        TRACE(0, "%s bwa_pairing_prog_initiator_bp_cfm error", __func__);
        return;
    }

    if (bwa_local.event.bwa_bootstrapping_done) {
        bwa_local.event.bwa_bootstrapping_done(nmi, status);
    }
}

static void bwa_pairing_indication_evt_cb(struct bwifi_event_nan_pairing_indication *arg)
{
    struct bwa_peer *peer = NULL;

    if (!arg)
        return;

    if (bwa_local.role != BWA_RESPONDER) {
        TRACE(0, "%s local role error", __func__);
        return;
    }

    if (arg->type == BWIFI_NAN_PAIRING_SETUP) {
        peer = bwa_get_peer_by_nmi(arg->peer_nmi);
        if (!peer) {
            TRACE(0, "%s not find peer error", __func__);
            return;
        }
        if (bwa_pairing_prog_responder_pairing_ind(peer, arg)) {
            TRACE(0, "%s bwa_pairing_prog_responder_pairing_ind error", __func__);
            return;
        }
    } else if (arg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
        if (bwa_datapath_prog_responder_pairing_ind(arg)) {
            TRACE(0, "%s bwa_datapath_prog_responder_pairing_ind error", __func__);
        }
    } else {
        TRACE(0, "%s type %d error", __func__, arg->type);
        return;
    }
}

static void bwa_pairing_confirm_evt_cb(struct bwifi_event_nan_pairing_confirm *arg)
{
    struct bwa_peer *peer = NULL;

    if (!arg)
        return;

    peer = bwa_get_peer_by_pairing_ins_id(arg->pairing_ins_id);
    if (!peer) {
        TRACE(0, "%s not find peer error", __func__);
        return;
    }

    if (bwa_local.role == BWA_INITIATOR) {
        if (arg->type == BWIFI_NAN_PAIRING_SETUP) {
            if (bwa_pairing_prog_initiator_pairing_cfm(peer, arg)) {
                TRACE(0, "%s bwa_pairing_prog_initiator_pairing_cfm error", __func__);
                return;
            }
        } else if (arg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
            if (bwa_datapath_prog_initiator_pairing_cfm(peer, arg)) {
                TRACE(0, "%s bwa_datapath_prog_initiator_pairing_cfm error", __func__);
                return;
            }
        } else {
            TRACE(0, "%s type %d error", __func__, arg->type);
            return;
        }
    } else if (bwa_local.role == BWA_RESPONDER) {
        if (arg->type == BWIFI_NAN_PAIRING_SETUP) {
            if (bwa_pairing_prog_responder_pairing_cfm(peer, arg)) {
                TRACE(0, "%s bwa_pairing_prog_responder_pairing_cfm error", __func__);
                return;
            }
        } else if (arg->type == BWIFI_NAN_PAIRING_VERIFICATION) {
            if (bwa_datapath_prog_responder_pairing_cfm(peer, arg)) {
                TRACE(0, "%s bwa_datapath_prog_responder_pairing_cfm error", __func__);
                return;
            }
        } else {
            TRACE(0, "%s type %d error", __func__, arg->type);
            return;
        }
    } else {
        TRACE(0, "%s local role %d error", __func__, bwa_local.role);
        return;
    }
}

static void bwa_datapath_indication_evt_cb(struct bwifi_event_nan_datapath_indication *arg)
{
    struct bwa_peer *peer = NULL;

    if (!arg) {
        TRACE(0, "%s arg NULL error", __func__);
        return;
    }

    if (bwa_local.role != BWA_RESPONDER) {
        TRACE(0, "%s local role error", __func__);
        return;
    }

    peer = bwa_get_peer_by_nmi(arg->peer_nmi);
    if (!peer) {
        TRACE(0, "%s not find peer error", __func__);
        return;
    }

    if (peer->state & BWA_PAIRING_PROG) {
        if (bwa_pairing_prog_responder_datapath_ind(peer, arg)) {
            TRACE(0, "%s bwa_pairing_prog_responder_datapath_ind error", __func__);
            return;
        }
    } else if (peer->state & BWA_DATAPATH_PROG) {
        if (bwa_datapath_prog_responder_datapath_ind(peer, arg)) {
            TRACE(0, "%s bwa_datapath_prog_responder_datapath_ind error", __func__);
            return;
        }
    } else {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return;
    }
}

static void bwa_datapath_confirm_evt_cb(struct bwifi_event_nan_datapath_confirm *arg)
{
    struct bwa_peer *peer = NULL;
    uint8_t nmi[ETH_ALEN];
    uint8_t ndi[ETH_ALEN];
    uint8_t local_ndi[ETH_ALEN];
    enum bwa_status status;
    uint16_t peer_port;

    if (!arg) {
        TRACE(0, "%s arg NULL error", __func__);
        return;
    }

    peer = bwa_get_peer_by_datapath_ins_id(arg->ndp_ins_id);
    if (!peer) {
        TRACE(0, "%s not find peer error", __func__);
        return;
    }

    if (bwa_local.role == BWA_INITIATOR) {
        if (peer->state & BWA_PAIRING_PROG) {
            if (bwa_pairing_prog_initiator_datapath_cfm(peer, arg, nmi, &status)) {
                TRACE(0, "%s bwa_pairing_prog_initiator_datapath_cfm error", __func__);
                return;
            }
            if (status != BWA_SUCCESS) {
                if (bwa_local.event.bwa_pairing_done) {
                    bwa_local.event.bwa_pairing_done(nmi, status);
                }
            }
        } else if (peer->state & BWA_DATAPATH_PROG) {
            if (bwa_datapath_prog_initiator_datapath_cfm(peer, arg, nmi, &status, ndi, local_ndi, &peer_port)) {
                TRACE(0, "%s bwa_datapath_prog_initiator_datapath_cfm error", __func__);
                return;
            }
            if (bwa_local.event.bwa_datapath_connect_done) {
                bwa_local.event.bwa_datapath_connect_done(nmi, status, ndi, peer_port, local_ndi, bwa_local.port);
            }
        } else {
            TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
            return;
        }
    } else if (bwa_local.role == BWA_RESPONDER) {
        if (peer->state & BWA_PAIRING_PROG) {
            if (bwa_pairing_prog_responder_datapath_cfm(peer, arg, nmi, &status)) {
                TRACE(0, "%s bwa_pairing_prog_responder_datapath_cfm error", __func__);
                return;
            }
            if (status != BWA_SUCCESS) {
                if (bwa_local.event.bwa_pairing_done) {
                    bwa_local.event.bwa_pairing_done(nmi, status);
                }
            }
        } else if (peer->state & BWA_DATAPATH_PROG) {
            if (bwa_datapath_prog_responder_datapath_cfm(peer, arg, nmi, &status, ndi, local_ndi, &peer_port)) {
                TRACE(0, "%s bwa_datapath_prog_responder_datapath_cfm error", __func__);
                return;
            }
            if (bwa_local.event.bwa_datapath_connect_done) {
                bwa_local.event.bwa_datapath_connect_done(nmi, status, ndi, peer_port, local_ndi, bwa_local.port);
            }
        } else {
            TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
            return;
        }
    } else {
        TRACE(0, "%s local role %d error", __func__, bwa_local.role);
        return;
    }
}

static void bwa_datapath_termination_evt_cb(struct bwifi_event_nan_datapath_termination *arg)
{
    struct bwa_peer *peer = NULL;

    if (!arg) {
        TRACE(0, "%s arg is NULL", __func__);
        return;
    }

    TRACE(0, "%s ndp_id is %d", __func__, arg->ndp_ins_id);

    peer = bwa_get_peer_by_datapath_ins_id(arg->ndp_ins_id);
    if (!peer) {
        TRACE(0, "%s peer not find error", __func__);
        return;
    }
    if (!peer->connected) {
        TRACE(0, "%s peer not connected error", __func__);
        return;
    }
    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_DISCONN_DONE)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return;
    }
    peer->connected = false;
    peer->state |= BWA_DATAPATH_DISCONN_DONE;
    peer->datapath_ins_id = 0;

    if (peer->state & BWA_PAIRING_PROG) {
        peer->state &= ~BWA_PAIRING_PROG;
        if (bwa_local.event.bwa_pairing_done) {
            bwa_local.event.bwa_pairing_done(peer->nmi, BWA_SUCCESS);
        }
    } else if (peer->state & BWA_DATAPATH_PROG) {
        peer->state &= ~BWA_DATAPATH_PROG;
        if (bwa_local.event.bwa_datapath_disconnected) {
            bwa_local.event.bwa_datapath_disconnected(peer->nmi);
        }
    } else {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
    }
}

int bwa_init(enum bwa_role role, enum bwa_transport_protocol protocol,
             struct bwa_event *evt, struct bwifi_nan_storage_ops *storage_ops)
{
    struct bwifi_nan_event_cb evt_cb;

    if (role != BWA_RESPONDER && role != BWA_INITIATOR) {
        TRACE(0, "%s role %d error", __func__, role);
        return -1;
    }

    if (protocol != BWA_TRANSPORT_TCP && protocol != BWA_TRANSPORT_UDP) {
        TRACE(0, "%s protocol %d error", __func__, role);
        return -1;
    }

    if (!storage_ops) {
#ifdef NAN_INFO_IN_FLASH
        storage_ops = &bwa_default_storage_ops;
#else
        TRACE(0, "%s storage_ops NULL error", __func__);
        return -1;
#endif
    }

    if (bwa_local.state & BWA_INIT_DONE)
        return 0;

    memset(&bwa_local, 0, sizeof(struct bwa_local));
    bwa_local.role = role;
    bwa_local.protocol = protocol;
    if (evt) {
        memcpy(&bwa_local.event, evt, sizeof(struct bwa_event));
    }
    dlist_init(&bwa_local.peers);

    memset(&evt_cb, 0, sizeof(struct bwifi_nan_event_cb));
    evt_cb.nan_event_srv_disc_result = bwa_srv_disc_result_evt_cb;
    evt_cb.nan_event_bootstrapping_indication = bwa_bootstrapping_indication_evt_cb;
    evt_cb.nan_event_bootstrapping_confirm = bwa_bootstrapping_confirm_evt_cb;
    evt_cb.nan_event_pairing_indication = bwa_pairing_indication_evt_cb;
    evt_cb.nan_event_pairing_confirm = bwa_pairing_confirm_evt_cb;
    evt_cb.nan_event_datapath_indication = bwa_datapath_indication_evt_cb;
    evt_cb.nan_event_datapath_confirm = bwa_datapath_confirm_evt_cb;
    evt_cb.nan_event_datapath_termination = bwa_datapath_termination_evt_cb;

    if (bwifi_nan_init(&evt_cb, storage_ops)) {
        TRACE(0, "%s bwifi_nan_init error", __func__);
        return -1;
    }
    bwa_local.state |= BWA_INIT_DONE;

    return 0;
}

static void bwa_peers_clear(void)
{
    struct bwa_peer *iter = NULL, *iter_next = NULL;

    dlist_for_each_entry_safe(iter, iter_next, &bwa_local.peers, struct bwa_peer, list)
    {
        /* Terminate any active datapath so the firmware releases the NDI and
         * keys before we drop the peer bookkeeping. */
        if (iter->connected && iter->datapath_ins_id) {
            struct bwifi_nan_datapath_end_cfg dp_end;
            memset(&dp_end, 0, sizeof(struct bwifi_nan_datapath_end_cfg));
            dp_end.ndp_ins_id = iter->datapath_ins_id;
            bwifi_nan_datapath_end(&dp_end);
        }
        iter->connected = false;
        iter->datapath_ins_id = 0;

        dlist_del(&iter->list);
        free(iter);
    }
}

/* Remove peers that have no active datapath. Peers that are currently
 * connected are kept so the upper layer can still disconnect them later.
 * This is used when the service discovery is stopped: the discovered-but-
 * unconnected peers are no longer reachable and their bookkeeping can be
 * released. */
static void bwa_peers_clear_unconnected(void)
{
    struct bwa_peer *iter = NULL, *iter_next = NULL;

    dlist_for_each_entry_safe(iter, iter_next, &bwa_local.peers, struct bwa_peer, list)
    {
        if (iter->connected)
            continue;

        dlist_del(&iter->list);
        free(iter);
    }
}

/* Verify that the service discovery is running before an external interface
 * interacts with peers. Initiator requires subscribe to be started, while
 * responder requires publish to be started. */
static bool bwa_service_started_check(void)
{
    if (bwa_local.role == BWA_INITIATOR) {
        if (!(bwa_local.state & BWA_SUBSCRIBE)) {
            TRACE(0, "%s initiator subscribe not started error", __func__);
            return false;
        }
    } else if (bwa_local.role == BWA_RESPONDER) {
        if (!(bwa_local.state & BWA_PUBLISH)) {
            TRACE(0, "%s responder publish not started error", __func__);
            return false;
        }
    } else {
        TRACE(0, "%s role %d error", __func__, bwa_local.role);
        return false;
    }

    return true;
}

int bwa_deinit(void)
{
    if (!(bwa_local.state & BWA_INIT_DONE)) {
        TRACE(0, "%s not init", __func__);
        return -1;
    }

    /* Stop the service discovery (publish/subscribe) if it is running. */
    bwa_service_stop();

    /* Tear down all peers: terminate active datapaths and free the peer
     * structs that were allocated in the discovery/bootstrapping/pairing
     * indication callbacks. */
    bwa_peers_clear();

    /* Disable and deinitialize the underlying NAN module. */
    if (bwa_local.state & BWA_ENABLE_DONE) {
        bwifi_nan_disable();
        bwa_local.state &= ~BWA_ENABLE_DONE;
    }
    bwifi_nan_deinit();

    memset(&bwa_local, 0, sizeof(struct bwa_local));
    return 0;
}

int bwa_get_paired_device_count(uint32_t *count)
{
    if (!(bwa_local.state & BWA_INIT_DONE)) {
        TRACE(0, "%s bwa not init error", __func__);
        return -1;
    }

    return bwifi_nan_get_paired_device_count(count);
}

int bwa_delete_all_paired_device(void)
{
    if (!(bwa_local.state & BWA_INIT_DONE)) {
        TRACE(0, "%s bwa not init error", __func__);
        return -1;
    }

    return bwifi_nan_delete_all_paired_device();
}

int bwa_set_transport_port(uint16_t port)
{
    if (!(bwa_local.state & BWA_INIT_DONE)) {
        TRACE(0, "%s bwa not init error", __func__);
        return -1;
    }

    bwa_local.port = port;
    bwa_local.user_set_port = true;
    return 0;
}

int bwa_service_start(struct bwa_service_cfg *cfg)
{
    int ret = 0;
    struct bwifi_nan_publish_cfg *pub_cfg = NULL;
    struct bwifi_nan_subscribe_cfg *sub_cfg = NULL;
    uint8_t *sdea_ssi = NULL;
    uint32_t sdea_ssi_len = 0;
    uint8_t *service_name = NULL;
    uint32_t service_name_len = 0;

    if (!(bwa_local.state & BWA_INIT_DONE)) {
        TRACE(0, "%s state 0x%0x error", __func__, bwa_local.state);
        return -1;
    }

    if (!(bwa_local.state & BWA_ENABLE_DONE)) {
        if (bwifi_nan_enable()) {
            TRACE(0, "%s bwifi_nan_enable error", __func__);
            return -1;
        }
        bwa_local.state |= BWA_ENABLE_DONE;
    }

    service_name_len = BWA_SERVICE_NAME_MAX_SIZE;
    service_name = malloc(service_name_len);
    if (!service_name) {
        TRACE(0, "%s service name alloc error", __func__);
        return -1;
    }
    if (cfg && cfg->service_name_len) {
        snprintf((char *)service_name, BWA_SERVICE_NAME_MAX_SIZE, "%s", cfg->service_name);
    } else {
#if 0
        if (bwa_local.protocol == BWA_TRANSPORT_TCP) {
            snprintf((char *)service_name, BWA_SERVICE_NAME_MAX_SIZE, "%s", "_sat-simulation._tcp");
        }
        if (bwa_local.protocol == BWA_TRANSPORT_UDP) {
            snprintf((char *)service_name, BWA_SERVICE_NAME_MAX_SIZE, "%s", "_sat-simulation._udp");
        }
#else
        snprintf((char *)service_name, BWA_SERVICE_NAME_MAX_SIZE, "%s", "_sat-simulation._udp");
#endif
    }
    service_name_len = strlen((char *)service_name);

    if (bwa_local.role == BWA_RESPONDER && !(bwa_local.state & BWA_PUBLISH)) {
        pub_cfg = malloc(sizeof(*pub_cfg));
        if (pub_cfg == NULL) {
            TRACE(0, "%s pub_cfg alloc error", __func__);
            ret = -1;
            goto exit;
        }
        memset(pub_cfg, 0, sizeof(struct bwifi_nan_publish_cfg));
        if (service_name && service_name_len) {
            memcpy(pub_cfg->srv_name.name, service_name, service_name_len);
            pub_cfg->srv_name.name_len = service_name_len;
        }
        sdea_ssi_len = bwa_gen_sdea_ssi("BES Wi-Fi Aware device", "BES", "BES", &sdea_ssi);
        if (sdea_ssi && sdea_ssi_len) {
            if (sdea_ssi_len > sizeof(pub_cfg->ssi.sdea_ssi))
                sdea_ssi_len = sizeof(pub_cfg->ssi.sdea_ssi);
            memcpy(pub_cfg->ssi.sdea_ssi, sdea_ssi, sdea_ssi_len);
            pub_cfg->ssi.sdea_ssi_len = sdea_ssi_len;
        }
        pub_cfg->pub_type = BWIFI_NAN_PUB_UNSOLICITED_ONLY;
        pub_cfg->tx_type = BWIFI_NAN_SOLICITED_TRANS_TYPE_MULTICAST;
        pub_cfg->announcement_period = 0;
        pub_cfg->time_to_live = 0xFFFFFFFF;
        pub_cfg->event_conditions = false;
        pub_cfg->match_filter_flag = false;
        pub_cfg->data_path_flag = true;
        pub_cfg->awake_dw_interval = BWIFI_NAN_AWAKE_DW_INT_1;
        pub_cfg->further_service_discovery_flag = false;
        pub_cfg->fsd_function = BWIFI_NAN_FSD_FOLLOW_UP;
        pub_cfg->pairing_cfg.pairing_setup = true;
        pub_cfg->pairing_cfg.npk_nik_caching = true;
        pub_cfg->pairing_cfg.pairing_verify = true;
        pub_cfg->pairing_cfg.pairing_bootstrapping_method = BWIFI_NAN_PIN_CODE_DISPLAY;
        pub_cfg->pairing_cfg.pairing_bootstrapping_comeback_delay = 0;
        pub_cfg->security_cfg.cipher_suite_id[0] = BWIFI_NCS_PK_PASN_128;
        pub_cfg->security_cfg.cipher_suite_id[1] = BWIFI_NCS_GTK_CCMP_128;
        pub_cfg->security_cfg.cipher_suite_id_count = 2;
        pub_cfg->security_cfg.group_data_frame_protection = true;
        pub_cfg->security_cfg.group_mgmt_frame_protection = true;

        if (bwifi_nan_publish(pub_cfg, &bwa_local.srv_ins_id)) {
            TRACE(0, "%s bwifi_nan_publish error", __func__);
            bwa_rel_sdea_ssi(sdea_ssi);
            sdea_ssi = NULL;
            ret = -1;
            goto exit;
        }
        bwa_local.state |= BWA_PUBLISH;
    }

    if (bwa_local.role == BWA_INITIATOR && !(bwa_local.state & BWA_SUBSCRIBE)) {
        sub_cfg = malloc(sizeof(*sub_cfg));
        if (sub_cfg == NULL) {
            TRACE(0, "%s sub_cfg alloc error", __func__);
            ret = -1;
            goto exit;
        }
        memset(sub_cfg, 0, sizeof(struct bwifi_nan_subscribe_cfg));
        if (service_name && service_name_len) {
            memcpy(sub_cfg->srv_name.name, service_name, service_name_len);
            sub_cfg->srv_name.name_len = service_name_len;
        }
        sub_cfg->sub_type = BWIFI_NAN_SUB_ACTIVE;
        sub_cfg->query_period = 0;
        sub_cfg->time_to_live = 0xFFFFFFFF;
        sub_cfg->match_filter_flag = 0;
        sub_cfg->awake_dw_interval = 0;
        sub_cfg->pairing_cfg.pairing_setup = true;
        sub_cfg->pairing_cfg.npk_nik_caching = true;
        sub_cfg->pairing_cfg.pairing_verify = true;
        sub_cfg->pairing_cfg.pairing_bootstrapping_method = BWIFI_NAN_KEYPAD_PIN_CODE_ONLY;
        sub_cfg->pairing_cfg.pairing_bootstrapping_comeback_delay = 0;

        if (bwifi_nan_subscribe(sub_cfg, &bwa_local.srv_ins_id)) {
            TRACE(0, "%s bwifi_nan_subscribe error", __func__);
            ret = -1;
            goto exit;
        }
        bwa_local.state |= BWA_SUBSCRIBE;
    }

exit:
    if (sdea_ssi) {
        bwa_rel_sdea_ssi(sdea_ssi);
    }
    if (service_name) {
        free(service_name);
    }
    if (pub_cfg) {
        free(pub_cfg);
    }
    if (sub_cfg) {
        free(sub_cfg);
    }
    return ret;
}

int bwa_service_stop(void)
{
    if (bwa_local.role == BWA_RESPONDER) {
        if (bwa_local.state & BWA_PUBLISH) {
            if (bwifi_nan_publish_cancel(bwa_local.srv_ins_id)) {
                TRACE(0, "%s bwifi_nan_publish_cancel error", __func__);
                return -1;
            }
            bwa_local.state &= ~BWA_PUBLISH;
        }
    }

    if (bwa_local.role == BWA_INITIATOR) {
        if (bwa_local.state & BWA_SUBSCRIBE) {
            if (bwifi_nan_subscribe_cancel(bwa_local.srv_ins_id)) {
                TRACE(0, "%s bwifi_nan_subscribe_cancel error", __func__);
                return -1;
            }
            bwa_local.state &= ~BWA_SUBSCRIBE;
        }
    }

    /* Drop the peers that were discovered but never reached a connected
     * datapath. Peers with an active datapath are kept so that the upper
     * layer can still disconnect them later. */
    bwa_peers_clear_unconnected();

    return 0;
}

int bwa_pairing_bootstrapping(uint8_t *nmi)
{
    struct bwa_peer *peer = NULL;

    if (!nmi) {
        TRACE(0, "%s nmi NULL error", __func__);
        return -1;
    }

    if (bwa_local.role != BWA_INITIATOR) {
        TRACE(0, "%s local role error", __func__);
        return -1;
    }

    if (!bwa_service_started_check()) {
        return -1;
    }

    peer = bwa_get_peer_by_nmi(nmi);
    if (!peer) {
        TRACE(0, "%s not find the peer error", __func__);
        return -1;
    }
    if (peer->paired) {
        TRACE(0, "%s the peer already paired error", __func__);
        return -1;
    }

    if (bwa_pairing_prog_initiator_bp_req(peer)) {
        TRACE(0, "%s bwa_pairing_prog_initiator_bp_req error", __func__);
        return -1;
    }

    return 0;
}

int bwa_pairing_setup(uint8_t *nmi, const char *pin_code)
{
    struct bwa_peer *peer = NULL;

    if (!nmi || !pin_code) {
        TRACE(0, "%s arg error", __func__);
        return -1;
    }

    if (strlen(pin_code) != BWA_PIN_CODE_LEN) {
        TRACE(0, "%s pin code len error", __func__);
        return -1;
    }

    if (bwa_local.role != BWA_INITIATOR) {
        TRACE(0, "%s local role error", __func__);
        return -1;
    }

    if (!bwa_service_started_check()) {
        return -1;
    }

    peer = bwa_get_peer_by_nmi(nmi);
    if (!peer) {
        TRACE(0, "%s not find the peer error", __func__);
        return -1;
    }
    if (peer->paired) {
        TRACE(0, "%s the peer already paired error", __func__);
        return -1;
    }

    if (bwa_pairing_prog_initiator_pairing_req(peer, pin_code)) {
        TRACE(0, "%s bwa_pairing_prog_initiator_pairing_req error", __func__);
        return -1;
    }

    return 0;
}

int bwa_datapath_connect(uint8_t *nmi)
{
    struct bwa_peer *peer = NULL;

    if (!nmi) {
        TRACE(0, "%s nmi NULL error", __func__);
        return -1;
    }

    if (bwa_local.role != BWA_INITIATOR) {
        TRACE(0, "%s role error", __func__);
        return -1;
    }

    if (!bwa_service_started_check()) {
        return -1;
    }

    peer = bwa_get_peer_by_nmi(nmi);
    if (!peer) {
        TRACE(0, "%s not find peer error", __func__);
        return -1;
    }
    if (!peer->paired) {
        TRACE(0, "%s the peer not paired error", __func__);
        return -1;
    }
    if (peer->connected) {
        TRACE(0, "%s the peer already connected error", __func__);
        return -1;
    }

    if (bwa_datapath_prog_initiator_pairing_req(peer)) {
        TRACE(0, "%s bwa_datapath_prog_initiator_pairing_req error", __func__);
        return -1;
    }

    return 0;
}

int bwa_datapath_disconnect(uint8_t *nmi)
{
    struct bwifi_nan_datapath_end_cfg dp_end;
    struct bwa_peer *peer = NULL;

    if (!nmi) {
        TRACE(0, "%s nmi NULL error", __func__);
        return -1;
    }

    peer = bwa_get_peer_by_nmi(nmi);
    if (!peer) {
        TRACE(0, "%s not find peer error", __func__);
        return -1;
    }
    if (!peer->connected) {
        TRACE(0, "%s peer not connected error", __func__);
        return -1;
    }
    if (bwa_state_transit_check(peer->state, BWA_DATAPATH_DISCONN)) {
        TRACE(0, "%s peer state 0x%0x error", __func__, peer->state);
        return -1;
    }

    memset(&dp_end, 0, sizeof(struct bwifi_nan_datapath_end_cfg));
    dp_end.ndp_ins_id = peer->datapath_ins_id;
    if (bwifi_nan_datapath_end(&dp_end)) {
        TRACE(0, "%s bwifi_nan_datapath_end error", __func__);
        return -1;
    }

    peer->state |= BWA_DATAPATH_DISCONN;

    return 0;
}
