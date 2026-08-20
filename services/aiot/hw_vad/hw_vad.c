#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_sleep.h"
#include "analog.h"
#include "audioflinger.h"
#include <string.h>
#include "audio_dump.h"
#include "speech_ssat.h"
#include "hwtimer_list.h"
#include "pmu.h"
#include "cmsis_os.h"
#include "hw_vad.h"

static struct hw_vad_dev hw_vad_devs[HW_VAD_ID_QTY];

static vad_data_cb_t g_func = NULL;

static struct hw_vad_dev *id_to_hw_vad_dev(enum hw_vad_id id)
{
    return (&hw_vad_devs[(id)]);
}

static int _hw_vad_open(struct hw_vad_dev *pdev)
{
    if (pdev == NULL) {
        TRACE(3, "%s invalid error!\r\n", __func__);
        return -1;
    }
    struct AUD_VAD_CONFIG_T *c = &pdev->conf;

    if (pdev->dfl) {
        TRACE(1, "%s, use dfl vad", __func__);
    }
    af_vad_open(c);
    return 0;
}

static int _hw_vad_start(struct hw_vad_dev *pdev)
{
    if (pdev == NULL) {
        TRACE(3, "%s invalid error!\r\n", __func__);
        return -1;
    }
    /* wakeup_cnt is cleared while VAD starts */
    pdev->wakeup_cnt = 0;
    af_vad_start();
    return 0;
}

static int _hw_vad_stop(struct hw_vad_dev *pdev)
{
    if (pdev == NULL) {
        TRACE(3, "%s invalid error!\r\n", __func__);
        return -1;
    }
    af_vad_stop();
    /* get vad buf info after stopping it */
    af_vad_get_data_info(&(pdev->vad_buf_info));
    TRACE(4,"vad_buf base_addr:0x%x, buf_size:0x%x, data_count:%d, addr_count:%d",
        pdev->vad_buf_info.base_addr, pdev->vad_buf_info.buf_size,
        pdev->vad_buf_info.data_count, pdev->vad_buf_info.addr_count);
    return 0;
}

static int _hw_vad_close(struct hw_vad_dev *pdev)
{
    if (pdev == NULL) {
        TRACE(3, "%s invalid error!\r\n", __func__);
        return -1;
    }
    af_vad_close();
    return 0;
}

static void hw_vad_callback(int found)
{
    struct hw_vad_dev *pdev;
    enum hw_vad_id id = HW_VAD_ID_0;

    pdev = id_to_hw_vad_dev(id);
    if (pdev == NULL) {
        TRACE(3, "%s, hw_vad[%d] not support",__func__, id);
        return;
    }
    pdev->wakeup_cnt++;

    TRACE(3, "%s, hw_vad[%d], wakeup_cnt=%d",
            __func__, id, pdev->wakeup_cnt);
}

static void hw_vad_init_vad(struct AUD_VAD_CONFIG_T *c, int id, enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T bits, enum AUD_VAD_TYPE_T vad_type)
{
    if (c) {
        c->type        = vad_type;
#ifdef VAD_USE_8K_SAMPLE_RATE
        c->sample_rate = AUD_SAMPRATE_8000;
#else
        c->sample_rate = sample_rate;
#endif
        c->bits        = bits;
        if (g_func == NULL) {
            c->handler     = hw_vad_callback;
        } else {
            c->handler     = g_func;
        }

        c->udc         = VAD_DEFAULT_UDC;
        c->upre        = VAD_DEFAULT_UPRE;
        c->frame_len   = VAD_DEFAULT_MIC_FRAME_LEN;
        c->mvad        = VAD_DEFAULT_MVAD;
        c->dig_mode    = VAD_DEFAULT_DIG_MODE;
        c->pre_gain    = VAD_DEFAULT_PRE_GAIN;
        c->sth         = VAD_DEFAULT_STH;
        c->dc_bypass   = VAD_DEFAULT_DC_BYPASS;
        c->frame_th[0] = VAD_DEFAULT_FRAME_TH0;
        c->frame_th[1] = VAD_DEFAULT_FRAME_TH0;
        c->frame_th[2] = VAD_DEFAULT_FRAME_TH0;
        c->range[0]    = VAD_DEFAULT_RANGE0;
        c->range[1]    = VAD_DEFAULT_RANGE1;
        c->range[2]    = VAD_DEFAULT_RANGE2;
        c->range[3]    = VAD_DEFAULT_RANGE3;
        c->psd_th[0]   = VAD_DEFAULT_PSD_TH0;
        c->psd_th[1]   = VAD_DEFAULT_PSD_TH1;
    }
}

static int hw_vad_config_open(enum hw_vad_id id, enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T bits, enum AUD_VAD_TYPE_T vad_type)
{
    struct hw_vad_dev *pdev;

    if (id >= HW_VAD_ID_QTY) {
        TRACE(1, "%s, invalid error id=%d", __func__, id);
        return -1;
    }

    pdev = id_to_hw_vad_dev(id);
    if (pdev == NULL) {
        TRACE(3, "%s, hw_vad[%d] not support",__func__, id);
        return -1;
    }
    if (pdev->init) {
        TRACE(1, "%s, dev already open", __func__);
        return -2;
    }

    memset(pdev, 0x0, sizeof(struct hw_vad_dev));
    hw_vad_init_vad(&pdev->conf, id, sample_rate, bits, vad_type);
    pdev->dfl  = 1;
    pdev->init = 1;

    return 0;
}

void hw_vad_config_init(enum hw_vad_id id, enum AUD_SAMPRATE_T sample_rate, enum AUD_BITS_T bits, enum AUD_VAD_TYPE_T vad_type)
{
    int r;
    TRACE(0, "%s\r\n", __func__);
    if (id > HW_VAD_ID_QTY) {
        return;
    }
    if (sample_rate != AUD_SAMPRATE_16000) {
        TRACE(0, "%s not support sample rate:%d\r\n", __func__, sample_rate);
        return;
    }
    r = hw_vad_config_open(id, sample_rate, bits, vad_type);
    if (r) {
        TRACE(2,"%s, error %d", __func__, r);
        return;
    }
}

/* must register callback func before hw_vad_config_init*/
void hw_vad_register_cb(vad_data_cb_t func)
{
    g_func = func;
}

int hw_vad_get_data(uint8_t *buffer, uint32_t len)
{
    if (buffer == NULL || len == 0) {
        TRACE(1, "%s, invalid error\r\n", __func__);
        return -1;
    }
    return af_vad_get_data(buffer, len);
}

void hw_vad_open(enum hw_vad_id id)
{
    struct hw_vad_dev *pdev;

    if (id >= HW_VAD_ID_QTY) {
        TRACE(1, "%s, invalid id=%d", __func__, id);
        return ;
    }

    pdev = id_to_hw_vad_dev(id);
    if (pdev == NULL) {
        TRACE(3, "%s, hw_vad[%d] not support",__func__, id);
        return;
    }
    _hw_vad_open(pdev);
}

void hw_vad_start(enum hw_vad_id id)
{
    struct hw_vad_dev *pdev;

    if (id >= HW_VAD_ID_QTY) {
        TRACE(1, "%s, invalid id=%d", __func__, id);
        return ;
    }

    pdev = id_to_hw_vad_dev(id);
    if (pdev == NULL) {
        TRACE(3, "%s, hw_vad[%d] not support",__func__, id);
        return;
    }
    _hw_vad_start(pdev);
}

void hw_vad_stop(enum hw_vad_id id)
{
    struct hw_vad_dev *pdev;

    if (id >= HW_VAD_ID_QTY) {
        TRACE(1, "%s, invalid id=%d", __func__, id);
        return ;
    }

    pdev = id_to_hw_vad_dev(id);
    if (pdev == NULL) {
        TRACE(3, "%s, hw_vad[%d] not support",__func__, id);
        return;
    }
    _hw_vad_stop(pdev);
}

void hw_vad_close(enum hw_vad_id id)
{
    struct hw_vad_dev *pdev;

    if (id >= HW_VAD_ID_QTY) {
        TRACE(1, "%s, invalid id=%d", __func__, id);
        return;
    }

    pdev = id_to_hw_vad_dev(id);
    if (pdev == NULL) {
        TRACE(3, "%s, hw_vad[%d] not support",__func__, id);
        return;
    }
    _hw_vad_close(pdev);
}