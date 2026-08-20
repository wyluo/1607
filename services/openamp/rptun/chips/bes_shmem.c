
/****************************************************************************
 * arch/arm/src/common/arm_allocateheap.c
 *
 * Licensed to the Apache Software Foundation (ASF) under one or more
 * contributor license agreements.  See the NOTICE file distributed with
 * this work for additional information regarding copyright ownership.  The
 * ASF licenses this file to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance with the
 * License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.  See the
 * License for the specific language governing permissions and limitations
 * under the License.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <sys/types.h>
#include <stdint.h>
#include <string.h>
#include <rptun/rptun_internel.h>
#include "rptun/chips/rptun_chips.h"
#include "hal_trace.h"

uint32_t bes_shmem_get_rptun_rsc_table_addr(enum rptun_chan_id id,
                        uint32_t rsc_addr, uint32_t rsc_sz)
{
    uint32_t rsc_num;
    struct rptun_rsc_s *rsc;

    if (!rsc_addr || (rsc_sz == 0))
        return 0;

    rsc_num = rsc_sz / sizeof(struct rptun_rsc_s);
    if (rsc_num == 0)
        return 0;

    if ((rsc_num * sizeof(struct rptun_rsc_s)) != rsc_sz)
        return 0;

    rsc = (struct rptun_rsc_s *)rsc_addr;
    for (int i = 0; i < rsc_num; i++) {
        if (rsc->config.rptun_chan_id == id)
            return (uint32_t)rsc;
        rsc++;
    }

    return 0;
}

