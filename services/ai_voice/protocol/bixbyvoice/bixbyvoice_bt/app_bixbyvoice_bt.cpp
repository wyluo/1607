#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"
#include "hal_trace.h"
#include "cqueue.h"
#include "ai_spp.h"
#include "ai_manager.h"

#ifdef BIXBY_USE_BESTOOL
#define UUID_128_ENABLE_BIXBY_CONTROL
#endif
#define UUID_128_ENABLE_BIXBY_VOICE

/****************************************************************************
 * Bixby Control SPP SDP Entries
 ****************************************************************************/
#ifdef UUID_128_ENABLE_BIXBY_CONTROL
/* Extend UUID */
// UUID_128  11111101-0000-1000-8000-00805f9bFFFF
uint8_t UUID_128_BIXBY_CONTROL[16] = {0xFF, 0xFF, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, 0x00, 0x00, 0x01, 0x11, 0x11, 0x11};

/*---------------------------------------------------------------------------
 *
 * ServiceClassIDList
 */
static const U8 BIXBY_CONTROL_SPP_128UuidClassId[] = {
    SDP_ATTRIB_HEADER_8BIT(17),        /* Data Element Sequence, 17 bytes */
    SDP_UUID_128BIT(UUID_128_BIXBY_CONTROL),    /* 128 bit UUID in Big Endian */
};

static const U8 BIXBY_CONTROL_SPP_128UuidProtoDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(12),  /* Data element sequence, 12 bytes */ 

    /* Each element of the list is a Protocol descriptor which is a 
     * data element sequence. The first element is L2CAP which only 
     * has a UUID element.  
     */ 
    SDP_ATTRIB_HEADER_8BIT(3),   /* Data element sequence for L2CAP, 3 
                                  * bytes 
                                  */ 

    SDP_UUID_16BIT(PROT_L2CAP),  /* Uuid16 L2CAP */ 

    /* Next protocol descriptor in the list is RFCOMM. It contains two 
     * elements which are the UUID and the channel. Ultimately this 
     * channel will need to filled in with value returned by RFCOMM.  
     */ 

    /* Data element sequence for RFCOMM, 5 bytes */
    SDP_ATTRIB_HEADER_8BIT(5),

    SDP_UUID_16BIT(PROT_RFCOMM), /* Uuid16 RFCOMM */

    /* Uint8 RFCOMM channel number - value can vary */
    SDP_UINT_8BIT(RFCOMM_CHANNEL_BIXBY_CONTROL)
};

/*
 * * OPTIONAL * Language BaseId List (goes with the service name).  
 */ 
static const U8 BIXBY_CONTROL_SPP_128UuidLangBaseIdList[] = {
    SDP_ATTRIB_HEADER_8BIT(9),  /* Data Element Sequence, 9 bytes */ 
    SDP_UINT_16BIT(0x656E),     /* English Language */ 
    SDP_UINT_16BIT(0x006A),     /* UTF-8 encoding */ 
    SDP_UINT_16BIT(0x0100)      /* Primary language base Id */ 
};

/*
 * * OPTIONAL *  ServiceName
 */
static const U8 BIXBY_CONTROL_SPP_128UuidServiceName[] = {
    SDP_TEXT_8BIT(8),          /* Null terminated text string */ 
    'U', 'U', 'I', 'D', '1', '2', '8', '\0'
};

/* SPP attributes.
 *
 * This is a ROM template for the RAM structure used to register the
 * SPP SDP record.
 */
static bt_sdp_record_attr_t BIXBY_CONTROL_SPP_128UuidSdpAttributes[] = { // list attr id in ascending order

    SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, BIXBY_CONTROL_SPP_128UuidClassId),

    SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, BIXBY_CONTROL_SPP_128UuidProtoDescList),

    /* Language base id (Optional: Used with service name) */ 
    SDP_ATTRIBUTE(AID_LANG_BASE_ID_LIST, BIXBY_CONTROL_SPP_128UuidLangBaseIdList),

    /* SPP service name*/
    SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), BIXBY_CONTROL_SPP_128UuidServiceName),
};

void BIXBY_CONTROL_SPP_Register128UuidSdpServices(uint8_t *service_id, bt_sdp_record_param_t *param)
{
    /* Register 128bit UUID SDP Attributes */
    *service_id = RFCOMM_CHANNEL_BIXBY_CONTROL;

    param->attrs = (bt_sdp_record_attr_t *)(&BIXBY_CONTROL_SPP_128UuidSdpAttributes[0]);
    param->attr_count = ARRAY_SIZE(BIXBY_CONTROL_SPP_128UuidSdpAttributes);
    param->COD = BTIF_COD_MAJOR_PERIPHERAL;

    TRACE(2,"%s serviceId %d", __func__, *service_id);
}
#endif

/****************************************************************************
 * Bixby Voice SPP SDP Entries
 ****************************************************************************/
#ifdef UUID_128_ENABLE_BIXBY_VOICE
/* Extend UUID */
// UUID_128  b4a9d6a0-b2e3-4e40-976d-a69f167ea895
uint8_t UUID_128_BIXBY_VOICE[16] = {0x95, 0xA8, 0x7E, 0x16, 0x9F, 0xA6, 0x6D, 0x97, 0x40, 0x4E, 0xE3, 0xB2, 0xA0, 0xD6, 0xA9, 0xB4};
/*---------------------------------------------------------------------------
 *
 * ServiceClassIDList
 */
static const U8 BIXBY_VOICE_SPP_128UuidClassId[] = {
    SDP_ATTRIB_HEADER_8BIT(17),        /* Data Element Sequence, 17 bytes */
    SDP_UUID_128BIT(UUID_128_BIXBY_VOICE),    /* 128 bit UUID in Big Endian */
};

static const U8 BIXBY_VOICE_SPP_128UuidProtoDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(12),  /* Data element sequence, 12 bytes */ 

    /* Each element of the list is a Protocol descriptor which is a 
     * data element sequence. The first element is L2CAP which only 
     * has a UUID element.  
     */ 
    SDP_ATTRIB_HEADER_8BIT(3),   /* Data element sequence for L2CAP, 3 
                                  * bytes 
                                  */ 

    SDP_UUID_16BIT(PROT_L2CAP),  /* Uuid16 L2CAP */ 

    /* Next protocol descriptor in the list is RFCOMM. It contains two 
     * elements which are the UUID and the channel. Ultimately this 
     * channel will need to filled in with value returned by RFCOMM.  
     */ 

    /* Data element sequence for RFCOMM, 5 bytes */
    SDP_ATTRIB_HEADER_8BIT(5),

    SDP_UUID_16BIT(PROT_RFCOMM), /* Uuid16 RFCOMM */

    /* Uint8 RFCOMM channel number - value can vary */
    SDP_UINT_8BIT(RFCOMM_CHANNEL_BIXBY_VOICE)
};

/*
 * * OPTIONAL * Language BaseId List (goes with the service name).  
 */ 
static const U8 BIXBY_VOICE_SPP_128UuidLangBaseIdList[] = {
    SDP_ATTRIB_HEADER_8BIT(9),  /* Data Element Sequence, 9 bytes */ 
    SDP_UINT_16BIT(0x656E),     /* English Language */ 
    SDP_UINT_16BIT(0x006A),     /* UTF-8 encoding */ 
    SDP_UINT_16BIT(0x0100)      /* Primary language base Id */ 
};

/*
 * * OPTIONAL *  ServiceName
 */
static const U8 BIXBY_VOICE_SPP_128UuidServiceName[] = {
    SDP_TEXT_8BIT(8),          /* Null terminated text string */ 
    'U', 'U', 'I', 'D', '1', '2', '8', '\0'
};

/* SPP attributes.
 *
 * This is a ROM template for the RAM structure used to register the
 * SPP SDP record.
 */
static bt_sdp_record_attr_t BIXBY_VOICE_SPP_128UuidSdpAttributes[] = { // list attr id in ascending order

    SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, BIXBY_VOICE_SPP_128UuidClassId),

    SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, BIXBY_VOICE_SPP_128UuidProtoDescList),

    /* Language base id (Optional: Used with service name) */ 
    SDP_ATTRIBUTE(AID_LANG_BASE_ID_LIST, BIXBY_VOICE_SPP_128UuidLangBaseIdList),

    /* SPP service name*/
    SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), BIXBY_VOICE_SPP_128UuidServiceName),
};

void BIXBY_VOICE_SPP_Register128UuidSdpServices(uint8_t *service_id, bt_sdp_record_param_t *param)
{
    /* Register 128bit UUID SDP Attributes */
    *service_id = RFCOMM_CHANNEL_BIXBY_VOICE;

    param->attrs = (bt_sdp_record_attr_t *)(&BIXBY_VOICE_SPP_128UuidSdpAttributes[0]);
    param->attr_count = ARRAY_SIZE(BIXBY_VOICE_SPP_128UuidSdpAttributes);
    param->COD = BTIF_COD_MAJOR_PERIPHERAL;

    TRACE(2,"%s serviceId %d", __func__, *service_id);
}

//TODO: currently bixby architechture follow bes smartvoice arch.
AI_SPP_TO_ADD(AI_SPEC_BIXBY, BIXBY_VOICE_SPP_Register128UuidSdpServices);
#endif


