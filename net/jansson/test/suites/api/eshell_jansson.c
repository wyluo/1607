/*
 * Copyright (c) 2025 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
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

void jansson_test_array(void);
void jansson_test_chaos(void);
void jansson_test_copy(void);
void jansson_test_dump_callback(void);
void jansson_test_dump(void);
void jansson_test_equal(void);
void jansson_test_load_callback(void);
void jansson_test_load(void);
void jansson_test_loaddb(void);
void jansson_test_memory_funcs(void);
void jansson_test_number(void);
void jansson_test_object(void);
void jansson_test_pack(void);
void jansson_test_simple(void);
void jansson_test_sprintf(void);
void jansson_test_unpack(void);
void jansson_test_version(void);

static void do_jansson_test(int argc, char *argv[])
{
    jansson_test_array();
    jansson_test_chaos();
    jansson_test_copy();
    jansson_test_dump_callback();
    jansson_test_dump();
    jansson_test_equal();
    jansson_test_load_callback();
    jansson_test_load();
    jansson_test_loaddb();
    jansson_test_memory_funcs();
    jansson_test_number();
    jansson_test_object();
    jansson_test_pack();
    jansson_test_simple();
    jansson_test_sprintf();
    jansson_test_unpack();
    jansson_test_version();

    eshell_putstring("%s OK\r\n",__FUNCTION__);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "jansson", "jansson auto test", do_jansson_test);
