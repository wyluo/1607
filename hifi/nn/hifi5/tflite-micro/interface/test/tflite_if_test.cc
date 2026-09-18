/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "hal_trace.h"
#include "hal_location.h"

#include "tflite_if.h"
#include "tflite_if_test.h"

#if !defined(XTENSA)
#include "dwt.h"
#endif

#ifdef ETHOSU_ARCH
#include "ethosu_driver.h"
#endif

#ifndef NN_DATA_RAM_LOC
#define NN_DATA_RAM_LOC
#endif

#ifndef NN_MODEL_RAM_LOC
#define NN_MODEL_RAM_LOC    NN_DATA_RAM_LOC
#endif

// Model data
#ifndef TFLITE_IF_TEST_MODEL
#define TFLITE_IF_TEST_MODEL generic/anomaly_detection_8x8
#endif

#define MODEL_STR_INNER(x) #x
#define MODEL_STR(x) MODEL_STR_INNER(x)
#include MODEL_STR(models/TFLITE_IF_TEST_MODEL/input.h)
#include MODEL_STR(models/TFLITE_IF_TEST_MODEL/model.h)
#include MODEL_STR(models/TFLITE_IF_TEST_MODEL/output.h)

#define OP_COUNT 99
#define SIZE_PER_OP 48
#define BASE_HEAP_BUFF_SIZE 256
// ext_heap provides alloc function
#define HEAP_BUFF_SIZE       (SIZE_PER_OP * OP_COUNT + BASE_HEAP_BUFF_SIZE)
static uint8_t heap_buff[HEAP_BUFF_SIZE];
#include "heap_api.h"

// Default to 32 byte alignment for tensor arena due to cache line size
static NN_DATA_RAM_LOC __attribute__((aligned(32))) uint8_t TFLuTensorArena[tensorArenaSize];

#if !defined(XTENSA)
#define GET_TIME_ENTER(id) \
    static uint32_t s_time##id, e_time##id, n_cycle##id; \
    dwt_enable();   \
    TRACE_FLUSH();  \
    hal_sys_timer_delay(16);    \
    s_time##id = hal_fast_sys_timer_get();  \
    dwt_reset_cycle_cnt();

#define GET_TIME_EXIT(id, func)    \
    n_cycle##id = dwt_read_cycle_cnt(); \
    e_time##id = hal_fast_sys_timer_get();  \
    TRACE_FLUSH();  \
    hal_sys_timer_delay(16);    \
    TRACE(3, "[%s] cost %dus cycle: %d at sysfreq %d\n", \
        func, \
        FAST_TICKS_TO_US(e_time##id - s_time##id), \
        n_cycle##id, \
        hal_sys_timer_calc_cpu_freq(5, 0));
#else
#define GET_TIME_ENTER(id) \
    static uint32_t s_time##id, e_time##id, s_cycle##id, e_cycle##id; \
    TRACE_FLUSH();  \
    hal_sys_timer_delay(16);    \
    s_time##id = hal_fast_sys_timer_get();  \
    s_cycle##id = xthal_get_ccount();

#define GET_TIME_EXIT(id, func)    \
    e_cycle##id = xthal_get_ccount(); \
    e_time##id = hal_fast_sys_timer_get();  \
    TRACE_FLUSH();  \
    hal_sys_timer_delay(16);    \
    TRACE(3, "[%s] cost %dus cycle: %d at sysfreq %d\n", \
        func, \
        FAST_TICKS_TO_US(e_time##id - s_time##id), \
        e_cycle##id - s_cycle##id, \
        hal_sys_timer_calc_cpu_freq(5, 0));
#endif

static void setInputs(uint8_t **inputs, uint8_t *datas[], uint32_t data_size, uint32_t lens[])
{
    for (uint32_t ch = 0; ch < data_size; ch++) {
        if (inputs[ch] == nullptr) {
            TRACE(TR_LEVEL_ERROR, "inputs[%d] is null.", ch);
            return;
        }

        if (datas[ch] != NULL) {
            memcpy(inputs[ch], datas[ch], lens[ch] * sizeof(uint8_t));
        } else {
#if INPUT_DATA_BYTES == 1
            int8_t *model_input = (int8_t *)inputs[ch];
#else
            int16_t *model_input = (int16_t *)inputs[ch];
#endif
            for (uint32_t i = 0; i < lens[ch]; i++) {
                inputs[ch][i] = i % 100;
            }
        }
    }
}

static bool compareOfm(uint8_t **outputs, uint8_t *datas[], uint32_t data_size, uint32_t lens[])
{
    for (uint32_t ch = 0; ch < data_size; ch++) {
        if (outputs[ch] == nullptr) {
            TRACE(TR_LEVEL_ERROR, "outputs[%d] is null.", ch);
            return false;
        }

        if (datas[ch] != NULL) {
            const unsigned char *exp = (unsigned char*)datas[ch];
            const unsigned char *out_data = (unsigned char*)outputs[ch];
            for (uint32_t i = 0; i < lens[ch]; i++) {
                if (out_data[i] != exp[i]) {
                    TRACE(TR_LEVEL_ERROR, "Output[%u][%u] mismatch: expected=%02x, network=%02x",
                            ch,
                            i,
                            exp[i],
                            out_data[i]);
                    return false;
                }
            }
        } else {
#if INPUT_DATA_BYTES == 1
            int8_t *model_output = (int8_t *)outputs[ch];
#else
            int16_t *model_output = (int16_t *)outputs[ch];
#endif
            for (uint32_t i = 0; i < expectedOutputLengths[0]; i++) {
                TRACE(3, "model_output[%d] = %d", i, model_output[i]);
            }
        }
    }

    TRACE(0, "[%s] Test result: Success\n", __func__);

    return true;
}

static void printResult(uint8_t**outputs, uint32_t data_size, uint32_t lens[])
{
    for (unsigned i = 0; i < data_size; ++i) {
        if (outputs[i] == nullptr) {
            return;
        }

        uint8_t* data = (uint8_t*)outputs[i];
        uint32_t j = lens[i]-1;
        TRACE(TR_LEVEL_INFO, "tensor[%d][%d] = %d", i, j, data[j]);
    }
}

static void _register_ops(TfliteOpResolver *r) {
#ifdef ETHOSU_ARCH
    tflite_if_op_add_EthosU(r);
#endif

    tflite_if_op_add_ReverseV2(r);

    tflite_if_op_add_FullyConnected(r);
    tflite_if_op_add_Conv2D(r);
    tflite_if_op_add_DepthwiseConv2D(r);
    tflite_if_op_add_AveragePool2D(r);
    tflite_if_op_add_Softmax(r);
    tflite_if_op_add_Add(r);
    tflite_if_op_add_Reshape(r);
}

int tflite_if_test(void)
{
    uint32_t num_inputs = sizeof(inputLengths) / sizeof(inputLengths[0]);
    uint32_t num_outputs = sizeof(expectedOutputLengths) / sizeof(expectedOutputLengths[0]);
    uint8_t *inputs_[num_inputs];
    uint8_t *outputs_[num_outputs];

    TRACE(0, "########## [%s] model: %s ##########", __func__, modelName);
    TRACE(0, "[%s] model addr: %p, size: %d, TFLuTensorArena addr: %p\n", __func__, networkModelData, sizeof(networkModelData), TFLuTensorArena);
    TRACE(0, "tensorArenaSize = %d", tensorArenaSize);

#ifdef ETHOSU_ARCH
    int user_id = ethosu_bes_open();
#endif

    med_heap_init(heap_buff, HEAP_BUFF_SIZE);
    custom_allocator *allocater = default_allocator();

    TfliteState* st = tflite_if_create(
        inputs_,
        outputs_,
        TFLuTensorArena,
        tensorArenaSize,
        networkModelData,
        sizeof(networkModelData),
        _register_ops,
        allocater
    );

    if (st == nullptr) {
        return -1;
    }

    setInputs(inputs_, inputs, num_inputs, inputLengths);

    GET_TIME_ENTER(1);
    tflite_if_process(st);
    GET_TIME_EXIT(1, "tflite_if_process");

    printResult(outputs_, num_outputs, expectedOutputLengths);
    compareOfm(outputs_, expectedOutputs, num_outputs, expectedOutputLengths);

    tflite_if_destory(st);
    st = nullptr;

#ifdef ETHOSU_ARCH
    ethosu_bes_close(user_id);
#endif

    return 0;
}
