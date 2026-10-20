/***************************************************************************
 *
 * Copyright 2026 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __WIFI_DRV_CALI_FEM_POWER_H__
#define __WIFI_DRV_CALI_FEM_POWER_H__

#include "wifi_drv.h"

/**
 * @brief TX Power Calibration State Structure
 *
 * Contains all state variables required for TX power calibration,
 * including gain control, single tone testing, iterative search,
 * and voltage control parameters.
 */
typedef struct {
    /* ==================== Gain Control ==================== */
    /**
     * @brief Temporary gain value
     *
     * Used to store intermediate gain values during calculation,
     * typically used during TX power calibration.
     */
    int16_t tmp_gain;
    /* ==================== Single Tone Test Parameters ==================== */
    /**
     * @brief TX single tone test length
     * 
     * Duration or number of samples for single tone signal,
     * used for power measurement.
     */
    uint32_t txsingletone_len;
    /* ==================== Iterative Search Parameters ==================== */
    /**
     * @brief Iteration counter
     * 
     * Tracks the number of iterations during search or calibration process.
     */
    uint32_t iter_cnt;
    /**
     * @brief Search step size
     *
     * Step value used for linear search or stepwise adjustment.
     */
    uint16_t find_step;
    /**
     * @brief Search range upper bound
     *
     * Upper boundary for binary search or range search.
     */
    uint16_t upper;
    /**
     * @brief Search range lower bound
     *
     * Lower boundary for binary search or range search.
     */
    uint16_t lower;
    /* ==================== Voltage Control Parameters ==================== */
    /**
     * @brief Current voltage value
     *
     * Real-time measured or calculated current voltage.
     */
    float cur_voltage;
    /**
     * @brief Target voltage value
     *
     * Desired target voltage for closed-loop control.
     */
    float target_voltage;
    /**
     * @brief Voltage upper limit
     *
     * Safety upper bound for voltage control to prevent overvoltage.
     */
    float upper_voltage;
    /**
     * @brief Voltage lower limit
     *
     * Safety lower bound for voltage control to prevent undervoltage.
     */
    float lower_voltage;
} tx_power_state_t;

uint16_t wifi_cali_tx_power_read_gpadc0(void);

void wifi_cali_fem_pdt(void);

#endif //__WIFI_DRV_CALI_FEM_POWER_H__