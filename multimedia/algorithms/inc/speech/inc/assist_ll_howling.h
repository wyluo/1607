#ifndef ASSIST_LL_HOWLING_H
#define ASSIST_LL_HOWLING_H

#include <stdbool.h>
#include "plat_types.h"
#include "custom_allocator.h"

typedef struct {
    uint32_t    ind0;
    uint32_t    ind1;
    uint32_t    time_thd;
    float   power_thd;
} howling_cfg_t;

typedef struct {
    bool debug_en;
    howling_cfg_t   ff_howling_cfg;
    howling_cfg_t   fb_howling_cfg;
} assist_ll_howling_cfg_t;

typedef enum {
    ASSIST_LL_HOWLING_ALGO_STATUS_NO_CHANGED = 0,
    ASSIST_LL_HOWLING_ALGO_STATUS_CHANGED
} assist_ll_howling_algo_status_t;

typedef enum {
    ASSIST_LL_HOWLING_STATUS_INVALID = -1,
    ASSIST_LL_HOWLING_STATUS_NORMAL,
    ASSIST_LL_HOWLING_STATUS_HOWLING,
} assist_ll_howling_status_t;

typedef struct {
    assist_ll_howling_algo_status_t algo_status;
    assist_ll_howling_status_t status;
} assist_ll_howling_res_t;

typedef struct assist_ll_howling_inst_t_ assist_ll_howling_inst_t;

assist_ll_howling_inst_t *assist_ll_howling_create(uint32_t sample_rate, uint32_t frame_size, const assist_ll_howling_cfg_t *cfg, custom_allocator *allocator);
void assist_ll_howling_destory(assist_ll_howling_inst_t *st);
void assist_ll_howling_reset(assist_ll_howling_inst_t *st);
assist_ll_howling_res_t assist_ll_howling_process(assist_ll_howling_inst_t *st, float *ff_mic, float *fb_mic, uint32_t frame_size);

#endif