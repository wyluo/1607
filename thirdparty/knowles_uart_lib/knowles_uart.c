/*******************************************************************************
 * @file  knowles_uart.c
 *
 * @brief This file contains low level UART related and BES dependent functions
 *
 * @see also knowles_uart.h
 *
 * @copyright
 * Copyright  Knowles Corporation. All rights reserved.
 *
 ******************************************************************************/

#include "knowles_smart_mic.h"
#include "knowles_uart.h"

/********************** Macros  *************************/
#if defined (VOICEWAKE_ALGO_ID_A5)
char *ref_filename[2] = {
                            "knowles_firmware/sensory_algo/sysConfig.bin",
                            "knowles_firmware/sensory_algo/boskoApp.bin"
                        };
#elif defined (VOICEWAKE_ALGO_ID_AE)
char *ref_filename[2] = {
                            "knowles_firmware/retune_algo/sysConfig.bin",
                            "knowles_firmware/retune_algo/boskoApp.bin"
                        };
#else
char *ref_filename[2] = {
                            "knowles_firmware/knowles_algo/sysConfig.bin",
                            "knowles_firmware/knowles_algo/boskoApp.bin"
                        };
#endif
extern char * idle_keywords[IDLE_KWD_MAX];
extern char * music_keywords[MUSIC_KWD_MAX];
extern char * call_keywords[CALL_KWD_MAX];

struct file_data idle_keywords_data[IDLE_KWD_MAX];
struct file_data music_keywords_data[MUSIC_KWD_MAX];
struct file_data call_keywords_data[CALL_KWD_MAX];
struct file_data firmware_data[2];


/********************** Proto-Types   *************************/
void (*smart_mic_configure_uart_dev)(uint32, uint8);
void (*smart_mic_uart_discard_rxbytes)(void);
int32 (*smart_mic_uart_write)(uint8 *, uint32);
int32 (*smart_mic_uart_read)(uint8 *, uint32 ,uint32 *);


/********************** Function Definitions   *************************/


uint32 get_firmware_data(char *filename, uint8 *data, uint32 offset_addr, uint32 want_len, uint32 *total_len)
{
    struct iacore_priv* iacore = iacore_get_priv_struc();
    uint8 * current_file_start = NULL;
    uint8 *  current_file_end = NULL;
    uint8 i;
    bool file_found = false;


    /* All file locations*/
    extern unsigned char __hw_start[];
    extern unsigned char __hw_end[];

    firmware_data[0].start = &__hw_start[0];
    firmware_data[0].end = &__hw_end[0];
    
    extern unsigned char __vs_start[];
    extern unsigned char __vs_end[];

    firmware_data[1].start = &__vs_start[0];
    firmware_data[1].end = &__vs_end[0];

     /*keyword*/

#if defined (VOICEWAKE_ALGO_ID_A5)
#if defined (IDLE_ALEXA_KWD)
    extern unsigned char __alexa_am_start[];
    extern unsigned char __alexa_am_end[];

    idle_keywords_data[IDLE_ALEXA-1].start = &__alexa_am_start[0];
    idle_keywords_data[IDLE_ALEXA-1].end = &__alexa_am_end[0];

    extern unsigned char __alexa_search_start[];
    extern unsigned char __alexa_search_end[];

    idle_keywords_data[IDLE_ALEXA_SEARCH-1].start = &__alexa_search_start[0];
    idle_keywords_data[IDLE_ALEXA_SEARCH-1].end = &__alexa_search_end[0];
#endif

#if defined (CALL_ANSWER_IGNORE_KWD)
    extern unsigned char __answer_ignore_am_start[];
    extern unsigned char __answer_ignore_am_end[];

    call_keywords_data[CALL_ANSWER_IGNORE-1].start = &__answer_ignore_am_start[0];
    call_keywords_data[CALL_ANSWER_IGNORE-1].end = &__answer_ignore_am_end[0];

    extern unsigned char __answer_ignore_search_start[];
    extern unsigned char __answer_ignore_search_end[];

    call_keywords_data[CALL_ANSWER_IGNORE_SEARCH-1].start = &__answer_ignore_search_start[0];
    call_keywords_data[CALL_ANSWER_IGNORE_SEARCH-1].end = &__answer_ignore_search_end[0];
#endif
#elif defined (VOICEWAKE_ALGO_ID_AE)
#if defined (IDLE_ALEXA_KWD)
    extern unsigned char __alexa_start[];
    extern unsigned char __alexa_end[];

    idle_keywords_data[IDLE_ALEXA-1].start = &__alexa_start[0];
    idle_keywords_data[IDLE_ALEXA-1].end = &__alexa_end[0];
#endif

#if defined (CALL_ANSWER_IGNORE_KWD)
    extern unsigned char __answer_ignore_start[];
    extern unsigned char __answer_ignore_end[];

    call_keywords_data[CALL_ANSWER_IGNORE-1].start = &__answer_ignore_start[0];
    call_keywords_data[CALL_ANSWER_IGNORE-1].end = &__answer_ignore_end[0];
#endif

#else
#if defined (IDLE_ALEXA_KWD)
    extern unsigned char __alexa_start[];
    extern unsigned char __alexa_end[];

    idle_keywords_data[IDLE_ALEXA-1].start = &__alexa_start[0];
    idle_keywords_data[IDLE_ALEXA-1].end = &__alexa_end[0];
#endif
#if defined (CALL_ANSWER_IGNORE_KWD)
    extern unsigned char __answer_start[];
    extern unsigned char __answer_end[];

    call_keywords_data[CALL_ANSWER-1].start = &__answer_start[0];
    call_keywords_data[CALL_ANSWER-1].end = &__answer_end[0];

    extern unsigned char __ignore_start[];
    extern unsigned char __ignore_end[];

    call_keywords_data[CALL_IGNORE-1].start = &__ignore_start[0];
    call_keywords_data[CALL_IGNORE-1].end = &__ignore_end[0];
#endif
#endif

    //check first for sysconfig or bosko app 
    for( i = 0; i < 2; i++ ) {
        if (strcmp((const char *)filename,(char *)ref_filename[i]) == 0) {
            //KNOWLES_SMART_MIC_DEBUG("File Found %s \n\r",filename);
            current_file_start = firmware_data[i].start;
            current_file_end = firmware_data[i].end;
            file_found = true;
            break;
        }
    }
    
    if(!file_found) {
        switch(iacore->usecase) {
            case NONE:
                //no keywords, never comes here
            break;
        
            case IDLE:
                for( i = 0; i < IDLE_KWD_MAX; i++) {
                    if (strcmp((const char *)filename,(char *)idle_keywords[i]) == 0) {
                        //KNOWLES_SMART_MIC_DEBUG("File Found %s \n\r",filename);
                        current_file_start = idle_keywords_data[i].start;
                        current_file_end = idle_keywords_data[i].end;
                        file_found=true;
                        break;
                    }
                }
            break;

            case CALL:
                for( i = 0; i < CALL_KWD_MAX; i++) {
                    if (strcmp((const char *)filename,(char *)call_keywords[i]) == 0) {
                        //KNOWLES_SMART_MIC_DEBUG("File Found %s \n\r",filename);
                        current_file_start = call_keywords_data[i].start;
                        current_file_end = call_keywords_data[i].end;
                        file_found=true;
                        break;
                    }
                }
            break;
        }
    }

    //no file found
    if(!file_found) {
        KNOWLES_SMART_MIC_DEBUG("File Not Found %s \n\r",filename);
        file_found=false;
        return 1;
    }

    if(total_len)
        *total_len = current_file_end - current_file_start;
    memcpy(data,&current_file_start[offset_addr],want_len);
    
    return 0;
}


uint32 smart_mic_configure_uart_dev_register(void (* cb)(uint32, uint8))
{
    smart_mic_configure_uart_dev = cb;
    return 0;
}

void smart_mic_uart_discard_rxbytes_register(void (* cb)(void))
{
    smart_mic_uart_discard_rxbytes = cb;
}

uint32 smart_mic_uart_write_register(int32 (* cb)(uint8 *, uint32))
{
    smart_mic_uart_write = cb;
    return 0;
}
uint32 smart_mic_uart_read_register(int32 (* cb)(uint8 *, uint32 ,uint32 *))
{
    smart_mic_uart_read = cb;
    return 0;
}

void reopen_uart()
{
    iacore_configure_uart_dev(HOST_UART_RATE_921K6,UART_VM_STOP_BITS);
}

void iacore_configure_uart_dev(uint32 sbl,uint8 stopbits)
{
    smart_mic_configure_uart_dev(sbl, stopbits);
}

int32 iacore_uart_write(void *buf, uint32 len)
{
    if(smart_mic_uart_write((uint8 *)buf, (uint32) len))
    {
        return -EIO;
    }

    return 0;
}

int32 iacore_uart_read(void *buf, uint32 len)
{
    uint32 rlen;
    uint32 ret;
    uint8  uart_map_address[len];

    ret = smart_mic_uart_read(uart_map_address,len,&rlen);
    if(ret) {
        KNOWLES_SMART_MIC_DEBUG("Uart Read Failed!!!!");
        return -EIO;
    } else if(rlen!=len) {
        KNOWLES_SMART_MIC_DEBUG("Uart Read Failed for len: %d, fact_len = %d\n", len, rlen);
        return -EIO;
    } else {
        //KNOWLES_SMART_MIC_DEBUG("Uart Read success  len: %d", len);
        memcpy(buf, uart_map_address, len);
    }

    return 0;
}

/* read all extra bytes on the UART line */
void iacore_uart_discard_rxbytes()
{
    smart_mic_uart_discard_rxbytes();
}

struct iacore_uart_device* iacore_uart_init(void)
{
    struct iacore_uart_device *iacore_uart = NULL;

    KNOWLES_SMART_MIC_DEBUG("iacore UART Init\n\r");

    /* Create driver private-data struct */
    iacore_uart = (struct iacore_uart_device*) app_smart_mic_mempool_malloc(sizeof(struct iacore_uart_device));
    if (NULL == iacore_uart) {
        KNOWLES_SMART_MIC_DEBUG("[%s] UART Driver Private data structure creation failed\n\r", __func__);
        return NULL;
    } else {
        KNOWLES_SMART_MIC_DEBUG("[%s] iacore_uart_addr=%x  malloc_len=%d", __func__, iacore_uart, sizeof(struct iacore_uart_device));
    }

    /* supported uart baud rates in sbl
    19.2 k
    28.8 k
    38.4 k
    57.6 k
    115.2 k*/

    iacore_uart->baudrate_sbl = HOST_UART_RATE_115K2;

    /*
    IA61x vs supported      IA61x
       baudrates           baudrate_vs_cmd

        115200          -       0x480
        460800          -       0x1200
        921600          -       0x2400
        1000000         -       0x2710
        1024000         -       0x2800
        1152000         -       0x2D00
        2000000         -       0x4E20
        2048000         -       0x5000
        3000000         -       0x7530
        3072000         -       0x7800
    */

    iacore_uart->baudrate_vs     = HOST_UART_RATE_921K6;
    iacore_uart->baudrate_vs_cmd = IACORE_UART_RATE_921K6;

    return iacore_uart;
}

void iacore_uart_exit(struct iacore_uart_device *dev_data)
{
    KNOWLES_SMART_MIC_DEBUG("iacore UART Exit\n\r");
    app_smart_mic_mempool_free((struct iacore_uart_device *)dev_data, sizeof(struct iacore_uart_device));
}
