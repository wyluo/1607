/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifdef IQ_CALI_TEST
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "mem_test.h"
#include "plat_addr_map.h"

#ifdef BTH_BT_TEST
extern int bth_test(void);
#else
extern int iq_cali_test(void);
#endif

void bt_calib_test(void)
{
	int err = 0;

    TRACE(0, "%s: start", __func__);

#ifdef BTH_BT_TEST
	err = bth_test();
#else
	err = iq_cali_test();
#endif
    if (err) {
        TRACE(2,"%s: test fail ###, err=%d", __func__, err);
        hal_cmu_simu_fail();
        //mem_test_save_error2(err, 0, MTEST_ERRCODE_CPU, 0);
        mem_test_set_module_state(MTEST_MODULE_CPU, MTEST_CASE_BT_IQ_CALI, MEM_TEST_FAILED);
        mem_test_update_info();
        test_exit();
    } else {
        mem_test_set_module_state(MTEST_MODULE_CPU, MTEST_CASE_BT_IQ_CALI, MEM_TEST_PASSED);
        TRACE(1, "%s: success", __func__);
    }
}
#endif /* IQ_CALI_TEST */
