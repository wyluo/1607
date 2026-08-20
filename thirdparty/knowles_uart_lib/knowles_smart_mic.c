/*******************************************************************************
 * @file  knowles_smart_mic.c
 *
 * @brief This file contains usecase handling functions
 *
 * @see also knowles_uart.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 ******************************************************************************/
#include "knowles_smart_mic.h"
#include "knowles_vs.h"
#include "knowles_uart.h" //this is required just for iacore_uart_init and exit TODO:need to check

/********************** Macros  *************************/



/********************** Variables  *************************/
struct iacore_priv *iacore = NULL;

/* holds the defined keywords for respective usecases- idle,music,call */
char * idle_keywords[IDLE_KWD_MAX];
char * music_keywords[MUSIC_KWD_MAX];
char * call_keywords[CALL_KWD_MAX];

/********************** Proto-Types   *************************/
static void (*smart_mic_irq_enable)(void);
static void (*smart_mic_irq_disable)(void);
static void (*smart_mic_power_ctrl)(bool value);


/********************** Function Definitions   *************************/


int8 smart_mic_irq_enable_register(void (* cb)(void))
{
    smart_mic_irq_enable = cb;
    return 0;
}

int8 smart_mic_irq_disable_register(void (* cb)(void))
{
    smart_mic_irq_disable = cb;
    return 0;
}

int8 smart_mic_power_ctrl_register(void (* cb)(bool))
{
    smart_mic_power_ctrl = cb;
    return 0;
}

void iacore_irq_enable()
{
    smart_mic_irq_enable();
}

void iacore_irq_disable()
{
    smart_mic_irq_disable();
}

void iacore_power_ctrl(bool value)
{
    smart_mic_power_ctrl(value);
}

struct iacore_priv* iacore_get_priv_struc(void)
{
    if (NULL != iacore) {
        return iacore;
    }
    else {
        return NULL;
    }
}

uint8 iacore_get_usecase()
{
    return (iacore->usecase);
}

void iacore_set_fw_state(uint8 state)
{
    iacore->fw_state = state;
}

int8 iacore_event_status()
{
    uint32 cmd, event_type;
    int rc;

    cmd = IA_GET_EVENT_CMD;
    rc = iacore_uart_cmd( cmd, &event_type );
    if (rc) {
        KNOWLES_SMART_MIC_DEBUG("Error reading IRQ event %d\n", rc);
        return rc;
    }
    KNOWLES_SMART_MIC_DEBUG("event 0x%08lx\n", event_type);

    event_type &= IA_MASK_INTR_EVENT;

    return event_type;
}

int8 iacore_get_kw_markers(uint32_t *kw_start_index, uint32_t *kw_end_index)
{
    uint32 cmd, resp;

    cmd = IA_GET_KWD_MARKER;
    cmd = cmd << 16 | IA_START_MARKER;
    if (iacore_uart_cmd(cmd, &resp)) {
        KNOWLES_SMART_MIC_DEBUG("%s Error reading KW Start marker \n", __func__);
        return -1;
    }

    (*kw_start_index) = (uint16_t) (resp & 0x0000FFFF);

    cmd = IA_GET_KWD_MARKER;
    cmd = cmd << 16 | IA_END_MARKER;
    if (iacore_uart_cmd( cmd, &resp)) {
        KNOWLES_SMART_MIC_DEBUG("%s Error reading KW Start marker \n", __func__);
        return -1;
    }

    (*kw_end_index) = (uint16_t)(resp & 0x0000FFFF);

    /*Adjusting marker for discrading first frame in flow control */
    (*kw_start_index) -= 1;
    (*kw_end_index) -=1;

    //convert to number of samples
    *kw_start_index = *kw_start_index * iacore->voice_sense->params.no_of_samples_per_frame;
    *kw_end_index = *kw_end_index * iacore->voice_sense->params.no_of_samples_per_frame;

    return 0;
    
}

void iacore_get_nextchunk_cmd(uint8 *nextchunk_cmd)
{
    uint32 cmd;

    cmd = IA_GET_NEXTCHUNK_CMD;
    cmd = cmd << 16 | ( iacore->voice_sense->params.no_of_samples_per_frame * 2 );
    uint32_to_uint8_array(cmd,nextchunk_cmd);
}

#define HEADER_SIZE ( 8 )
#define FOOTER_SIZE ( 12 )
uint32 FRAME_SIZE; // this is just variable
uint32 kw_curr_fc = 0;
uint32 kw_end_fc = 0;
uint32 kw_start_fc = 0;

int32 kw_previous_fc = -1;
int32 prev_counter =-1;

bool footer_read_done = true;
uint16 payload_length_to_read = 0;         //holds number of stream header payload bytes to read
uint8 header_length_to_read = HEADER_SIZE;  //holds number of header bytes to read
uint8 footer_length_to_read = FOOTER_SIZE;
uint8* local_buf = NULL;

/*
in_buf      - Input Buffer
out_buf     - Output Buffer
in_buf_size - in_buf size
found       - true if complete packet is available on out_buf
            - false complete packet is not available
*/
void knowles_stream_header_parser_init(uint32 framesize)
{

    TRACE(1,"KN: %s\n",__func__);

    FRAME_SIZE = framesize; 

    //allocate only once, since there is no actual free API to free and reallocate
    if (local_buf == NULL) {
        local_buf = (uint8 *)app_smart_mic_mempool_malloc(framesize);
    }

    kw_curr_fc = 0;
    kw_end_fc = 0;
    kw_start_fc = 0;
    kw_previous_fc = -1;
    prev_counter =-1;
    footer_read_done = true;
    payload_length_to_read = 0;
    header_length_to_read = HEADER_SIZE;    //holds number of header bytes to read
    footer_length_to_read = FOOTER_SIZE;
}

int8 knowles_stream_header_parser( uint8 *in_buf, uint8 *out_buf, uint32 in_buf_size, uint8 *found, uint32 *kw_start_index, uint32 *kw_end_index, bool *is_markers_read_done)
{
    static uint8 sync_byte[ 2 ] = { 0x12, 0x34 };       //stream header sync byte
    static uint32 local_buf_ptr = 0;                //local buffer pointer

    static uint8 temp_header[ HEADER_SIZE ];                //temp_header to hold the header
    static uint8 temp_footer[FOOTER_SIZE];

    uint32 in_buf_ptr = 0;                          //input buffer pointer
    //uint8 endpoint_id, samplerate, packet_counter;      //variables to hold header info
    uint8 packet_counter;                       //variables to hold header info
    uint16 payload_length;                              //variable to hold payload length


    while( in_buf_ptr < in_buf_size ) {             // loop through complete in_buf

        if( payload_length_to_read ) {          // if we have payload to read
            //TRACE(1,"payload length to read %d\n",payload_length_to_read);

            if ( ( in_buf_ptr + payload_length_to_read ) <= in_buf_size ) {         //complete payload is available in in_buf
                //TRACE(0,"complete payload available\n");

                if( ( local_buf_ptr + payload_length_to_read ) < FRAME_SIZE ) {         //complete payload available in in_buf can fit in local buffer
                    //printf("complete payload can fit in local buf\n");
                    memcpy( local_buf + local_buf_ptr, in_buf + in_buf_ptr, payload_length_to_read );
                    in_buf_ptr += payload_length_to_read;
                    local_buf_ptr += payload_length_to_read;
                    payload_length_to_read = 0;
                    memset( temp_header, 0 , HEADER_SIZE );

                } else {          //complete payload available in in_buf cannot fit in local buffer.
                    //TRACE(1,"complete payload can not fit in local buf %d \n",in_buf_ptr);
                    memcpy( local_buf + local_buf_ptr, in_buf + in_buf_ptr, ( FRAME_SIZE - local_buf_ptr ) );
                    memcpy( out_buf, local_buf, FRAME_SIZE );
                    ( *found )++; 
                    in_buf_ptr += ( FRAME_SIZE - local_buf_ptr );
                    payload_length_to_read -= ( FRAME_SIZE - local_buf_ptr );
                    local_buf_ptr = 0;
                    memcpy( local_buf + local_buf_ptr, in_buf + in_buf_ptr, payload_length_to_read );
                    local_buf_ptr += payload_length_to_read;
                    in_buf_ptr += payload_length_to_read;
                    payload_length_to_read = 0;
                    //printf("complete payload can not fit in local buf2 %d \n",in_buf_ptr);
                    memset( temp_header, 0, HEADER_SIZE );
                }

                //complete payload is available so check for footer
                //printf("in_buf_ptr %d\n",in_buf_ptr);
                memset( temp_footer, 0, FOOTER_SIZE );
                footer_read_done = false;

            } else {      // if complete payload is not available in in_buf only (in_buf_size - in_buf_ptr)
                //TRACE(0,"half payload available\n");

                if( ( local_buf_ptr + ( in_buf_size - in_buf_ptr ) )  < FRAME_SIZE ) {      // if data in in_buff can fit in local buffer
                    //TRACE(1,"half payload can fit in local buf %d\n",in_buf_ptr);
                    memcpy( local_buf + local_buf_ptr, in_buf + in_buf_ptr, ( in_buf_size - in_buf_ptr ) );
                    local_buf_ptr += ( in_buf_size - in_buf_ptr );
                    payload_length_to_read -= ( ( in_buf_size - in_buf_ptr ) );
                    in_buf_ptr += ( in_buf_size - in_buf_ptr );

                } else {          //if data in in_buff can not fit in local buffer
                    //TRACE(1,"half payload can not fit in local buf %d \n",in_buf_ptr);
                    memcpy( local_buf + local_buf_ptr, in_buf + in_buf_ptr, ( FRAME_SIZE - local_buf_ptr ) );
                    memcpy( out_buf, local_buf, FRAME_SIZE );
                    payload_length_to_read -= ( FRAME_SIZE - local_buf_ptr );
                    in_buf_ptr += ( FRAME_SIZE - local_buf_ptr );
                    local_buf_ptr = 0;
                    memcpy( local_buf + local_buf_ptr, in_buf + in_buf_ptr, ( in_buf_size - in_buf_ptr ) );
                    payload_length_to_read -= ( in_buf_size - in_buf_ptr );
                    local_buf_ptr += ( in_buf_size - in_buf_ptr );
                    in_buf_ptr += ( in_buf_size - in_buf_ptr );
                    ( *found )++;
                    //TRACE(2,"payload length to read %d ibuf ptr %d\n",payload_length_to_read,in_buf_ptr);

                }
            }
        }  else {      //we don't have payload to read, check for header

            if((!footer_read_done) && (iacore->fw_state == VS_BURSTING)) {
                //TRACE(1,"footer_length_to_read %d\n",footer_length_to_read);

                if( (in_buf_ptr + footer_length_to_read) < in_buf_size) {       //complete footer available
                    memcpy( temp_footer + ( FOOTER_SIZE - footer_length_to_read ), in_buf + in_buf_ptr, footer_length_to_read );
                    in_buf_ptr += footer_length_to_read;
                    footer_length_to_read = FOOTER_SIZE;
                    footer_read_done = true;

                    kw_curr_fc = (short) temp_footer[3];
                    kw_curr_fc <<= 8;
                    kw_curr_fc |= (short) temp_footer[2];
                    kw_curr_fc <<= 8;
                    kw_curr_fc |= (short) temp_footer[1];
                    kw_curr_fc <<= 8;
                    kw_curr_fc |= (short) temp_footer[0];

                    kw_end_fc = (short) temp_footer[7];
                    kw_end_fc <<= 8;
                    kw_end_fc |= (short) temp_footer[6];
                    kw_end_fc <<= 8;
                    kw_end_fc |= (short) temp_footer[5];
                    kw_end_fc <<= 8;
                    kw_end_fc |= (short) temp_footer[4];

                    kw_start_fc = (short) temp_footer[11];
                    kw_start_fc <<= 8;
                    kw_start_fc |= (short) temp_footer[10];
                    kw_start_fc <<= 8;
                    kw_start_fc |= (short) temp_footer[9];
                    kw_start_fc <<= 8;
                    kw_start_fc |= (short) temp_footer[8];
                    //DUMP8("%02x ",temp_footer,12);

                    if(kw_curr_fc != (kw_previous_fc+1)) {
                        TRACE(2,"\n\n\n\n###### missing frame counter cur %d pre %d #######\n\n\n\n\n",kw_curr_fc,kw_previous_fc);
                    }
                    kw_previous_fc = kw_curr_fc;

                    //TRACE(3,"#### < CUR_FC : END_FC : START_FC > = <%5d : %5d : %5d> ####\n", kw_curr_fc, kw_end_fc, kw_start_fc );

                    *kw_start_index = kw_start_fc * iacore->voice_sense->params.no_of_samples_per_frame;
                    *kw_end_index = kw_end_fc * iacore->voice_sense->params.no_of_samples_per_frame;
                    *is_markers_read_done = true;

                } else {
                    //TRACE(1,"#####Got Half Footer available %d \n",in_buf_ptr);
                    memcpy( temp_footer + ( FOOTER_SIZE - footer_length_to_read ), in_buf + in_buf_ptr, in_buf_size - in_buf_ptr );
                    footer_length_to_read -= (in_buf_size - in_buf_ptr);
                    in_buf_ptr += (in_buf_size - in_buf_ptr);
                    continue;
                    //return 0;
                }



            }

            if( header_length_to_read != HEADER_SIZE ) {            //Check if we got half header in the previous frame
                //TRACE(1,"reading rest header %d\n",header_length_to_read);
                memcpy( temp_header + ( HEADER_SIZE - header_length_to_read ), in_buf + in_buf_ptr, header_length_to_read );
                in_buf_ptr += header_length_to_read;
                header_length_to_read = HEADER_SIZE;                //reset  header_length_to_read
                goto decode_header_bytes;                           //we read complete header jump to decode
            }
            //printf("looking for header\n");
            do {        // look for sync bytes
                temp_header[0] = temp_header[1];
                if( ( in_buf_ptr + 1 ) < in_buf_size ) {
                    memcpy( &temp_header[1], in_buf+in_buf_ptr, 1 );
                    in_buf_ptr += 1;
                } else {
                    return 0;
                }
            } while ( !( ( temp_header[0] == sync_byte[0] ) && ( temp_header[1] == sync_byte[1] ) ) );

            // got the sync bytes
            header_length_to_read -= 2;

            if( ( in_buf_ptr + header_length_to_read ) < in_buf_size ) {    //check remaining header is available in in_buf
                //TRACE(0,"got full Header\n");
                memcpy( ( temp_header + ( HEADER_SIZE - header_length_to_read ) ), in_buf+in_buf_ptr, header_length_to_read );
                in_buf_ptr += header_length_to_read;
                header_length_to_read = HEADER_SIZE;

            } else {        // only half header is available in in_buf
                //TRACE(0,"Half Header\n");
                memcpy( temp_header + ( HEADER_SIZE - header_length_to_read ), in_buf + in_buf_ptr, ( in_buf_size - in_buf_ptr ) );
                header_length_to_read -= ( in_buf_size - in_buf_ptr );
                in_buf_ptr += ( in_buf_size - in_buf_ptr );
                //return 0;
                continue;
            }

    decode_header_bytes:
            /* Get the endpoint ID */
            //endpoint_id = temp_header[2];

            /* Get the stream sample rate */
            //samplerate = ( ( temp_header[3] & 0xF0 ) >> 4 );

            /* Get stream packet counter */
            packet_counter = temp_header[3] & 0x0F;

            if(packet_counter != ((prev_counter +1) % 16)) {
                TRACE(2,"\n\n\n\n###### missing Packets cur %d pre %d #######\n\n\n\n\n",packet_counter,prev_counter);
            }
            prev_counter = packet_counter;
            /* Get the stream payload length */
            payload_length = ( temp_header[5] << 8 ) | temp_header[4];

            switch ( payload_length ) {
                case 80:
                case 128:
                case 160:
                case 256:
                case 512:
                case 320:
                case 480:
                case 640:
                case 1280:
                    break;

                default:
                    payload_length = 0;
            } // switch ( payload_length )
            payload_length_to_read = payload_length;
            //TRACE(4,"#### Frame found - <ID : SMPL_RATE : PKT # : LEN > = <%5d : %5d : %5d : %5d> ####\n", endpoint_id, samplerate, packet_counter, payload_length );
        }
    }
    return 0;
}



/****************************************************************************
NAME
    iacore_handle_usecase

DESCRIPTION
    handles usecases - idle,music,call,stdmic

RETURNS
    nothing
*/
void iacore_handle_usecase(uint8 current_usecase)
{
    uint8 i;

    KNOWLES_SMART_MIC_DEBUG("iacore_handle_usecase %d\n", current_usecase);
    switch(current_usecase) {
        case NONE:
            KNOWLES_SMART_MIC_DEBUG("usecase NONE\n");
            iacore->usecase = NONE;
            firmware_state_machine(FW_SLEEP);
        break;

        case IDLE:          
            KNOWLES_SMART_MIC_DEBUG("usecase IDLE\n");
           
            /*usecase is changed?*/
            if((iacore->usecase != current_usecase) && ( iacore->usecase != BURSTING)) {
                iacore->voice_sense->kw_model_loaded = FALSE;
                KNOWLES_SMART_MIC_DEBUG("reload keywords\n");
            }

            if(iacore->voice_sense->kw_model_loaded == FALSE) {
                /* get the idle keywords */
                for(i=0; i<(IDLE_KWD_MAX-1); i++) {
                    iacore->voice_sense->kw[i] = idle_keywords[i];
                }
                iacore->voice_sense->kw_count = (IDLE_KWD_MAX-1);
            }

           iacore->usecase = IDLE;

            if ((iacore->voice_sense->params.vad != IA_MIC_VAD) || (iacore->voice_sense->kw_model_loaded == FALSE)) {
                firmware_state_machine(FW_LOADED);
            }
            /* set firmware state machine to VS sleep */
            firmware_state_machine(VS_SLEEP);

            iacore_irq_enable();
        break;

#ifdef CALL_ANSWER_IGNORE_KWD
        case CALL:
                KNOWLES_SMART_MIC_DEBUG(("usecase Incoming CALL\n"));

                /*usecase is changed?*/
                if((iacore->usecase != current_usecase) && ( iacore->usecase != BURSTING)) {
                    iacore->voice_sense->kw_model_loaded = FALSE;
                    KNOWLES_SMART_MIC_DEBUG(("reload keywords\n"));
                }

                if(iacore->voice_sense->kw_model_loaded == FALSE) {
                    /* get the idle keywords */
                    for(i=0; i< (CALL_KWD_MAX-1); i++) {
                        iacore->voice_sense->kw[i] = call_keywords[i];
                    }
                    iacore->voice_sense->kw_count = (CALL_KWD_MAX-1);
                }
                iacore->usecase = CALL;

                if ((iacore->voice_sense->params.vad != IA_MIC_VAD) || (iacore->voice_sense->kw_model_loaded == FALSE)) {
                   firmware_state_machine(FW_LOADED);
                }
                /* set firmware state machine to VS sleep */
                firmware_state_machine(VS_SLEEP);
                iacore_irq_enable();
            break;
#endif

        case STDMIC:
            KNOWLES_SMART_MIC_DEBUG("usecase STDMIC\n");
            iacore->usecase = STDMIC;
            iacore_irq_disable();
            /* no keywords configure IA610 as standard PDM mic*/
            if((iacore->multimic == SHARED_TWO_MIC) || (iacore->multimic == COMBINED_TWO_MIC)) {
                /* set firmware state machine to SW bypass */
                firmware_state_machine( SW_BYPASS);
            } else {
#ifdef KNOWLES_I2S_INTERFACE
                firmware_state_machine(SW_BYPASS);
#else
                /* set firmware state machine to PDM bypass */
                firmware_state_machine(FW_HW_BYPASS);
#endif
            }
        break;

         case BURSTING:
            KNOWLES_SMART_MIC_DEBUG("usecase BURSTING\n");
            iacore->usecase = BURSTING;
            iacore_irq_disable();
            if(iacore->fw_state == VS_SLEEP) {
                 firmware_state_machine(IO_STREAMING);
            } else {
                /* set firmware state machine to PDM bypass */
                firmware_state_machine(VS_BURSTING);
            }
        break;
    }
}


int8 iacore_init(void)
{
    /* Initialize the memory pool */
    app_smart_mic_mempool_init();

    /* Create iacore private-data structure */
    iacore = (struct iacore_priv*)app_smart_mic_mempool_malloc(sizeof(struct iacore_priv));
    if (!iacore) {
        KNOWLES_SMART_MIC_DEBUG("[%s] Creating iacore private data structure failed\n\r", __func__);
        return -ENOMEM;
    }
    else {
        KNOWLES_SMART_MIC_DEBUG("[%s]iacore_addr=%x  malloc_len=%d",__func__, iacore,sizeof(struct iacore_priv));
    }

    /* Initialize UART */
    iacore->dev_data = iacore_uart_init();
    if (iacore->dev_data == NULL) {
        KNOWLES_SMART_MIC_DEBUG("%s(): iacore uart init failed\n", __func__);
        return -ENOMEM;
    }

    /* Initialize Voice Sense variables */
    iacore->voice_sense = iacore_vs_init();
    if (iacore->voice_sense == NULL) {
        KNOWLES_SMART_MIC_DEBUG("%s(): voice sense init failed \n",__func__);

        iacore_uart_exit(iacore->dev_data);

        return -ENOMEM;
    }

#if defined (VOICEWAKE_ALGO_ID_A5)
    //IDLE usecase
#ifdef  IDLE_ALEXA_KWD
    idle_keywords[IDLE_ALEXA_SEARCH-1]= "knowles_firmware/sensory_algo/alexa_search.bin";
    idle_keywords[IDLE_ALEXA-1]= "knowles_firmware/sensory_algo/alexa_am.bin";
#endif

    //CALL usecase
#ifdef CALL_ANSWER_IGNORE_KWD
    call_keywords[CALL_ANSWER_IGNORE_SEARCH-1]= "knowles_firmware/sensory_algo/answer_ignore_search.bin";
    call_keywords[CALL_ANSWER_IGNORE-1]= "knowles_firmware/sensory_algo/answer_ignore_am.bin";
#endif

#elif defined (VOICEWAKE_ALGO_ID_AE)
    //IDLE usecase
#ifdef  IDLE_ALEXA_KWD
    idle_keywords[IDLE_ALEXA-1]= "knowles_firmware/retune_algo/alexa.bin";
#endif

//CALL useacse
#ifdef CALL_ANSWER_IGNORE_KWD
    call_keywords[CALL_ANSWER_IGNORE-1]= "knowles_firmware/retune_algo/answer_ignore.bin";
#endif

#else
#ifdef  IDLE_ALEXA_KWD
    idle_keywords[IDLE_ALEXA-1]= "knowles_firmware/knowles_algo/alexa.bin";
#endif

    //CALL useacse
#ifdef CALL_ANSWER_IGNORE_KWD
    call_keywords[CALL_ANSWER-1]= "knowles_firmware/knowles_algo/answer.bin";
    call_keywords[CALL_IGNORE-1]= "knowles_firmware/knowles_algo/ignore.bin";
#endif
#endif

    iacore->fw_state                = POWER_OFF;
    iacore->active_route_set        = FALSE;
    iacore->low_latency_route_set   = FALSE;
    iacore->use_preset              = TRUE;
    iacore->multimic                = ONE_MIC;
    iacore->alexa_playback_active   = FALSE;

    return EOK;
}


void iacore_exit(void)
{
    KNOWLES_SMART_MIC_DEBUG("[%s]\n", __func__);

    iacore_uart_exit(iacore->dev_data);

    iacore_vs_exit(iacore->voice_sense);

    if(iacore) {
        app_smart_mic_mempool_free( iacore, sizeof(iacore));
        iacore = NULL;
    }

    /* Clean the pool memory */
    app_smart_mic_mempool_init();
}
