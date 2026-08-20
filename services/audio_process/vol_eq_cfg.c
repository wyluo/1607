/***************************************************************************
 *
 * Copyright 2015-2015 BES.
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
#include "iir_process.h"
#include "plat_types.h"

/* AUDIO_VOL_CTRL_EQ */
const WEAK IIR_CFG_T audio_eq_cfg_vol_0 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_1 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_2 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_3 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_4 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_5 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_6 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_7 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_8 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_9 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_10 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_11 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_12 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_13 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_14 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_15 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T audio_eq_cfg_vol_16 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 2,
    .param = {
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
        {IIR_TYPE_PEAK, 0,  1000,   0.707},
    }
};

const WEAK IIR_CFG_T * const POSSIBLY_UNUSED audio_eq_cfg_vol_list[] = {
    &audio_eq_cfg_vol_0,
    &audio_eq_cfg_vol_1,
    &audio_eq_cfg_vol_2,
    &audio_eq_cfg_vol_3,
    &audio_eq_cfg_vol_4,
    &audio_eq_cfg_vol_5,
    &audio_eq_cfg_vol_6,
    &audio_eq_cfg_vol_7,
    &audio_eq_cfg_vol_8,
    &audio_eq_cfg_vol_9,
    &audio_eq_cfg_vol_10,
    &audio_eq_cfg_vol_11,
    &audio_eq_cfg_vol_12,
    &audio_eq_cfg_vol_13,
    &audio_eq_cfg_vol_14,
    &audio_eq_cfg_vol_15,
    &audio_eq_cfg_vol_16,
};

const WEAK uint32_t audio_vol_eq_cfg_list_num = sizeof(audio_eq_cfg_vol_list) / sizeof(audio_eq_cfg_vol_list[0]);
