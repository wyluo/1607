/**
 ****************************************************************************************
 *
 * @file ant_system_api_demo.c
 *
 * @brief Definition of the functions used for ANT system api demo test code
 *
 * Copyright (c) 2015-2024 BES Technic.
 *
 ****************************************************************************************
 */

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#ifdef ANT_STACK_SUPPORT

#include <stdint.h>               // standard integer definitions
#include <stdbool.h>              // standard boolean definitions
#include "antsys_vnd.h"
#include "antsys_core.h"
#include "ant_system_api_demo.h"

#ifdef BTC_RAM_BASE_ADDR
#define ANTSYS_VND_OPS_ADDR                                           (BTC_RAM_BASE_ADDR + 0x40A4)
#define ANTSYS_CORE_CALLBACKS_ADDR                                    (BTC_RAM_BASE_ADDR + 0x4080)
#else
#error "Please define BTC_RAM_BASE_ADDR in makefile"
#endif

//SRAM address from vendor
antsys_vnd_ops_t * antsys_vnd_ops_p = (antsys_vnd_ops_t *) (ANTSYS_VND_OPS_ADDR);
antsys_core_callbacks_t* antsys_core_callbacks = (antsys_core_callbacks_t *) (ANTSYS_CORE_CALLBACKS_ADDR);

//JUST for test
bool test_flag_start = false;

enum bes_ant_test_idx
{
    BROADCAST_IDX, // 0
    SEARCH_IDX, // 1

    BES_ANT_IDX_MAX,
};
/*
 * INCLUDE FILES
 ****************************************************************************************
 */
_PATCH_COPY_INFO_ patch_text_t patch_text_info_com[] =
{
    {(uint32_t)&__patch_data_start__,(uint32_t)&__patch_flash_data_start__,(uint32_t)&__patch_data_size__},
    {(uint32_t)&__patch_text_start__,(uint32_t)&__patch_flash_text_start__,(uint32_t)&__patch_text_size__},
    {(uint32_t)&__ant_core_cb_section_start__,(uint32_t)&__ant_core_cb_section_flash_start__,(uint32_t)&__ant_core_cb_section_size__},
};

_PATCH_RAM_INFO_ patch_bss_t patch_bss_info_com[] =
{
    {(uint32_t)&__patch_bss_start__,(uint32_t)&__patch_bss_size__},
};

_PATCH_SEC_SIZE_INFO_ patch_sec_num_t patch_section_info =
{
    .copy_section_num = ((uint32_t)&__patch_copy_info_num__),
    .memset_section_num = ARRAY_LEN(patch_bss_info_com),
};

/*
 * VARIABLE DEFINITION
 *****************************************************************************************
 */
//vendor implement!! TRACE API will send HCI event to MCU
#define TRACE antsys_vnd_ops_p->ant_trace

static antsys_radio_config_t radio_tx_config;

static antsys_radio_config_t radio_rx_config;

struct ant_demo_sch_env_t bes_ant_sch_env[BES_ANT_IDX_MAX];

antsys_coex_params_t coex;
//implement in vendor core,will send HCI event to MCU
#define TRACE antsys_vnd_ops_p->ant_trace
/*
 * TEST demo code
 *****************************************************************************************
 */

//DEMO parameters for ANT TX test
#define ANTPKT1_RADIO_TRANSMIT_INTERVAL     (250000) // 250ms
#define ANTPKT1_RADIO_TRANSMIT_TIMEOUT      (144 + 50) // 18-byte OTA tx packet + margin
#define ANTPKT1_RADIO_FIRST_TX_DELAY        (5000) // 5ms
#define ANTPKT1_RADIO_SYNC_WORD             (0x0005B25) // ANT default network address
#define ANTPKT1_RADIO_RF_FREQ               (66) // 2466MHz
#define ANTPKT1_RADIO_TX_POWER_IDX          (3) // TX PWR IDX 3
#define ANTPKT1_RADIO_CRC_POLY              (0x00001021)
#define ANTPKT1_RADIO_CRC_INIT              (0x0000FFFF)

#define ANTPKT1_RADIO_WHITEN_POLY           (0X00001021)
#define ANTPKT1_RADIO_WHITEN_INIT           (0X0000FFFF)
#define ANTPKT1_ENC_OFFSET                  (0X0006)
#define ANTPKT1_PROTOCOL_PAYLOAD_LEN        (13)

#define ANTPKT1_BROADCAST_PRO               (40)
#define ANTPKT1_BROADCAST_MAX_EVENT_TIME    (20000)
#define ANTPKT1_RADIO_RX_TIMEOUT            (1000)
#define ANTPKT1_DATA_TYPE_OFFSET            (0X4)

uint8_t broadcast_data_buffer[ANTPKT1_PROTOCOL_PAYLOAD_LEN] = {0x21, 0x00, 0x01, 0x01, BROADCAST_DATA_TYPE,
    0x00, 0x01, 0x00 ,0x00, 0x00, 0x02, 0x01, 0xBC};

uint8_t ack_rsp_data_buffer[ANTPKT1_PROTOCOL_PAYLOAD_LEN] = {0x21, 0x00, 0x01, 0x01, ACK_RSP_DATA_TYPE,
    0x00, 0x00, 0xc6 ,0x63, 0xf7, 0xff, 0xb3, 0xd9};

uint8_t ant_rx_buffer[ANTPKT1_PROTOCOL_PAYLOAD_LEN] = {0x21, 0x00, 0x01, 0x01, BROADCAST_DATA_TYPE,
    0x00, 0x01, 0x00 ,0x00, 0x00, 0x02, 0x01, 0xBC};

uint8_t ant_enc_key[] = {0x0F, 0x0E, 0x0D, 0x0C, 0x0B, 0x0A, 0x09, 0x08, 0x07,
    0x06, 0x05, 0x04, 0x03, 0x02, 0x01, 0x00};

uint8_t ant_enc_ctr[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

void ant_tx_param_init(void)
{
    radio_tx_config.mode_flags  = ANTSYS_MODE_FLAG_TX;
    radio_tx_config.sync_word   = ANTPKT1_RADIO_SYNC_WORD;
    radio_tx_config.data        = broadcast_data_buffer;
    radio_tx_config.data_len    = ANTPKT1_PROTOCOL_PAYLOAD_LEN;
    radio_tx_config.rf_channel  = ANTPKT1_RADIO_RF_FREQ;
    radio_tx_config.tx_power    = ANTPKT1_RADIO_TX_POWER_IDX;
    radio_tx_config.crc_poly    = ANTPKT1_RADIO_CRC_POLY;
    radio_tx_config.crc_init    = ANTPKT1_RADIO_CRC_INIT;
    radio_tx_config.whiten_poly = ANTPKT1_RADIO_WHITEN_POLY;
    radio_tx_config.whiten_init = ANTPKT1_RADIO_WHITEN_INIT;
    radio_tx_config.enc_key     = ant_enc_key;
    radio_tx_config.enc_ctr     = ant_enc_ctr;
    radio_tx_config.enc_offset  = ANTPKT1_ENC_OFFSET;
}

void ant_rx_param_init(void)
{
    radio_rx_config.mode_flags  = ANTSYS_MODE_FLAG_RX;
    radio_rx_config.sync_word   = ANTPKT1_RADIO_SYNC_WORD;
    radio_rx_config.data        = ant_rx_buffer;
    radio_rx_config.data_len    = ANTPKT1_PROTOCOL_PAYLOAD_LEN;
    radio_rx_config.rf_channel  = ANTPKT1_RADIO_RF_FREQ;
    radio_rx_config.tx_power    = ANTPKT1_RADIO_TX_POWER_IDX;
    radio_rx_config.crc_poly    = ANTPKT1_RADIO_CRC_POLY;
    radio_rx_config.crc_init    = ANTPKT1_RADIO_CRC_INIT;
    radio_rx_config.whiten_poly = ANTPKT1_RADIO_WHITEN_POLY;
    radio_rx_config.whiten_init = ANTPKT1_RADIO_WHITEN_INIT;
    radio_rx_config.enc_key     = ant_enc_key;
    radio_rx_config.enc_ctr     = ant_enc_ctr;
    radio_rx_config.enc_offset  = ANTPKT1_ENC_OFFSET;
}

void ant_transmit_test_start(void)
{
    ant_tx_param_init();

    ant_rx_param_init();

    //first TX program time
    antsys_time_t temp_start_time = antsys_vnd_ops_p->get_sys_time() + ANTPKT1_RADIO_FIRST_TX_DELAY;
    radio_tx_config.start_time = temp_start_time;

    bes_ant_sch_env[BROADCAST_IDX].current_sch_type = ANCHOR_POINT_TX_TYPE;
    bes_ant_sch_env[BROADCAST_IDX].sub_sch_space = 1900; //1.9ms
    bes_ant_sch_env[BROADCAST_IDX].rx_win_size = 1000; //1ms

    //init activity schedule param
    bes_ant_sch_env[BROADCAST_IDX].sch_params.min_start = temp_start_time;
    bes_ant_sch_env[BROADCAST_IDX].sch_params.max_start = temp_start_time + ANTPKT1_RADIO_FIRST_TX_DELAY;
    bes_ant_sch_env[BROADCAST_IDX].sch_params.min_duration = 2600; //2.6ms
    bes_ant_sch_env[BROADCAST_IDX].sch_params.max_duration = 9500; //9.5ms
    bes_ant_sch_env[BROADCAST_IDX].sch_params.deadline = temp_start_time + ANTPKT1_BROADCAST_MAX_EVENT_TIME; //MAX event time

    antsys_blocked_info_t blocked_info;
    coex.link_id = BROADCAST_IDX;
    coex.priority = ANTPKT1_BROADCAST_PRO;
    coex.traffic_type = ANTSYS_TRAFFIC_TYPE_BROADCAST;
    bes_ant_sch_env[BROADCAST_IDX].sch_params.coex = &coex;

    antsys_vnd_ops_p->request_activity((const antsys_sched_params_t *)(&bes_ant_sch_env[BROADCAST_IDX].sch_params), &blocked_info);

    TRACE(1, "ANTS:TX demo start time=%d, type=%d\n", radio_tx_config.start_time, coex.traffic_type);
}
/*
 * LOCAL FUNCTIONS DEFINITION
 *****************************************************************************************
 */
//Running in BES BTC stask
void run_stack_task(void)
{
    if (test_flag_start)
    {
        ant_transmit_test_start();
        test_flag_start = false;
    }
}

void run_broadcast_sch_next_interval(void)
{
    //complete current activity
    antsys_vnd_ops_p->complete_activity();

    antsys_time_t next_start_time = bes_ant_sch_env[BROADCAST_IDX].last_anchor_point + ANTPKT1_RADIO_TRANSMIT_INTERVAL;
    // set next anchor point for TX
    radio_tx_config.start_time = next_start_time;
    // loading new rx off time
    radio_tx_config.timeout = next_start_time + ANTPKT1_RADIO_TRANSMIT_TIMEOUT;

    radio_tx_config.data = broadcast_data_buffer;
    // update sub-program space
    bes_ant_sch_env[BROADCAST_IDX].sub_sch_space = 1900; //1.9ms

    // update schedule type
    bes_ant_sch_env[BROADCAST_IDX].current_sch_type = ANCHOR_POINT_TX_TYPE;
    bes_ant_sch_env[BROADCAST_IDX].sch_params.min_start = next_start_time;
    bes_ant_sch_env[BROADCAST_IDX].sch_params.max_start = next_start_time; //no shift allowed
    bes_ant_sch_env[BROADCAST_IDX].sch_params.min_duration = 2600; //2.6ms
    bes_ant_sch_env[BROADCAST_IDX].sch_params.max_duration = 9500; //9.5ms
    bes_ant_sch_env[BROADCAST_IDX].sch_params.deadline = next_start_time + ANTPKT1_BROADCAST_MAX_EVENT_TIME; //MAX event time

    antsys_coex_params_t coex;
    coex.link_id = BROADCAST_IDX;
    coex.priority = ANTPKT1_BROADCAST_PRO;
    coex.traffic_type = ANTSYS_TRAFFIC_TYPE_BROADCAST;
    bes_ant_sch_env[BROADCAST_IDX].sch_params.coex = &coex;

    //TODO blocked case
    antsys_blocked_info_t blocked_info;
    antsys_vnd_ops_p->request_activity((const antsys_sched_params_t *)&bes_ant_sch_env[BROADCAST_IDX].sch_params, &blocked_info);
}

void run_broadcast_activity_process(const antsys_radio_result_t *result)
{


    antsys_result_t config_status = ANTSYS_ERR_NONE;

    switch (bes_ant_sch_env[BROADCAST_IDX].current_sch_type)
    {
        case ANCHOR_POINT_TX_TYPE:
        {
            // set next SUB-RX on time
            radio_rx_config.start_time = bes_ant_sch_env[BROADCAST_IDX].last_sch_time +
                bes_ant_sch_env[BROADCAST_IDX].sub_sch_space;

            // set SUB-RX off time
            radio_rx_config.sync_timeout = radio_rx_config.start_time + bes_ant_sch_env[BROADCAST_IDX].rx_win_size;

            config_status = antsys_vnd_ops_p->config_radio(&radio_rx_config);

            if (config_status == ANTSYS_ERR_NONE)
            {
                //update next sub space
                bes_ant_sch_env[BROADCAST_IDX].sub_sch_space = 1900; //1.5ms
                //update sub RX schedule type
                bes_ant_sch_env[BROADCAST_IDX].current_sch_type = SUB_RX_TYPE;
                //record last sch time
                bes_ant_sch_env[BROADCAST_IDX].last_sch_time = radio_rx_config.start_time;
            }
            else
            {
                //TODO
                //request activity for next interval or transition to SUB TX mode
            }
        }
        break;
        case SUB_RX_TYPE:
        {
            if (result->status == ANTSYS_RADIO_STATUS_NO_SYNC ||
                result->status == ANTSYS_RADIO_STATUS_BAD_CRC)
            {
                run_broadcast_sch_next_interval();
            }
            else if (result->status == ANTSYS_RADIO_STATUS_OK)
            {
                uint8_t rx_type = ant_rx_buffer[ANTPKT1_DATA_TYPE_OFFSET];
                if (rx_type == SLAVE_BROADCAST_DATA_TYPE || rx_type == ACK_RSP_DATA_TYPE)
                {
                    ant_swdiag_set(4);
                    ant_swdiag_clear(4);
                    run_broadcast_sch_next_interval();
                    //send to ANT host
                    antsys_vnd_ops_p->send_ant_rx_pkt_to_host(ant_rx_buffer, radio_rx_config.data_len);
                }
                else if(ant_rx_buffer[ANTPKT1_DATA_TYPE_OFFSET] == SLAVE_ACKNOWLEDEGED_DATA_TYPE)
                {
                    ant_swdiag_set(3);
                    ant_swdiag_clear(3);
                    // set next SUB-TX ON time
                    radio_tx_config.start_time = bes_ant_sch_env[BROADCAST_IDX].last_sch_time +
                        bes_ant_sch_env[BROADCAST_IDX].sub_sch_space;

                    // set next SUB-TX off time
                    radio_tx_config.timeout = radio_tx_config.start_time + ANTPKT1_RADIO_TRANSMIT_TIMEOUT;

                    //RSP acknowledge TX
                    radio_tx_config.data = ack_rsp_data_buffer;

                    config_status = antsys_vnd_ops_p->config_radio(&radio_tx_config);

                    if (config_status == ANTSYS_ERR_NONE)
                    {
                        //update SUB-RX schedule type
                        bes_ant_sch_env[BROADCAST_IDX].current_sch_type = SUB_TX_TYPE;
                        //record last sch time
                        bes_ant_sch_env[BROADCAST_IDX].last_sch_time = radio_tx_config.start_time;
                    }
                    //send to ANT host
                    antsys_vnd_ops_p->send_ant_rx_pkt_to_host(ant_rx_buffer, radio_rx_config.data_len);
                }
                else if (ant_rx_buffer[ANTPKT1_DATA_TYPE_OFFSET] == BURST_DATA_TYPE)
                {
                    //TODO
                }
            }
        }
        break;
        case SUB_TX_TYPE:
        {
            ant_swdiag_set(2);
            ant_swdiag_clear(2);
            run_broadcast_sch_next_interval();
        }
        default:
        {
            //TODO
        }
        break;
    }
}

void on_rng_complete(uint8_t *data)
{
    //TODO
    TRACE(1, "ANTS:%s\n",__func__);
}

void on_timer_triggered(antsys_timer_id_t timer)
{
    //TODO
    TRACE(1, "ANTS:%s\n",__func__);
}

void on_radio_op_complete(const antsys_radio_result_t *result)
{
    if (result != NULL)
    {
        TRACE(1, "ANTS:radio type %d cmp, status=%d, sync time=%d,rssi=%d\n",
            bes_ant_sch_env[BROADCAST_IDX].current_sch_type, result->status, result->sync_time, result->rssi);

        run_broadcast_activity_process(result);
    }
    else
    {
        // TODO ASSERT_ERR
        //ASSERT_ERR(0);
    }
}

void on_activity_blocked(antsys_blocked_info_t blocked_info)
{
    //TODO
    TRACE(1, "ANTS:%s\n",__func__);
}

void on_activity_started(const antsys_activity_info_t *info)
{
    if (info != NULL)
    {
        antsys_result_t config_status = ANTSYS_ERR_NONE;
        const antsys_radio_config_t * radio_config_ptr = NULL;

        switch (bes_ant_sch_env[BROADCAST_IDX].current_sch_type)
        {
            case ANCHOR_POINT_TX_TYPE:
            {
                radio_config_ptr = &radio_tx_config;
            }
            break;
            case ANCHOR_POINT_RX_TYPE:
            {
                radio_config_ptr = &radio_rx_config;
            }
            break;
            default:
            {
                // TODO ASSERT_ERR
                //ASSERT_ERR(0);
            }
            break;
        }

        uint32_t current_time = antsys_vnd_ops_p->get_sys_time();

        config_status = antsys_vnd_ops_p->config_radio(radio_config_ptr);

        TRACE(1, "ANTS:on start time=%d,config time=%d,sch time=%d,status=%d\n",
            current_time, radio_tx_config.start_time, info->earliest_radio, config_status);

        if (config_status == ANTSYS_ERR_NONE)
        {
            bes_ant_sch_env[BROADCAST_IDX].last_anchor_point = radio_config_ptr->start_time;
            bes_ant_sch_env[BROADCAST_IDX].last_sch_time = radio_config_ptr->start_time;
        }
        else
        {
            //TODO
        }
    }
    else
    {
        // TODO ASSERT_ERR
        //ASSERT_ERR(0);
    }
}

void on_activity_aborted(antsys_blocked_info_t blocked_info)
{
    //TODO
    TRACE(1, "ANTS:%s\n",__func__);
}

//HCI data from ANT host
antsys_result_t ant_tx_pkt_event_handler(uint8_t *data, uint16_t pkt_len)
{
    uint8_t status = ANTSYS_ERR_NONE;

    if (data != NULL && pkt_len > 0)
    {
        TRACE(1, "ANTS:%s\n",__func__);
        test_flag_start = true;
        if (antsys_vnd_ops_p->pend_stack_task != NULL)
        {
            antsys_vnd_ops_p->pend_stack_task();
        }
    }
    else
    {
        status = ANTSYS_ERR_BAD_PARAMS;
    }

    return status;
}
/*
 * Initialize ANT system core callback
 *****************************************************************************************
 */
_FIX_ANT_CORE_CB_RAM_ void antsys_core_callbacks_init(void)
{
    if (antsys_core_callbacks != NULL)
    {
        antsys_core_callbacks->run_stack_task           = run_stack_task;
        antsys_core_callbacks->on_rng_complete          = on_rng_complete;
        antsys_core_callbacks->on_timer_triggered       = on_timer_triggered;
        antsys_core_callbacks->on_radio_op_complete     = on_radio_op_complete;
        antsys_core_callbacks->on_activity_blocked      = on_activity_blocked;
        antsys_core_callbacks->on_activity_started      = on_activity_started;
        antsys_core_callbacks->on_activity_aborted      = on_activity_aborted;
        antsys_core_callbacks->ant_tx_pkt_event_handler = ant_tx_pkt_event_handler;
    }
}

/*
 * BES ANT SW profiling API
 *****************************************************************************************
 */

void ant_swdiag_set(uint32_t value)
{
    *(volatile uint32_t *)(REG_ANTIPCORE_BASE_ADDR + 0x64) |=  value;
}

void ant_swdiag_clear(uint32_t value)
{
    *(volatile uint32_t *)(REG_ANTIPCORE_BASE_ADDR + 0x64) &=  ~value;
}
#endif //ANT_STACK_SUPPORT