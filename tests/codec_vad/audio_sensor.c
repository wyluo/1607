#include "cmsis.h"
#include "hal_timer.h"
#include "hal_i2c.h"
#include "hwtimer_list.h"
#include "audio_sensor.h"
#include "audio_gbl.h"
#include <string.h>

#define to_gsensor(id) audio_sensor_get(id)
#define to_sensor_ctrl(id) ((struct sensor_ctrl_t *)((audio_sensor_get(id))->data))

///////////////////////////GSensor Private Data //////////////////
#define GS_DATA_BUF_SIZE 1024
uint32_t gs_data_buf[GS_DATA_BUF_SIZE/4];
uint8_t gs_bus_id = HAL_I2C_ID_0;
uint8_t gs_bus_addr = 0;

sensor_data_cb_t gsensor_recv_data_cb;
sensor_data_cb_t gsensor_send_data_cb;

//////////////////////// GSensor Bus Driver /////////////////////
void gsensor_bus_pin_init(uint8_t id)
{
}

void gsensor_bus_init(uint8_t id, uint8_t addr, int speed_khz)
{
    struct HAL_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.mode = HAL_I2C_API_MODE_SIMPLE;
    cfg.use_dma = 0;
    cfg.use_sync = 1;
    cfg.speed = speed_khz * 1000;
    cfg.as_master = 1;

    gs_bus_addr = addr;
    gs_bus_id   = id;

    gsensor_bus_pin_init(id);

    hal_i2c_open(id, &cfg);
}

int gsensor_bus_read(uint8_t reg, uint8_t *val)
{
    int ret;
    uint8_t rxbuf[4];
    uint8_t txbuf[4];

    rxbuf[0] = 0x0;
    txbuf[0] = reg;
    ret = hal_i2c_simple_recv(gs_bus_id, gs_bus_addr, txbuf, 1, rxbuf, 1);
    if (ret) {
        AUD_TRACE(1, "%s: failed %d", __func__, ret);
        return ret;
    }
    *val = rxbuf[0];
//    AUD_TRACE(1,"%s: reg=%2x, val=%2x", __func__, reg, *val);
    return 0;
}

int gsensor_bus_read_array(uint8_t reg, uint8_t *bytes, uint32_t byte_length)
{
    int ret;
    uint8_t txbuf[4];
    uint8_t rxbuf[32] = {0};

    if (byte_length > 32)
        byte_length = 32;

    txbuf[0] = reg;
    ret = hal_i2c_simple_recv(gs_bus_id, gs_bus_addr, txbuf, 1, rxbuf, byte_length);
    if (ret) {
        AUD_TRACE(1, "%s: failed %d", __func__, ret);
        return ret;
    }

    if (bytes) {
        memcpy(bytes, rxbuf, byte_length);
    }
    return 0;
}

int gsensor_bus_write(uint8_t reg, uint8_t val)
{
    int ret;
    uint8_t txbuf[4];

    txbuf[0] = reg;
    txbuf[1] = val;
    ret = hal_i2c_simple_send(gs_bus_id, gs_bus_addr, txbuf, 2);
    if (ret) {
        AUD_TRACE(1, "%s: failed %d", __func__, ret);
        return ret;
    }
    AUD_TRACE(1,"%s: [%2x]=%02x", __func__, reg, val);
    return 0;
}

int gsensor_bus_write_array(uint8_t reg, uint8_t *bytes, uint32_t byte_length)
{
    int ret;
    uint32_t txlen = 0, i;
    uint8_t txbuf[32];

    if (byte_length > 32)
        byte_length = 32;

    txbuf[0] = reg;
    txlen += 1;

    for(i = 1; i < byte_length; i++) {
        txbuf[i] = bytes[i];
    }
    txlen += byte_length;

    ret = hal_i2c_simple_send(gs_bus_id, gs_bus_addr, txbuf, (uint16_t)txlen);
    if (ret) {
        AUD_TRACE(1, "%s: failed %d", __func__, ret);
        return ret;
    }
    return 0;
}

//////////////////////// GSensor Timer Driver /////////////////////
typedef uint32_t (*gs_timer_cb_t)(uint32_t period_ms, void *param);

struct gs_timer_t {
    uint8_t start;
    uint8_t ping;
    uint16_t period_ms;
    void *param;
    gs_timer_cb_t timeout_cb;
    HWTIMER_ID tid;
};

static struct gs_timer_t gstimer;

static int  gs_timer_start(void);
static void gs_timer_stop(void);

static void gs_timer_callback(void *param)
{
    uint32_t p;

    if (gstimer.start) {
        gstimer.ping = 1;
        if (gstimer.timeout_cb) {
            p = gstimer.timeout_cb(gstimer.period_ms, gstimer.param);
            if (p > 0) {
                gstimer.period_ms = p;
            }
        }
        gs_timer_stop();
        gs_timer_start();
        //AUD_TRACE(1, "%s: ping, %d", __func__, gstimer.period_ms);
    }
}

static int gs_timer_init(gs_timer_cb_t callback, void *param, uint32_t p)
{
    gstimer.start      = 0;
    gstimer.ping       = 0;
    gstimer.period_ms  = (uint16_t)p;
    gstimer.param      = param;
    gstimer.timeout_cb = callback;

    return 0;
}

static int gs_timer_start(void)
{
    if (!gstimer.start) {
        if (!gstimer.tid) {
            gstimer.tid = hwtimer_alloc(gs_timer_callback, NULL);
            if (!gstimer.tid) {
                return -1;
            }
        }
        gstimer.start = 1;
        gstimer.ping  = 0;
        hwtimer_start(gstimer.tid, MS_TO_TICKS(gstimer.period_ms));
    }
    return 0;
}

static void gs_timer_stop(void)
{
    //AUD_TRACE(1, "%s", __func__);

    if (gstimer.start) {
        if (gstimer.tid) {
            hwtimer_stop(gstimer.tid);
        }
        gstimer.start  = 0;
    }
}

//////////////////////// GSensor ADXL345 Driver /////////////////////
#define GS_ADXL345_BUS_SPEED_KHZ (400)
#define GS_ADXL345_BUS_ID        (HAL_I2C_ID_1)
#define GS_ADXL345_DEV_ADDR      (0x53|0)
#define GS_ADXL345_WHOAMI        (0xE5)
#define GS_ADXL345_NAME_STR      ("ADXL345")

#define GS_ADXL345_FIFO_DEPTH    (32)
#define GS_ADXL345_FIFO_TRG_LVL  (GS_ADXL345_FIFO_DEPTH/2)

#define GS_ADXL345_TIMER_PERIOD_MS (500)

void gsensor_adxl345_pin_init(void)
{
}

uint8_t gsensor_adxl345_fifo_status(void)
{
    uint8_t val = 0;

    gsensor_bus_read(0x39, &val);
    return val;
}

uint8_t gsensor_adxl345_fifo_triggered(void)
{
    uint8_t val = 0;

    gsensor_bus_read(0x39, &val);
    return (val & 0x80);
}

uint8_t gsensor_adxl345_fifo_count(void)
{
    uint8_t val = 0;

    gsensor_bus_read(0x39, &val);
    return (val & 0x3F);
}

uint32_t gsensor_adxl345_read_data(uint16_t *buf, uint32_t cnt)
{
#define FIFO_SAMPLE_BLOCK 6
    uint32_t i;
    uint8_t *pd = (uint8_t *)buf;

    for(i = 0; i < cnt; i++) {
        hal_sys_timer_delay_us(5);
        gsensor_bus_read_array(0x32,  pd, FIFO_SAMPLE_BLOCK);
        pd += FIFO_SAMPLE_BLOCK;
    }
#if 0
    for(i = 0; i < cnt; i += 3) {
        AUD_TRACE(1, "gs data: [%04X, %04X, %04X]", buf[i+0], buf[i+1], buf[i+2]);
    }
#endif
    return cnt * FIFO_SAMPLE_BLOCK;
}

uint32_t gsensor_adxl345_timer_callback(uint32_t period_ms, void *param)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(GS_ADXL345_ID);

    c->wakeup++;

    AUD_TRACE(1, "ADXL345 timer: period_ms=%d", period_ms);

    return period_ms;
}

static void gsensor_adxl345_init(bool init, sensor_data_cb_t recv_data_compl)
{
    if (init) {
        uint8_t id    = GS_ADXL345_BUS_ID;
        uint8_t addr  = GS_ADXL345_DEV_ADDR;
        int speed_khz = GS_ADXL345_BUS_SPEED_KHZ;
        uint8_t val;

        gsensor_adxl345_pin_init();

        gsensor_bus_init(id, addr, speed_khz);

        gsensor_bus_read(0x00, &val);
        AUD_TRACE(1, "%s: whoamI=%X", GS_ADXL345_NAME_STR, val);
        if (val != GS_ADXL345_WHOAMI) {
            AUD_TRACE(1, "%s: error whoamI %x", __func__, val);
            return;
        }

        // disable irq
        gsensor_bus_write(0x2E, 0x00);

        // data formart
        val = (1<<3) | 0x0; // full resolution, +2g ~ -2g
        gsensor_bus_write(0x31, val);

        // FIFO mode
        val = (2<<6) | 8; //stream mode, 8 triggered
        gsensor_bus_write(0x38, val);

        // BW_RATE
        val = 0x0E; //16KHz
        gsensor_bus_write(0x2D, val);

        // enable gsensor
        gsensor_bus_write(0x2D, 0x08);

        // setup data callback
        gsensor_recv_data_cb = recv_data_compl;
        gsensor_send_data_cb = NULL;

        // setup timer callback
        gs_timer_init(gsensor_adxl345_timer_callback, NULL,
            GS_ADXL345_TIMER_PERIOD_MS);
    } else {
        //TODO: deinit
    }
    AUD_TRACE(1, "%s: init %d done", __func__, init);
}

static int gsensor_adxl345_read(uint8_t reg, uint8_t *val)
{
    if (gs_bus_addr != GS_ADXL345_DEV_ADDR) {
        return -1;
    }
    return gsensor_bus_read(reg, val);
}

static int gsensor_adxl345_write(uint8_t reg, uint8_t val)
{
    if (gs_bus_addr != GS_ADXL345_DEV_ADDR) {
        return -1;
    }
    return gsensor_bus_write(reg, val);
}

int gsensor_adxl345_get_whoami(uint8_t *val)
{
    return gsensor_bus_read(0x00, val);
}

int gsensor_adxl345_cmd_sleep(int slp)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(GS_ADXL345_ID);

    if (slp == c->sleep_en) {
        return 0;
    }
    c->sleep_en = slp;
    c->wakeup   = 0;
    if (slp) {
        gs_timer_start();
    } else {
        gs_timer_stop();
    }
    return 0;
}

int gsensor_adxl345_cmd_run(int run)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(GS_ADXL345_ID);

    c->run = run;
    return 0;
}

static int gsensor_adxl345_cntl(uint8_t cmd, uint32_t *arg)
{
    int r = 0;

    switch(cmd) {
    case AUD_SENSOR_CMD_WHOAMI:
    {
        uint8_t val;

        r = gsensor_adxl345_get_whoami(&val);
        if (arg) {
            arg[0] = val;
        }
    }
        break;
    case AUD_SENSOR_CMD_START_RUN:
        gsensor_adxl345_cmd_run(1);
        break;
    case AUD_SENSOR_CMD_STOP_RUN:
        gsensor_adxl345_cmd_run(0);
        break;
    case AUD_SENSOR_CMD_SLEEP_ON:
        gsensor_adxl345_cmd_sleep(1);
        break;
    case AUD_SENSOR_CMD_SLEEP_OFF:
        gsensor_adxl345_cmd_sleep(0);
        break;
    default:
        r = -1;
        break;
    }
    AUD_TRACE(1, "%s: cmd=%d r=%d done", __func__, cmd, r);
    return r;
}

static void gsensor_adxl345_run(void)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(GS_ADXL345_ID);
    uint8_t run = c->run;
    uint8_t sleep_en = c->sleep_en;
    uint8_t wakeup = 0;

    if (sleep_en) {
        wakeup = c->wakeup;
        if (wakeup > 0) {
            c->wakeup--;
        }
        if (wakeup == 0) {
            run = 0;
        }
    }

    if (run) {
        uint8_t cnt = 0, rdcnt = 0, status;

        status = gsensor_adxl345_fifo_status();
        cnt = status & 0x3F;
        if (cnt >= GS_ADXL345_FIFO_TRG_LVL) {
            uint16_t *data = (uint16_t *)gs_data_buf;

            rdcnt = gsensor_adxl345_read_data(data, cnt);
            //AUD_TRACE(1, "FIFO cnt=%02x, rdcnt=%02x, status=%02x", cnt, rdcnt, status);
            if (gsensor_recv_data_cb) {
                gsensor_recv_data_cb((uint8_t *)data, rdcnt);
            }
        }
    }
}

//////////////////////// GSensor LIS25BA Driver /////////////////////
#define GS_LIS25BA_BUS_SPEED_KHZ (100)
#define GS_LIS25BA_BUS_ID        (HAL_I2C_ID_1)
#define GS_LIS25BA_DEV_ADDR      (0x18|0)
#define GS_LIS25BA_NAME_STR      ("LIS25BA")

static void gsensor_lis25ba_init(bool init, sensor_data_cb_t recv_data_compl)
{
    uint8_t val = 0;

    if (init) {
        uint8_t id   = GS_LIS25BA_BUS_ID;
        uint8_t addr = GS_LIS25BA_DEV_ADDR;
        int speed_khz = GS_LIS25BA_BUS_SPEED_KHZ;

        gsensor_bus_init(id, addr, speed_khz);

        gsensor_bus_read(0x0F, &val);
        AUD_TRACE(1, "%s: whoamI=%x", GS_LIS25BA_NAME_STR, val);
        if (val != 0x20) {
            return;
        }
        //[5]: 1=disabled mode, 0=normal mode
        gsensor_bus_write(0x26, 0x20);

        //AXIS{X,Y,Z}_EN=1, ODR_AUTO_EN
        val = 0xE1;
        gsensor_bus_write(0x2F, val);

        //TDM ctrl
        //[7]: 0=on, 1=off
        //[6]: 0=no delay, 1=have delay
        //[5]: data valid on rising(0)/falling(1) edge of BCLK
        //[4]: 0=slot{0,1,2}, 1=slot{4,5,6};
        //[2:1] = clk, 00=8KHz, 01=16KHz, 10=24KHz

        // TDM on, slot{4,5,6}, 16KHz
        val = (0<<7) | (1<<4); //TDM on
        val |= (0<<6) | (0<<5); //configuration 1
        //val |= (0<<6) | (1<<5); //configuration 2
        //val |= (1<<6) | (0<<5); //configuration 3
        //val |= (1<<6) | (1<<5); //configuration 4
        val |= (0x1<<1); //16KHz
        gsensor_bus_write(0x2E, val);

        gsensor_recv_data_cb = recv_data_compl;
        gsensor_send_data_cb = NULL;
    }
}

static int gsensor_lis25ba_read(uint8_t reg, uint8_t *val)
{
    if (gs_bus_addr != GS_LIS25BA_DEV_ADDR) {
        return -1;
    }
    return gsensor_bus_read(reg, val);
}

static int gsensor_lis25ba_write(uint8_t reg, uint8_t val)
{
    if (gs_bus_addr != GS_LIS25BA_DEV_ADDR) {
        return -1;
    }
    return gsensor_bus_write(reg, val);
}

int gsensor_lis25ba_tdm_on(uint8_t mode)
{
    int r;
    uint8_t val;

    //TDM ctrl
    //[7]: 0=on, 1=off
    //[6]: 0=no delay, 1=have delay
    //[5]: data valid on rising(0)/falling(1) edge of BCLK
    val = gsensor_bus_read(0x2E, &val);
    val &= ~(1<<7);
    val &= ~(3<<5);
    val |= (mode<<5);
    r = gsensor_bus_write(0x2E, val);
    return r;
}

int gsensor_lis25ba_tdm_off(void)
{
    int r;
    uint8_t val;

    //TDM ctrl
    //[7]: 0=on, 1=off
    val = gsensor_bus_read(0x2E, &val);
    val |= (1<<7);
    r = gsensor_bus_write(0x2E, val);
    return r;
}

int gsensor_lis25ba_get_whoami(uint8_t *val)
{
    return gsensor_bus_read(0x0F, val);
}

static int gsensor_lis25ba_cntl(uint8_t cmd, uint32_t *arg)
{
    int r = 0;

    switch(cmd) {
    case AUD_SENSOR_CMD_WHOAMI: //whoamI
    {
        uint8_t val;

        r = gsensor_lis25ba_get_whoami(&val);
        if (arg) {
            arg[0] = val;
        }
    }
        break;
    case AUD_SENSOR_CMD_TDM_ON: //TDM on
    {
        uint8_t mode = arg[0] & 0x3;
        r = gsensor_lis25ba_tdm_on(mode);
    }
        break;
    case AUD_SENSOR_CMD_TDM_OFF: //TDM off
        r = gsensor_lis25ba_tdm_off();
        break;
    default:
        r = -1;
        break;
    }
    return r;
}

static void gsensor_lis25ba_run(void)
{
}

//////////////////////// Voice Sensor Driver /////////////////////

#define VOICE_SENSOR_NAME_STR ("BES_VAD_Sensor")
#define VOICE_SENSOR_WHOAMI   (0xBE)

static void voice_sensor_init(bool init, sensor_data_cb_t recv_data_compl)
{
    if (init) {
        gsensor_recv_data_cb = recv_data_compl;
        gsensor_send_data_cb = NULL;
    } else {
        //TODO: deinit
    }
    AUD_TRACE(1, "%s: init %d done", __func__, init);
}

static int voice_sensor_read(uint8_t reg, uint8_t *val)
{
    return 0;
}

static int voice_sensor_write(uint8_t reg, uint8_t val)
{
    return 0;
}

static void voice_sensor_start(void)
{
}

static void voice_sensor_stop(void)
{
}

static int voice_sensor_cmd_run(int run)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(VOICE_SENSOR_ID);

    if(c->run == run) {
        return 0;
    }

    if (run) {
        voice_sensor_start();
    } else {
        voice_sensor_stop();
    }
    c->run = run;
    return 0;
}

static int voice_sensor_cmd_sleep(int en)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(VOICE_SENSOR_ID);

    if (en == c->sleep_en) {
        return 0;
    }
    c->sleep_en = en;
    c->wakeup   = 0;
    return 0;
}

static int voice_sensor_cntl(uint8_t cmd, uint32_t *arg)
{
    int r = 0;

    switch(cmd) {
    case AUD_SENSOR_CMD_WHOAMI:
        if (arg) {
            arg[0] = VOICE_SENSOR_WHOAMI;
        }
        break;
    case AUD_SENSOR_CMD_START_RUN:
        r = voice_sensor_cmd_run(1);
        break;
    case AUD_SENSOR_CMD_STOP_RUN:
        r = voice_sensor_cmd_run(0);
        break;
    case AUD_SENSOR_CMD_SLEEP_ON:
        r = voice_sensor_cmd_sleep(1);
        break;
    case AUD_SENSOR_CMD_SLEEP_OFF:
        r = voice_sensor_cmd_sleep(0);
        break;
    default:
        r = -1;
        break;
    }

    AUD_TRACE(1, "%s: cmd=%d r=%d done", __func__, cmd, r);
    return r;
}

static void voice_sensor_run(void)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(VOICE_SENSOR_ID);
    uint8_t run = c->run;
    uint8_t sleep_en = c->sleep_en;
    uint32_t wakeup = 0;

    if (sleep_en) {
        wakeup = c->wakeup;
        if (wakeup > 0) {
            c->wakeup--;
        }
        if (wakeup == 0) {
            run = 0;
        }
    }

    if (run) {
        //TODO: check vad status
        if (gsensor_recv_data_cb) {
            //gsensor_recv_data_cb((uint8_t *)data, rdcnt);
        }
    }
}


//////////////////////// Timer Sensor Driver /////////////////////
#define TIM_SENSOR_NAME_STR ("TIM_Sensor")
#define TIM_SENSOR_WHOAMI   (0xBF)
#define TIM_SENSOR_TIMER_PERIOD_MS (1000)

uint32_t tim_sensor_timer_timeout(uint32_t period_ms, void *param)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(TIM_SENSOR_ID);

    c->wakeup++;

    AUD_TRACE(1, "TIM_SENSOR timer: period_ms=%d", period_ms);
    return period_ms;
}

static void tim_sensor_init(bool init, sensor_data_cb_t recv_data_compl)
{
    if (init) {
        gsensor_recv_data_cb = recv_data_compl;
        gsensor_send_data_cb = NULL;

        gs_timer_init(tim_sensor_timer_timeout, NULL,
            TIM_SENSOR_TIMER_PERIOD_MS);
    } else {
        //TODO: deinit
    }
    AUD_TRACE(1, "%s: init %d done", __func__, init);
}

static int tim_sensor_cmd_run(int run)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(TIM_SENSOR_ID);

    if(c->run == run) {
        return 0;
    }

    if (run) {
        gs_timer_start();
    } else {
        gs_timer_stop();
    }
    c->run = run;
    return 0;
}

static int tim_sensor_cmd_sleep(int en)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(TIM_SENSOR_ID);

    if (en == c->sleep_en) {
        return 0;
    }
    c->sleep_en = en;
    c->wakeup   = 0;
    return 0;
}

static int tim_sensor_cntl(uint8_t cmd, uint32_t *arg)
{
    int r = 0;

    switch(cmd) {
    case AUD_SENSOR_CMD_WHOAMI:
        if (arg) {
            arg[0] = TIM_SENSOR_WHOAMI;
        }
        break;
    case AUD_SENSOR_CMD_START_RUN:
        r = tim_sensor_cmd_run(1);
        break;
    case AUD_SENSOR_CMD_STOP_RUN:
        r = tim_sensor_cmd_run(0);
        break;
    case AUD_SENSOR_CMD_SLEEP_ON:
        r = tim_sensor_cmd_sleep(1);
        break;
    case AUD_SENSOR_CMD_SLEEP_OFF:
        r = tim_sensor_cmd_sleep(0);
        break;
    default:
        r = -1;
        break;
    }

    AUD_TRACE(1, "%s: cmd=%d r=%d done", __func__, cmd, r);
    return r;
}

static void tim_sensor_run(void)
{
    struct sensor_ctrl_t *c = to_sensor_ctrl(TIM_SENSOR_ID);
    uint8_t run = c->run;
    uint8_t sleep_en = c->sleep_en;
    uint32_t wakeup = 0;

    if (sleep_en) {
        wakeup = c->wakeup;
        if (wakeup > 0) {
            c->wakeup--;
        }
        if (wakeup == 0) {
            run = 0;
        }
    }

    if (run) {
        if (gsensor_recv_data_cb) {
            gsensor_recv_data_cb(NULL, 0);
        }
    }
}

//////////////////////// Audio Sensor Interface /////////////////////
static struct sensor_ctrl_t gs_ctrl[AUD_SENSOR_QTY];

static struct aud_sensor_t aud_sensors[AUD_SENSOR_QTY] =  {
    {
        .id    = GS_ADXL345_ID,
        .name  = GS_ADXL345_NAME_STR,
        .data  = &gs_ctrl[GS_ADXL345_ID],
        .init  = gsensor_adxl345_init,
        .read  = gsensor_adxl345_read,
        .write = gsensor_adxl345_write,
        .cntl  = gsensor_adxl345_cntl,
        .run   = gsensor_adxl345_run,
    },
    {
        .id    = GS_LIS25BA_ID,
        .name  = GS_LIS25BA_NAME_STR,
        .data  = &gs_ctrl[GS_LIS25BA_ID],
        .init  = gsensor_lis25ba_init,
        .read  = gsensor_lis25ba_read,
        .write = gsensor_lis25ba_write,
        .cntl  = gsensor_lis25ba_cntl,
        .run   = gsensor_lis25ba_run,
    },
    {
        .id    = VOICE_SENSOR_ID,
        .name  = VOICE_SENSOR_NAME_STR,
        .data  = &gs_ctrl[VOICE_SENSOR_ID],
        .init  = voice_sensor_init,
        .read  = voice_sensor_read,
        .write = voice_sensor_write,
        .cntl  = voice_sensor_cntl,
        .run   = voice_sensor_run,
    },
    {
        .id    = TIM_SENSOR_ID,
        .name  = TIM_SENSOR_NAME_STR,
        .data  = &gs_ctrl[TIM_SENSOR_ID],
        .init  = tim_sensor_init,
        .read  = NULL,
        .write = NULL,
        .cntl  = tim_sensor_cntl,
        .run   = tim_sensor_run,
    },
};

struct aud_sensor_t *audio_sensor_get(enum AUD_SENSOR_ID id)
{
    return &aud_sensors[id];
}
