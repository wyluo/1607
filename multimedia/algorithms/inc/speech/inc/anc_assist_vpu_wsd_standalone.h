#ifndef __ANC_ASSIST_VPU_WSD_STANDALONE_H__
#define __ANC_ASSIST_VPU_WSD_STANDALONE_H__

#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include "plat_types.h"
#include "anc_assist.h"

struct AncAssistState2_;

typedef struct AncAssistState2_ AncAssistState2;

#ifdef __cplusplus
extern "C" {
#endif


AncAssistState2 *anc_assist_vpu_wsd_standalone_create(int sample_rate, int sample_bits, int ch_num, int frame_size, const AncAssistConfig *cfg, anc_assist_notify_func_t callback);
int32_t anc_assist_vpu_wsd_standalone_destroy(AncAssistState2 *st);
AncAssistRes anc_assist_vpu_wsd_standalone_process(AncAssistState2 *st, float **ff_mic, uint8_t ff_ch_num, float **fb_mic, uint8_t fb_ch_num, float **talk_mic, uint8_t talk_ch_num, float **ref, uint8_t ref_ch_num, float *vpu_mic, uint32_t frame_len);
int32_t anc_assist_vpu_wsd_standalone_set_cfg_sync(AncAssistState2 *st, AncAssistConfig *cfg);
int32_t anc_assist_vpu_wsd_standalone_set_cfg(AncAssistState2 *st, AncAssistConfig *cfg);

void anc_assist_vpu_wsd_standalone_reset(AncAssistState2 *st);

int32_t anc_assist_vpu_wsd_standalone_get_required_mips(void);

void anc_assist_vpu_wsd_standalone_out_frame_num_thre_change(AncAssistState2 *st,
                                                            uint32_t new_out_frame_num);

#ifdef __cplusplus
}
#endif

#endif
