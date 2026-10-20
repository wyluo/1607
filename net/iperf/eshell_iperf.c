/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "eshell.h"
#include "iperf.h"

static void do_iperf(int argc, char *argv[])
{
    if (iperf_main(argc, argv)) {
        eshell_putstring("ERROR_FAILE\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__FUNCTION__);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "iperf", "iperf [-s]-c host] [options]", do_iperf);