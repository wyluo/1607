/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __HEAD_TRACK_3DOF_H__
#define __HEAD_TRACK_3DOF_H__

struct SENSOR_IMU {
    double a_x;
    double a_y;
    double a_z;
    double g_x;
    double g_y;
    double g_z;
    double temp;
};

struct ADJ_PARAM {
    double v1;
    double v2;
    double v3;
    double v4;
    double v5;
};

struct POSE_S {
    double pitch;
    double yaw;
    double roll;
    double vx;
    double vy;
    double vz;
};

void head_track_3dof_algo(struct POSE_S *pose, struct SENSOR_IMU *sensorImu, struct ADJ_PARAM *adjParam);

void head_track_3dof_algo_with_fix_param(struct POSE_S *pose, struct SENSOR_IMU *sensorImu);

void head_track_3dof_reset(void);

#endif