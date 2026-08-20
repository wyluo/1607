/*
 * SPDX-FileCopyrightText: Copyright 2021-2022 Arm Limited and/or its affiliates <open-source-office@arm.com>
 *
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

#include "ethosu_monitor.hpp"
#include "ethosu_log.h"
#include <inttypes.h>
#include <stdio.h>

EthosUMonitor::EthosUMonitor(Backend __backend, bool _merge) : backend(__backend), merge(_merge) {}

void EthosUMonitor::monitorSample(ethosu_driver *drv) {
    switch (backend) {
    case EVENT_RECORDER: {
        const EthosuEventRecord record = {ETHOSU_PMU_Get_CCNTR(drv),
                                          ETHOSU_PMU_Get_QREAD(drv),
                                          ETHOSU_PMU_Get_STATUS(drv),
                                          {{ethosuEventIds[0], ETHOSU_PMU_Get_EVCNTR(drv, 0)},
                                           {ethosuEventIds[1], ETHOSU_PMU_Get_EVCNTR(drv, 1)},
                                           {ethosuEventIds[2], ETHOSU_PMU_Get_EVCNTR(drv, 2)},
                                           {ethosuEventIds[3], ETHOSU_PMU_Get_EVCNTR(drv, 3)}}};

        // Merge records if qread or status has not changed
        if (merge && prevRecord.qread == record.qread && prevRecord.status == record.status) {
            mergeCount++;
            break;
        }

#ifdef BES_MODIFICATION
        prevRecord.cycleCount += record.cycleCount;
        for (uint32_t i = 0; i < numEvents; i++) {
            prevRecord.event[i].eventCount += record.event[i].eventCount;
        }
#else
        prevRecord.qread  = record.qread;
        prevRecord.status = record.status;
        EventRecordData(EventID(EventLevelDetail, EthosuEventComponentNo, 0), &record, sizeof(record));
#endif

        break;
    }
    case PRINTF:
    default:
#ifdef BES_MODIFICATION
        LOG("PMU={cycleCount=%u%u, events=[%u %u %u %u]}",
            U64_TO_2_U32(ETHOSU_PMU_Get_CCNTR(drv)),
            ETHOSU_PMU_Get_EVCNTR(drv, 0),
            ETHOSU_PMU_Get_EVCNTR(drv, 1),
            ETHOSU_PMU_Get_EVCNTR(drv, 2),
            ETHOSU_PMU_Get_EVCNTR(drv, 3));
#else
        for (size_t i = 0; i < numEvents; i++) {
            LOG("ethosu_pmu_cntr%zd : %" PRIu32 "\n", i, ETHOSU_PMU_Get_EVCNTR(drv, 0));
        }
#endif
    }
}

#ifdef BES_MODIFICATION
void EthosUMonitor::resetRecord() {
    prevRecord.cycleCount = 0;
    prevRecord.qread = 0;
    for (uint32_t i = 0; i < numEvents; i++) {
        prevRecord.event[i].eventCount = 0;
    }
}

void EthosUMonitor::printRecord() {
    LOG("PMU={cycleCount=%u%u, events=[%u %u %u %u]}",
        U64_TO_2_U32(prevRecord.cycleCount),
        prevRecord.event[0].eventCount,
        prevRecord.event[1].eventCount,
        prevRecord.event[2].eventCount,
        prevRecord.event[3].eventCount);
}
#endif

void EthosUMonitor::release(ethosu_driver *drv) {
    ETHOSU_PMU_Disable(drv);
}

size_t EthosUMonitor::getMergeCount() const {
    return mergeCount;
}
