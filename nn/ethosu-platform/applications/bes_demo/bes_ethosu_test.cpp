/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "hal_trace.h"
#include "hal_location.h"
#include "tensorflow/lite/micro/micro_time.h"

#ifndef NN_DATA_RAM_LOC
#define NN_DATA_RAM_LOC
#endif

#ifndef NN_MODEL_RAM_LOC
#define NN_MODEL_RAM_LOC    NN_DATA_RAM_LOC
#endif

// Model data
#include "input.h"
#include "model.h"
#include "output.h"

#define OP_COUNT 98
#define SIZE_PER_OP 48
#define BASE_HEAP_BUFF_SIZE 256
// ext_heap provides alloc function
#define HEAP_BUFF_SIZE       (SIZE_PER_OP * OP_COUNT + BASE_HEAP_BUFF_SIZE)
#include "ext_heap.h"
#include "ethosu_platform_test.h"
#include "tflite_if.h"

// Default to 32 byte alignment for tensor arena due to cache line size
static NN_DATA_RAM_LOC __attribute__((aligned(32))) uint8_t TFLuTensorArena[tensorArenaSize];

static void setInputs(uint8_t**inputs, uint8_t* datas[], uint32_t data_size, uint32_t lens[])
{
    for (size_t i = 0; i < data_size; ++i) {
        if (inputs[i] == nullptr) {
            TRACE(TR_LEVEL_ERROR, "inputs[%d] is null.", i);
            return;
        }
        memcpy(inputs[i], datas[i], lens[i] * sizeof(uint8_t));
    }
}

static bool compareOfm(uint8_t**outputs, uint8_t* datas[], uint32_t data_size, uint32_t lens[])
{
    for (unsigned int i = 0; i < data_size; i++) {
        if (outputs[i] == nullptr) {
            TRACE(TR_LEVEL_ERROR, "outputs[%d] is null.", i);
            return false;
        }

        const unsigned char *exp = (unsigned char*)datas[i];
        const unsigned char *out_data = (unsigned char*)outputs[i];
        for (unsigned int j = 0; j < lens[i]; ++j) {
            if (out_data[j] != exp[j]) {
                TRACE(TR_LEVEL_ERROR, "Expected output tensor data mismatch: index=%u, offset=%u, "
                        "expected=%02x, network=%02x\n",
                        i,
                        j,
                        exp[j],
                        out_data[j]);
                return false;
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
    tflite_if_op_add_EthosU(r);
}

int bes_ethosu_test(void)
{
    uint32_t num_inputs = sizeof(inputLengths) / sizeof(inputLengths[0]);
    uint32_t num_outputs = sizeof(expectedOutputLengths) / sizeof(expectedOutputLengths[0]);
    uint8_t* inputs_[num_inputs];
    uint8_t* outputs_[num_outputs];

    ext_heap_init();

    TRACE(0, "[%s] model addr: %p, size: %d, TFLuTensorArena addr: %p\n", __func__, networkModelData, sizeof(networkModelData), TFLuTensorArena);

    TfliteState* st = tflite_if_create(
        inputs_,
        outputs_,
        TFLuTensorArena,
        tensorArenaSize,
        networkModelData,
        sizeof(networkModelData),
        _register_ops,
        &ext_allocator
    );

    if (st == nullptr) {
        return -1;
    }

    setInputs(inputs_, inputs, num_inputs, inputLengths);
    uint32_t cpuCyclesBegin = tflite::GetCurrentTimeTicks();
    tflite_if_process(st);
    uint32_t cpuCyclesEnd = tflite::GetCurrentTimeTicks();
    TRACE(2, "Inference runtime: %d CPU cycles total", cpuCyclesEnd - cpuCyclesBegin);

    printResult(outputs_, num_outputs, expectedOutputLengths);
    compareOfm(outputs_, expectedOutputs, num_outputs, expectedOutputLengths);

    tflite_if_destory(st);
    st = nullptr;

    ext_heap_deinit();

    return 0;
}

int ethosu_platform_test(void)
{
    return bes_ethosu_test();
}
