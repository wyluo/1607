#include <string.h>
#include "usbcdc_serial.h"
#include "hwtimer_list.h"
#include "pmu.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "hal_trace.h"

static void usb_cdc_serial_break_handler( uint16_t ms );
static void usb_cdc_serial_state_handler(enum USB_SERIAL_STATE_EVENT_T event);
static void usb_serial_test_entry( void );
static HWTIMER_ID timer;

static const struct USB_SERIAL_CFG_T cdc_cfg = {
    .break_callback = usb_cdc_serial_break_handler,
    .state_callback = usb_cdc_serial_state_handler,
    .mode = USB_SERIAL_API_NONBLOCKING,
};

static void usb_cdc_serial_break_handler( uint16_t ms )
{
    TRACE( 1, "Detect break: %u ms", ms );
}

static void usb_cdc_serial_state_handler(enum USB_SERIAL_STATE_EVENT_T event)
{
    TRACE(1, "usb dev state change: %d", event);
}

static void usb_cdc_serial_recv_timeout( void *param )
{
    usb_serial_cancel_recv();
}

void usb_cdc_serial_init( void )
{
    timer = hwtimer_alloc( usb_cdc_serial_recv_timeout, NULL );
    ASSERT( timer, "Failed to alloc usb serial recv timer" );

    usb_serial_open( &cdc_cfg );

    usb_serial_flush_recv_buffer();
    usb_serial_init_xfer(USB_SERIAL_XFER_TYPE_ALL);

    usb_serial_test_entry();

    return ;
}

int usb_cdc_serial_recv( uint8_t *buf, uint32_t size )
{
    int result;
    uint32_t i = 0;

    while( 1 )
    {
        i = 0;
        memset( buf, 0, size );
        result = usb_serial_recv( buf , 1 );
        i++;

        while (i < size )
        {
            hwtimer_start( timer, MS_TO_TICKS( 10 ) );

            result = usb_serial_recv( buf + i, 1 );
            hwtimer_stop( timer );
            if( result != 0 )
            {
                usb_serial_init_xfer(USB_SERIAL_XFER_TYPE_ALL);
                break;
            }
            i++;
        }

        if( strlen((char *)buf) != 0 )
            break;
    }

    return i;
}

static void usb_cdc_serial_test( const void *arg )
{
    int count;
    uint8_t usb_serial_data[ 20 ];
    while(1)
    {
        count = usb_cdc_serial_recv( usb_serial_data, 20 );

        TRACE( 0, "recv_data_len_is:%d,data is:%s ", count, usb_serial_data );

        usb_serial_send( usb_serial_data, count );
    }
}

osThreadId usb_cdc_serial_id;
osThreadDef( usb_cdc_serial_test, osPriorityAboveNormal, 1, (1024), "usb_cdc_serial_test");

void usb_serial_test_entry( void )
{
    usb_cdc_serial_id = osThreadCreate(osThread(usb_cdc_serial_test), NULL);
    if(NULL == usb_cdc_serial_id)
    {
        TRACE(0, "%s %d fail to create usb_cdc_serial_id", __func__, __LINE__);

        return;
    }

    TRACE(0, "create usb_serial  task = 0x%X", (uint32_t)usb_cdc_serial_id);
    return;
}