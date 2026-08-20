#include "alsa_config.h"
#include "alsa_extra.h"
#include "hal_trace.h"

#ifdef ALSA_AUDIO_PROCESS_EN
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "iir_process.h"
#include "drc.h"
#include "limiter.h"
#include "tgt_hardware.h"
#ifdef MULTI_AUDIO_PROCESS_CFG
#include "tg_odm.h"
#endif

#define CFG_INFO_MAX_SIZE (2048)

#ifdef MULTI_AUDIO_PROCESS_CFG
extern const IIR_CFG_T * const audio_eq_sw_iir_cfg_list[EQ_SW_IIR_LIST_NUM];
extern const DrcConfig *audio_drc_cfg_list[DRC_CFG_NUM];
extern const LimiterConfig *audio_limiter_cfg_list[LIMITER_CFG_NUM];
#else
extern const IIR_CFG_T audio_eq_sw_iir_cfg;
extern const DrcConfig audio_drc_cfg;
extern const LimiterConfig audio_drc2_cfg;
#endif
static char *cfg_info = NULL;

static const char *alsa_audio_process_cfg_iir_type_str[IIR_TYPE_NUM] = {
    "IIR_TYPE_LOW_SHELF",
    "IIR_TYPE_PEAK",
    "IIR_TYPE_HIGH_SHELF",
    "IIR_TYPE_LOW_PASS",
    "IIR_TYPE_HIGH_PASS",
};

static const char *get_iir_type_str(IIR_TYPE_T iir_type)
{
    return alsa_audio_process_cfg_iir_type_str[iir_type];
}

void alsa_audio_process_cfg_info_create(void)
{
    if (cfg_info)
        free(cfg_info);

    cfg_info = (char *)calloc(CFG_INFO_MAX_SIZE, sizeof(char));
}

char *alsa_audio_process_get_cfg_info(void)
{
    if (!cfg_info)
        return NULL;

    IIR_CFG_T iir_cfg;
    DrcConfig drc_cfg;
    LimiterConfig limiter_cfg;
    uint32_t len = 0;
    int i = 0;

#ifdef MULTI_AUDIO_PROCESS_CFG
    uint8_t index = tg_odm_id_to_audio_process_id();
#ifdef __SW_IIR_EQ_PROCESS__
    memcpy(&iir_cfg, audio_eq_sw_iir_cfg_list[index], sizeof(IIR_CFG_T));
#endif
#ifdef __AUDIO_DRC__
    memcpy(&drc_cfg, audio_drc_cfg_list[index], sizeof(DrcConfig));
#endif
#ifdef __AUDIO_LIMITER__
    memcpy(&limiter_cfg, audio_limiter_cfg_list[index], sizeof(LimiterConfig));
#endif
#else
    memcpy(&iir_cfg, &audio_eq_sw_iir_cfg, sizeof(IIR_CFG_T));
    memcpy(&drc_cfg, &audio_drc_cfg, sizeof(DrcConfig));
    memcpy(&limiter_cfg, &audio_drc2_cfg, sizeof(LimiterConfig));
#endif

#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    uint8_t bypass_eq_flag = 0;
    if (alsa_audio_process_bypass_eq_get())
    {
        iir_cfg.num = 0;
        bypass_eq_flag = 1;
    }
#endif

    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "\n");
#ifdef MULTI_AUDIO_PROCESS_CFG
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "INFO: %s\n", tg_odm_id_to_info_str());
#endif
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "EQ cfg :\n");
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "num = %d\n", iir_cfg.num);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "gain0 = %f\n", (double)iir_cfg.gain0);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "gain1 = %f\n", (double)iir_cfg.gain1);
    for (i = 0; i < iir_cfg.num; i++)
    {
        len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE,
                        "EQ_iir_cfg[%d] type = %s, gain = %f, fc = %f, Q = %f\n",
                        i, get_iir_type_str(iir_cfg.param[i].type),
                        (double)iir_cfg.param[i].gain, (double)iir_cfg.param[i].fc, (double)iir_cfg.param[i].Q);
    }
#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    if (bypass_eq_flag)
    {
        len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "Bypass EQ : disable iir filter\n");
    }
#endif

    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "DRC cfg :\n");
#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    if (bypass_eq_flag)
    {
        len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "Bypass EQ : disable DRC process\n");
    }
    else
    {
#endif
        len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "knee = %d\n", drc_cfg.knee);
        len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "band_num = %d\n", drc_cfg.band_num);
        len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "look_ahead_time = %d\n", drc_cfg.look_ahead_time);
        for (i = 0; i < drc_cfg.band_num; i++)
        {
            len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE,
                            "DRC_band_seting[%d] threshold = %d, makeup_gain = %f, ratio = %d, attack_time = %d, release_time = %d\n",
                            i, drc_cfg.band_settings[i].threshold, (double)drc_cfg.band_settings[i].makeup_gain, drc_cfg.band_settings[i].ratio,
                            drc_cfg.band_settings[i].attack_time, drc_cfg.band_settings[i].release_time);
        }
#ifdef AUDIO_PROCESS_SUPPORT_BYPASS_EQ
    }
#endif
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "Limiter cfg :\n");
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "knee = %d\n", limiter_cfg.knee);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "look_ahead_time = %d\n", limiter_cfg.look_ahead_time);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "threshold = %d\n", limiter_cfg.threshold);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "makeup_gain = %f\n", (double)limiter_cfg.makeup_gain);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "attack_time = %d\n", limiter_cfg.attack_time);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "release_time = %d\n", limiter_cfg.release_time);
    len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "\n");
    // len += snprintf(cfg_info + len, CFG_INFO_MAX_SIZE, "\n", );
    return cfg_info;
}

void alsa_audio_process_cfg_info_destory(void)
{
    if (cfg_info)
    {
        free(cfg_info);
        cfg_info = NULL;
    }
}

void alsa_audio_process_cfg_info_dump(void)
{
    char *s = NULL;
    alsa_audio_process_cfg_info_create();
    s = alsa_audio_process_get_cfg_info();
    if (s)
    {
        TRACE(0, "%s", s);
    }
    alsa_audio_process_cfg_info_destory();
}

#endif // ALSA_AUDIO_PROCESS_EN