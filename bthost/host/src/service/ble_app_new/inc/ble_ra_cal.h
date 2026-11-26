#ifndef __BLE_RA_CAL_H__
#define __BLE_RA_CAL_H__

#include "bt_sys_config.h"
#include <stdint.h>
#include <stdbool.h>

/* Distance result shared by prototype and preview paths. */
typedef struct
{
    int16_t  ffo;        /* average freq offset from mode-0 (0.01ppm) */
    float    pbr_dist;  /* PBR distance (m) from mode-2 -- final result */
} lera_dist_info_t;

/**
 * @brief Raw-step-driven distance calculation (preview-compatible).
 *
 * This is the Plan-A entry point: the caller (preview fusion layer) walks the
 * local + remote step streams, extracts per-step raw pointers, and feeds them
 * to the proven PBR pipeline (sort -> dedup -> invalid-filter -> interpolate
 * to 72 channels -> le_cs_algo_cal_distance).
 *
 * @param num_antenna_paths  antenna path count from subevent header
 * @param m2_counter         number of mode-2 steps (== number of channels)
 * @param chan_list          per-mode-2-step channel index (uint8 -> float inside)
 * @param init_pct_data      per-mode-2-step initiator tone_params ptr array
 * @param refl_pct_data      per-mode-2-step reflector tone_params ptr array
 * @param m0_ffo             average measured_freq_offset accumulated from mode-0
 * @param p_dist_info        output distance info
 * @return true if a PBR distance was produced.
 */
bool lera_dist_cal_raw(uint8_t num_antenna_paths,
                       uint8_t m2_counter,
                       const uint8_t *chan_list,
                       const uint8_t * const *init_pct_data,
                       const uint8_t * const *refl_pct_data,
                       int16_t m0_ffo,
                       lera_dist_info_t *p_dist_info);

#endif  /* __BLE_RA_CAL_H__ */
