#include "cmsis.h"
#include "plat_types.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#include "dsp_hifi4_ipc.h"

typedef enum {
    SCO_DSP_CMD_NULL = 0,
    SCO_DSP_CMD_OPEN,
    SCO_DSP_CMD_CLOSE,
    SCO_DSP_CMD_PROCESS,
    SCO_DSP_CMD_QTY
} sco_dsp_cmd_t;

typedef enum {
    SCO_DSP_STATUS_OPEN,
    SCO_DSP_STATUS_CLOSE,
    SCO_DSP_STATUS_QTY
} sco_dsp_status_t;

typedef struct {
    int sample_rate;
    int frame_len;
    int channel_num;
} sco_dsp_cfg_t;

typedef struct {
    void    *mic;
    void    *ref;
    int     *len;
} sco_dsp_pcm_t;

typedef struct {
    sco_dsp_cmd_t cmd;
    union {
        sco_dsp_cfg_t cfg;
        sco_dsp_pcm_t pcm;
    } data;
} sco_dsp_data_t;

static uint32_t g_debug_tx_cnt = 0;
static uint32_t g_debug_rx_cnt = 0;

static volatile bool g_rx_done = false;

static unsigned int dsp_rx_data_handler(const void *data, unsigned int len)
{
    g_rx_done = true;

    return len;
}

static void dsp_tx_data_done_handler(const void* data, unsigned int len)
{
    TRACE(0, "[%s] len=%d", __func__, len);
}

static int dsp_tx_data(const void *data, uint32_t len)
{
    return dsp_hifi4_send(data, len);
}

static void dsp_core_open(void)
{
    int ret;
    ret = dsp_hifi4_ipc_open(dsp_rx_data_handler, dsp_tx_data_done_handler);
    ASSERT(ret == 0, "dsp_hifi4_ipc_open failed: %d", ret);
}

static void dsp_core_close(void)
{
    dsp_hifi4_ipc_close();
}

int speech_algo_dsp_init(sco_dsp_cfg_t *cfg, uint32_t len)
{
    TRACE(0, "[%s] len=%d", __func__, len);

    g_debug_tx_cnt = 0;
    g_debug_rx_cnt = 0;

    // dsp_core_open();

    return 0;
}

int speech_algo_dsp_deinit(void)
{
    TRACE(0,"%s...", __func__);

    // dsp_core_close();

    return 0;
}

void test_speech_algo_loop(void)
{
    dsp_core_open();

    for(;;) {
        if (g_rx_done == false) {
            /* TRACE(0, "wait for cmd"); */
            __asm__ volatile ("waiti 0");
            continue;
        }
        TRACE(0, "[%s] My DSP ...", __func__);

        g_rx_done = false;
    }
}
