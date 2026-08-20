#include "cmsis_os.h"
#include "stdint.h"
#include "stdbool.h"
#include "string.h"
#include "cmsis_nvic.h"
#include "app_ai_if_config.h"
//#include "hal_timer_raw.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "app_thread.h"
#include "app_thirdparty.h"
#include "app_key.h"

#include "Knowles_mic_demo.h"
#include "knowles_smart_mic.h"
#include "Knowles_mic_communication.h"
#include "knowles_uart.h"
#include "apps.h"

#ifdef __AI_VOICE__
#include "ai_control.h"
#endif

extern "C" void analog_aud_mickey_enable(bool en);

const struct HAL_IOMUX_PIN_FUNCTION_MAP app_smart_mic_irq_pin_cfg = {
#ifdef CHIP_BEST2300P
    HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLUP_ENABLE
#elif CHIP_BEST2300
    HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLUP_ENABLE
#endif
};

static void smart_mic_module_init(bool on,void *param);
static void smart_mic_module_deinit(bool on,void *param);
static void smart_mic_handle_state(enum sink_state pNewState,void *param);
static int smart_mic_proc(APP_MESSAGE_BODY *msg_body);
static void smart_mic_message_send(enum iacore_message message_id );
static void smart_mic_interrupt_event_handle(enum HAL_GPIO_PIN_T pin);
static void hal_smart_mic_irq_pin_enable();
static void hal_smart_mic_irq_pin_disable();
static void hal_smart_mic_power_ctrl(bool value);


static void hal_smart_mic_power_ctrl(bool value)
{
    //if using any GPIO for power instaed of VMIC add GPIO toggle here
    analog_aud_mickey_enable(value);
    TRACE(1,"smart mic power enable/disable : %d \n",value);
}

static void hal_smart_mic_irq_pin_disable()
{
    struct HAL_GPIO_IRQ_CFG_T gpiocfg;

    if (app_smart_mic_irq_pin_cfg.pin != HAL_IOMUX_PIN_NUM) {

        gpiocfg.irq_enable = false;
        gpiocfg.irq_debounce = false;
        gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
        gpiocfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
        gpiocfg.irq_handler = NULL;
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)(app_smart_mic_irq_pin_cfg.pin), HAL_GPIO_DIR_IN, 1);
        hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)(app_smart_mic_irq_pin_cfg.pin), &gpiocfg);
        TRACE(0,"HS: hal_smart_mic_irq_pin_disabled \n");
    }
}

static void hal_smart_mic_irq_pin_enable()
{
    struct HAL_GPIO_IRQ_CFG_T gpiocfg;

    if (app_smart_mic_irq_pin_cfg.pin != HAL_IOMUX_PIN_NUM) {

        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&app_smart_mic_irq_pin_cfg, 1);

        gpiocfg.irq_enable = true;
        gpiocfg.irq_debounce = true;
        gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
        gpiocfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
        gpiocfg.irq_handler = smart_mic_interrupt_event_handle;
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)app_smart_mic_irq_pin_cfg.pin, HAL_GPIO_DIR_IN, 1);
        hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)(app_smart_mic_irq_pin_cfg.pin), &gpiocfg);
        TRACE(0,"HS: hal_smart_mic_irq_pin_enabled \n");
    }
}

static void smart_mic_interrupt_event_handle(enum HAL_GPIO_PIN_T pin)
{
    TRACE(0,"HS: Knowles Voice Wake Event!!!!!\n");
    hal_smart_mic_irq_pin_disable();
    smart_mic_message_send(BES_KEYWORD);
}

void smart_mic_stream_header_parser_init(uint32_t framesize)
{
    knowles_stream_header_parser_init((uint32)framesize);
}

void smart_mic_stream_header_parser( uint8_t *in_buf, uint8_t *out_buf, size_t in_buf_size, uint8_t * found , uint32_t *kw_start_index, uint32_t *kw_end_index, bool *is_markers_read_done)
{
    knowles_stream_header_parser( (uint8 *)in_buf, (uint8 *)out_buf, (uint32)in_buf_size,(uint8 *) found ,(uint32 *) kw_start_index, (uint32 *)kw_end_index, (bool *)is_markers_read_done );
}

void smart_mic_get_kw_markers(uint32_t *kw_start_index, uint32_t *kw_end_index, bool *is_markers_read_done)
{
    iacore_get_kw_markers(kw_start_index,kw_end_index);
    *is_markers_read_done = true;
}

void smart_mic_get_nextchunk_cmd(uint8_t*nextchunk_cmd)
{
    iacore_get_nextchunk_cmd(nextchunk_cmd);
}

static void smart_mic_message_send(enum iacore_message message_id )
{
    APP_MESSAGE_BLOCK msg;
    msg.mod_id = APP_MODULE_SMART_MIC;
    msg.msg_body.message_Param0 = message_id;
    msg.msg_body.message_Param1 = 0;
    app_mailbox_put(&msg);
}


extern uint32_t kw_start_index;
extern uint32_t kw_end_index;
extern bool is_markers_read_done;

#define APP_UART_FLOW_CONTROL_TIMEOUT_INTERVEL  (8)
extern osTimerId app_uart_flow_control_timeout_timer_id;
extern void bt_key_handle_func_key(enum APP_KEY_EVENT_T event);

static int smart_mic_proc(APP_MESSAGE_BODY *msg_body)
{
    uint8_t event_id;
#ifdef __AI_VOICE__
    int ret = 0;
#endif
    TRACE(1,"Smart_mic_proc enter %d", msg_body->message_Param0);
    switch (msg_body->message_Param0) {
        case IA61X_NONE:
            iacore_handle_usecase(NONE);
        break;

        case IA61X_IDLE:
            iacore_handle_usecase(IDLE);
        break;

#ifdef CALL_ANSWER_IGNORE_KWD
        case IA61X_CALL:
            iacore_handle_usecase(CALL);
        break;
#endif

        case IA61X_STDMIC:
            iacore_handle_usecase(STDMIC);
        break;

        case IA61X_BURSTING:
            iacore_handle_usecase(BURSTING);
            osTimerStart(app_uart_flow_control_timeout_timer_id, APP_UART_FLOW_CONTROL_TIMEOUT_INTERVEL);
        break;

        case  BES_KEYWORD:
            iacore_set_fw_state(VS_MODE);
            /* Check which kw is detected */
            event_id = (uint8_t)iacore_event_status();
            TRACE(1,"Knowles Event Id %d\n",event_id);
            
            switch(iacore_get_usecase()) {
                case IDLE:
                    switch(event_id) {
#ifdef  IDLE_ALEXA_KWD
                        case KW_ID_ALEXA:
                            TRACE(0,"ALEXA!!!");
                            iacore_handle_usecase(BURSTING);
                            smart_mic_get_kw_markers(&kw_start_index, &kw_end_index, &is_markers_read_done);

#ifdef __AI_VOICE__
                            ret = ai_function_handle(CALLBACK_WAKE_UP, NULL ,0);
                            if(ret==1) {
                                if(!bes_bt_me_is_device_profile_connected()) {
                                    audio_player_play_prompt(AUD_ID_BT_DIS_CONNECT, 0);
                                }
                                TRACE(0,"wakeup returned 1\n");
                                smart_mic_message_send(IA61X_IDLE); //since this is under IDLE state send message with IA61X_IDLE
                            } else if(ret==2) {
                                TRACE(0,"SCO MODE,DO NOTHING!!!");
                                smart_mic_message_send(IA61X_IDLE); //since this is under IDLE state send message with IA61X_IDLE
                            } else {
#ifdef __AMA_VOICE__
#if AMA_WAKEUP_TYPE==AMA_KEYWORD_WAKEUP
                            //iacore_handle_usecase(BURSTING);
                            //smart_mic_message_send(IA61X_BURSTING);
#endif
#endif
#ifdef __DMA_VOICE__
#ifndef DMA_PUSH_TO_TALK
                            TRACE(0,"DMA BURST");
                            //smart_mic_message_send(IA61X_BURSTING);
#endif
#endif
                            }
#endif
                            msleep(30);
                            smart_mic_message_send(IA61X_IDLE); //since this is under IDLE state send message with IA61X_IDLE
                        break;
#endif

                        default:
                        break;
                    }
                break;

#ifdef CALL_ANSWER_IGNORE_KWD
                case CALL:
                    switch(event_id) {
                        case KW_ID_ANSWER:
                            TRACE(0,"ANSWER CALL!!!");
                            bt_key_handle_func_key(APP_KEY_EVENT_CLICK);
                        break;

                        case KW_ID_IGNORE:
                            TRACE(0,"IGNORE CALL!!!");
                            bt_key_handle_func_key(APP_KEY_EVENT_LONGPRESS);
                        break;
                        default:
                        break;
                    }
                    smart_mic_message_send(IA61X_CALL);
                break;
#endif
                default:
                break;
            }
        break;

        default:
        break;
    }

    return 0;
}

static void smart_mic_handle_state(enum sink_state pNewState,void *param)
{
    if(pNewState == deviceLimbo) {
        //do nothing, this is logically powered off
    }
    else if((pNewState == deviceActiveCallSCO) || (pNewState == deviceActiveCallNoSCO)) {
        /* In active call switch IA610 to PDMBypass for standard mic usecase */
        smart_mic_message_send(IA61X_STDMIC);
        KNOWLES_SMART_MIC_DEBUG("call sco\n");
    }
    else if(pNewState == deviceBursting) {
        smart_mic_message_send(IA61X_BURSTING);
    }
#ifdef CALL_ANSWER_IGNORE_KWD
    else if ((pNewState == deviceIncomingCallEstablish)) {
        TRACE(0,"Loading Incoming call KWs\n\r");
        smart_mic_message_send(IA61X_CALL);
    }
#endif
    else if((pNewState == deviceConnectable) || (pNewState == deviceConnDiscoverable) || (pNewState == deviceConnected)|| (pNewState ==deviceCallEnd) || 
        (pNewState == deviceIncomingCallEstablish) || (pNewState == deviceA2DPStreaming)) {
            TRACE(0,"Loading Idle case related KWs\n\r");
            smart_mic_message_send(IA61X_IDLE);
    }
    else {
        TRACE(0,"There is no action required for other states\n");
    }
}

static void smart_mic_module_init(bool on,void *param)
{
    if(on) {

        TRACE(0,"\n\n\n  BES2000_IA61X Version BT_v1.0 \n\n\n");

        iacore_init();
        //analog_aud_mickey_enable(true);//open VMIC FOR IA610
        smart_mic_uart_init_transport();

        app_set_threadhandle(APP_MODULE_SMART_MIC, smart_mic_proc);

        smart_mic_power_ctrl_register(hal_smart_mic_power_ctrl);
        //smart_mic_power_ctrl_register(analog_aud_mickey_enable);
        smart_mic_irq_enable_register(hal_smart_mic_irq_pin_enable);
        smart_mic_irq_disable_register(hal_smart_mic_irq_pin_disable);
        
        smart_mic_uart_discard_rxbytes_register(smart_mic_cancel_input);
        smart_mic_configure_uart_dev_register(smart_mic_uart_configure_transport);
        smart_mic_uart_write_register(smart_mic_send_data);
        smart_mic_uart_read_register(smart_mic_recv_data);
    }
}

static void smart_mic_module_deinit(bool on,void *param)
{
    if(on) {
        iacore_exit();
        //analog_aud_mickey_enable(false);//close VMIC FOR IA610
    }
}

THIRDPARTY_HANDLER_TAB(KNOWLES_LIB_NAME)
{
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_INIT},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_module_init,true,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_DEINIT},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_module_deinit,true,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_BT_CONNECTABLE},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceConnectable,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_BT_DISCOVERABLE},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceConnDiscoverable,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_BT_CONNECTED},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceConnected,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_A2DP_STREAMING},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceA2DPStreaming,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_HFP_SETUP},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceIncomingCallEstablish,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_MIC_OPEN},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceActiveCallSCO,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_MIC_CLOSE},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceCallEnd,NULL},
    {{THIRDPARTY_FUNC_NO2,THIRDPARTY_ID_DEMO,THIRDPARTY_BURSTING},(APP_THIRDPARTY_HANDLE_CB_T)smart_mic_handle_state,deviceBursting,NULL},
    
};

THIRDPARTY_HANDLER_TAB_SIZE(KNOWLES_LIB_NAME)


