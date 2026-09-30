/*
 * SPDX-FileCopyrightText: Copyright 2021-2024 Arm Limited and/or its affiliates <open-source-office@arm.com>
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/****************************************************************************
 * Includes
 ****************************************************************************/

#include "hal_location.h"
#include "hal_trace.h"
#include "hal_timer.h"

#ifndef NN_DATA_RAM_LOC
#define NN_DATA_RAM_LOC
#endif

#ifndef NN_MODEL_RAM_LOC
#define NN_MODEL_RAM_LOC    NN_DATA_RAM_LOC
#endif

// Inference process
#include "inference_process.hpp"
#include "ethosu_platform_test.h"

// System includes
#include <stdio.h>
#include <vector>

// Model data
#include "input.h"
#include "model.h"
#include "output.h"

#ifdef ETHOSU
#include <ethosu_driver.h>
#include <ethosu_monitor.hpp>
#include <pmu_ethosu.h>
#endif

using namespace std;
using namespace InferenceProcess;

/****************************************************************************
 * InferenceJob
 ****************************************************************************/

// Default to 32 byte alignment for tensor arena due to cache line size
static NN_DATA_RAM_LOC __attribute__((aligned(32))) uint8_t TFLuTensorArena[tensorArenaSize];

class InferenceProcess inferenceProcess(TFLuTensorArena, tensorArenaSize);

#if !defined(ETHOSU_PMU_EVENT_0) || ETHOSU_PMU_EVENT_0 < 0 || ETHOSU_PMU_EVENT_0 >= ETHOSU_PMU_SENTINEL
#undef ETHOSU_PMU_EVENT_0
#define ETHOSU_PMU_EVENT_0 ETHOSU_PMU_AXI0_RD_DATA_BEAT_RECEIVED
#endif

#if !defined(ETHOSU_PMU_EVENT_1) || ETHOSU_PMU_EVENT_1 < 0 || ETHOSU_PMU_EVENT_1 >= ETHOSU_PMU_SENTINEL
#undef ETHOSU_PMU_EVENT_1
#define ETHOSU_PMU_EVENT_1 ETHOSU_PMU_AXI0_WR_DATA_BEAT_WRITTEN
#endif

#if !defined(ETHOSU_PMU_EVENT_2) || ETHOSU_PMU_EVENT_2 < 0 || ETHOSU_PMU_EVENT_2 >= ETHOSU_PMU_SENTINEL
#undef ETHOSU_PMU_EVENT_2
#define ETHOSU_PMU_EVENT_2 ETHOSU_PMU_AXI1_RD_DATA_BEAT_RECEIVED
#endif

#if !defined(ETHOSU_PMU_EVENT_3) || ETHOSU_PMU_EVENT_3 < 0 || ETHOSU_PMU_EVENT_3 >= ETHOSU_PMU_SENTINEL
#undef ETHOSU_PMU_EVENT_3
#define ETHOSU_PMU_EVENT_3 ETHOSU_PMU_NPU_ACTIVE
#endif

#ifdef ETHOSU
namespace {
std::vector<ethosu_pmu_event_type> pmuEventConfig{ethosu_pmu_event_type(ETHOSU_PMU_EVENT_0),
                                                  ethosu_pmu_event_type(ETHOSU_PMU_EVENT_1),
                                                  ethosu_pmu_event_type(ETHOSU_PMU_EVENT_2),
                                                  ethosu_pmu_event_type(ETHOSU_PMU_EVENT_3)};

EthosUMonitor ethosuMonitor(EthosUMonitor::Backend::EVENT_RECORDER);
} // namespace

extern "C" {

#if 0
#include "cmsis.h"
const uint32_t delay = 250ul;
struct ethosu_driver *ethosuDrv;
void SysTick_Handler(void) {
    // Disable systick, preventing new systick interrupt to fire while we call the Ethos-U monitor
    SysTick->CTRL = 0;

    if (ethosuDrv != nullptr) {
        ethosuMonitor.monitorSample(ethosuDrv);

        // Restart the systick timer
        SysTick_Config(delay);
    }
}
#endif

#ifdef BES_MODIFICATION
static uint32_t g_ethosu_begin_ticks = 0;
static uint32_t g_ethosu_run_ticks = 0;
#endif
void ethosu_inference_begin(struct ethosu_driver *drv, void *) {
#ifdef BES_MODIFICATION
    g_ethosu_begin_ticks = hal_fast_sys_timer_get();
#endif

    // ethosuDrv = drv;
    ethosuMonitor.configure(drv, pmuEventConfig);
    // SysTick_Config(delay);
}

void ethosu_inference_end(struct ethosu_driver *drv, void *) {
    // Disable polling
    // SysTick->CTRL = 0;

    // ethosuDrv = nullptr;
    ethosuMonitor.monitorSample(drv);
    ethosuMonitor.release(drv);

#ifdef BES_MODIFICATION
    g_ethosu_run_ticks += hal_fast_sys_timer_get() - g_ethosu_begin_ticks;
#endif
}

#ifdef BES_MODIFICATION
void ethosu_runtime_print(void) {
    TRACE(1, "# Ethosu-U55 inference runtime: %uus", FAST_TICKS_TO_US(g_ethosu_run_ticks));
    ethosuMonitor.printRecord();
    g_ethosu_run_ticks = 0;
    ethosuMonitor.resetRecord();
}
#endif
}
#endif

std::vector<DataPtr> makeDataPtrList(unsigned char* data[], size_t lens[], size_t count) {
    std::vector<DataPtr> result;
    for (size_t i = 0; i < count; ++i) {
        result.emplace_back(data[i], lens[i]);
    }
    return result;
}

int runInference_test(void) {
    TRACE(0, "[%s] model addr: %p, size: %d, TFLuTensorArena addr: %p\n", __func__, networkModelData, sizeof(networkModelData), TFLuTensorArena);

    // Create job
    InferenceJob job(
        string(modelName),
        DataPtr(networkModelData, sizeof(networkModelData)),
        makeDataPtrList(inputs, inputLengths, sizeof(inputLengths)/sizeof(inputLengths[0])),
        makeDataPtrList(outputs, expectedOutputLengths, sizeof(expectedOutputLengths)/sizeof(expectedOutputLengths[0])),
        makeDataPtrList(expectedOutputs, expectedOutputLengths, sizeof(expectedOutputLengths)/sizeof(expectedOutputLengths[0])),
        512
    );

    // Run job
    inferenceProcess.init(job);
    bool failed = inferenceProcess.process(job);
    failed = inferenceProcess.process(job);

    TRACE(0, "Performance monitor merge count %u", ethosuMonitor.getMergeCount());
    TRACE(0, "########## Status of executed job: %s ##########\n", failed ? "Failed" : "Success");

    return failed;
}

int ethosu_platform_test(void)
{
    return runInference_test();
}
