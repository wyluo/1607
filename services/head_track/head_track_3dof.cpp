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
#include <string.h>
#include "hal_timer.h"

#include "head_track_3dof.h"
#include "orientation_math.h"

static double alphaImuFilter = 0.8;
static double alphaVelFilt = 0.8;
static double systemLatency = 0.1;
static int nReads;

static int currTimeImu = 0;
static int prevTimeImu = 0;
static double deltaT;
static double sumAcc[3] = {0,0,0};
static double acc[3], gyro[3];
static double phi;
static double instAngVelGyr;
static double filtAngVel;

static struct QUATERNIONC qTracker;
static struct QUATERNIONC quaternionPredict;
static struct ADJ_PARAM fix_adj_param;

/* if measureBias is false, set the imu bias to the following: */
static double gyrBiasSet[3] = {0.973, 0.227, 0.76};

static void quaternion2EularAnglesXYZ(struct POSE_S *pose, struct QUATERNIONC q)
{
    double test = q.q[2] * q.q[0] + q.q[1] * q.q[3];

    if((float)test > 0.4999f) {
        pose->roll = (double)2.0 * atan2(q.q[2], q.q[0]);
        pose->pitch = PI/2;
        pose->yaw = 0.0;
    }
    if((float)test < -0.4999f) {
        pose->roll = (double)2.0 * atan2(q.q[2], q.q[0]);
        pose->pitch = -PI/2;
        pose->yaw = 0.0;
    }

    double sqx = q.q[1] * q.q[1];
    double sqy = q.q[2] * q.q[2];
    double sqz = q.q[3] * q.q[3];

    pose->yaw = atan2((double)2.0 * q.q[1] * q.q[0] - (double)2.0 * q.q[3] * q.q[2],
                        (double)1.0 - (double)2.0 * sqy - (double)2.0 * sqx);
    pose->roll = asin((double)2.0 * test);
    pose->pitch = atan2((double)2.0 * q.q[3] * q.q[0] - (double)2.0 * q.q[2] * q.q[1],
                        (double)1.0 - (double)2.0 * sqy - (double)2.0 * sqz);
}

void head_track_3dof_algo(struct POSE_S *pose, struct SENSOR_IMU *sensorImu, struct ADJ_PARAM *adjParam)
{
    /* convert from mg to unit of g */
    acc[0] = sensorImu->a_x / (double)1000.0;
    acc[1] = sensorImu->a_y / (double)1000.0;
    acc[2] = sensorImu->a_z / (double)1000.0;

    /* convert from mdeg/sec to unit of deg/sec */
    gyro[0] = (sensorImu->g_x / (double)1000.0) - gyrBiasSet[0];
    gyro[1] = (sensorImu->g_y / (double)1000.0) - gyrBiasSet[1];
    gyro[2] = (sensorImu->g_z / (double)1000.0) - gyrBiasSet[2];

    currTimeImu = TICKS_TO_MS(hal_sys_timer_get());
    deltaT = currTimeImu - prevTimeImu;
    prevTimeImu = currTimeImu;

    if ((nReads >= 0) && (nReads < adjParam->v5)) {
        sumAcc[0] = sumAcc[0] + acc[0];
        sumAcc[1] = sumAcc[1] + acc[1];
        sumAcc[2] = sumAcc[2] + acc[2];
        if (nReads == (adjParam->v5 - 1)){
            sumAcc[0] = sumAcc[0] / adjParam->v5;
            sumAcc[1] = sumAcc[1] / adjParam->v5;
            sumAcc[2] = sumAcc[2] / adjParam->v5;

            struct QUATERNIONC qAcc;
            quaternionCInitWithVal(&qAcc, 0, sumAcc[0], sumAcc[1], sumAcc[2]);
            normalizeC(&qAcc);

            phi = acos(-qAcc.q[1]) * 180 / (double)PI;
            double n = sqrt(pow(-qAcc.q[3],2.0) + pow(qAcc.q[2],2.0));
            double ny = -qAcc.q[3] / n;
            double nz = qAcc.q[2] / n;

            /* initial orientation */
            setFromAngleAxisC(&qTracker, phi, 0.0, ny, nz);

            filtAngVel = sqrt(pow(gyro[0], 2.0) + pow(gyro[1], 2.0) + pow(gyro[2], 2.0));
        }
    } else {
        /* motion model:tracking */
        updatequaternionCompC(&qTracker, &instAngVelGyr, gyro, acc,
                                        deltaT, adjParam->v1, &phi);

        /* motion model: prediction */
        filtAngVel = (1 - adjParam->v2) * filtAngVel + adjParam->v2 * instAngVelGyr;
        cloneC(&quaternionPredict, &qTracker);
        struct QUATERNIONC qTemp;
        setFromAngleAxisC(&qTemp,
                            adjParam->v3 * filtAngVel,
                            gyro[0] / instAngVelGyr,
                            gyro[1] / instAngVelGyr,
                            gyro[2] / instAngVelGyr);
        multiplyC(&quaternionPredict, &quaternionPredict, &qTemp);
        normalizeC(&quaternionPredict);
    }

    quaternion2EularAnglesXYZ(pose, qTracker);
    pose->vx = sensorImu->g_x;
    pose->vy = sensorImu->g_y;
    pose->vz = sensorImu->g_z;
    nReads++;
}

void head_track_3dof_algo_with_fix_param(struct POSE_S *pose, struct SENSOR_IMU *sensorImu)
{
    fix_adj_param.v1 = alphaImuFilter;
    fix_adj_param.v2 = alphaVelFilt;
    fix_adj_param.v3 = systemLatency;
    fix_adj_param.v4 = 0.0;
    fix_adj_param.v5 = 10;

    /* convert from mg to unit of g */
    acc[0] = sensorImu->a_x / (double)1000.0;
    acc[1] = sensorImu->a_y / (double)1000.0;
    acc[2] = sensorImu->a_z / (double)1000.0;

    /* convert from mdeg/sec to unit of deg/sec */
    gyro[0] = (sensorImu->g_x / (double)1000.0) - gyrBiasSet[0];
    gyro[1] = (sensorImu->g_y / (double)1000.0) - gyrBiasSet[1];
    gyro[2] = (sensorImu->g_z / (double)1000.0) - gyrBiasSet[2];

    currTimeImu = TICKS_TO_MS(hal_sys_timer_get());
    deltaT = ((double)(currTimeImu - prevTimeImu))/(double)1000;
    prevTimeImu = currTimeImu;

    if ((nReads >= 0) && (nReads < fix_adj_param.v5)) {
        sumAcc[0] = sumAcc[0] + acc[0];
        sumAcc[1] = sumAcc[1] + acc[1];
        sumAcc[2] = sumAcc[2] + acc[2];
        if (nReads == (fix_adj_param.v5 - 1)) {
            sumAcc[0] = sumAcc[0] / fix_adj_param.v5;
            sumAcc[1] = sumAcc[1] / fix_adj_param.v5;
            sumAcc[2] = sumAcc[2] / fix_adj_param.v5;

            struct QUATERNIONC qAcc;
            quaternionCInitWithVal(&qAcc, 0, sumAcc[0], sumAcc[1], sumAcc[2]);
            normalizeC(&qAcc);

            phi = acos(-qAcc.q[1]) * 180 / (double)PI;
            double n = sqrt(pow(-qAcc.q[3],2.0) + pow(qAcc.q[2],2.0));
            double ny = -qAcc.q[3] / n;
            double nz = qAcc.q[2] / n;

            /*initial orientation*/
            setFromAngleAxisC(&qTracker, phi, 0.0, ny, nz);

            filtAngVel = sqrt(pow(gyro[0], 2.0) + pow(gyro[1], 2.0) + pow(gyro[2], 2.0));
        }
    } else {
        /* tracking */
        updatequaternionCompC(&qTracker, &instAngVelGyr, gyro, acc,
                                        deltaT, fix_adj_param.v1, &phi);

        /* motion model: prediction, angular velocity filtering */
        filtAngVel = (1 - fix_adj_param.v2) * filtAngVel + fix_adj_param.v2 * instAngVelGyr;
        cloneC(&quaternionPredict, &qTracker);
        struct QUATERNIONC qTemp;
        setFromAngleAxisC(&qTemp,
                            fix_adj_param.v3 * filtAngVel,
                            gyro[0] / instAngVelGyr,
                            gyro[1] / instAngVelGyr,
                            gyro[2] / instAngVelGyr);
        multiplyC(&quaternionPredict, &quaternionPredict, &qTemp);
        normalizeC(&quaternionPredict);
    }

    quaternion2EularAnglesXYZ(pose, qTracker);
    pose->vx = sensorImu->g_x;
    pose->vy = sensorImu->g_y;
    pose->vz = sensorImu->g_z;
    nReads++;
}

void head_track_3dof_reset(void)
{
    nReads = 0;
    memset(sumAcc, 0, sizeof(sumAcc));
    memset(acc, 0, sizeof(acc));
    memset(gyro, 0, sizeof(gyro));
}
