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

#include <errno.h>
#include "regulator.h"
#include "rpmsg_api.h"
#include "hal_cmu.h"
#include "hal_trace.h"

#define LPRINTF(format, ...) TRACE(0, format, ##__VA_ARGS__)
#define LPERROR(format, ...) TRACE(0, "ERROR: " format, ##__VA_ARGS__)

enum PMU_MODULE_T {
	PMU_ANA,
	PMU_DIG,
	PMU_IO,
	PMU_CODEC,
	PMU_RF,
	PMU_INVALID,
};

#define REGULATOR_DCDC_ANA              0
#define REGULATOR_DCDC_DIG              1
#define REGULATOR_DCDC_HPPA             2
#define REGULATOR_DCDC_VDIG             3
#define REGULATOR_LDO_IO                4
#define REGULATOR_LDO_CODEC             5
#define REGULATOR_LDO_VMIC              6
#define REGULATOR_LDO_VRF               7
#define REGULATOR_INVALID               0xff

#define CHECK_MODULE(module) \
    do { \
        if (module == PMU_INVALID) { \
           LPERROR("%s regulator id:%s",__func__, regulator_id_string[dev->desc.id]); \
           goto erro_handler; \
        }\
    } while(0)\

static const char * const regulator_id_string[] = {
	"REGULATOR_DCDC_ANA",
	"REGULATOR_DCDC_DIG",
	"REGULATOR_DCDC_HPPA",
	"REGULATOR_DCDC_VDIG",
	"REGULATOR_LDO_IO",
	"REGULATOR_LDO_CODEC",
	"REGULATOR_LDO_VMIC",
	"REGULATOR_LDO_VRF",
};

static const struct regulator_module modules[] = {
	{ REGULATOR_DCDC_ANA, PMU_ANA },
	{ REGULATOR_DCDC_DIG, PMU_DIG },
	{ REGULATOR_INVALID, PMU_INVALID },
	{ REGULATOR_INVALID, PMU_INVALID },
	{ REGULATOR_LDO_IO, PMU_IO },
	{ REGULATOR_LDO_CODEC, PMU_CODEC },
	{ REGULATOR_INVALID, PMU_INVALID },
	{ REGULATOR_LDO_VRF, PMU_RF },
};

static enum PMU_MODULE_T get_pmu_module(uint32_t id)
{
	int i = 0;
	for (i = 0; i < ARRAY_SIZE(modules); i++) {
		if (modules[i].id == id) {
			return modules[i].module;
		}
	}
	return PMU_INVALID;
}

/*
 * opp table

	cpu0_opp_table: opp_table0 {
		compatible = "operating-points-v2";
		opp-shared;

		opp-600000000 {
			opp-hz = /bits/ 64 <600000000>;
			opp-microvolt = <900000>;
			clock-latency-ns = <40000>;
			opp-suspend;
		};
		opp-800000000 {
			opp-hz = /bits/ 64 <800000000>;
			opp-microvolt = <950000>;
		};
		opp-100000000 {
			opp-hz = /bits/ 64 <100000000>;
			opp-microvolt = <1000000>;
		};
		opp-120000000 {
			opp-hz = /bits/ 64 <120000000>;
			opp-microvolt = <1050000>;
		};
		opp-150000000 {
			opp-hz = /bits/ 64 <150000000>;
			opp-microvolt = <1125000>;
		};
	};

*/

struct opp_item {
	enum HAL_CMU_FREQ_T hz;
	uint32_t microvolt;
};

static const struct opp_item cpu_oop_table[] = {
    #if 0
	{ HAL_CMU_FREQ_600M, 900000 },
	{ HAL_CMU_FREQ_800M, 950000 },
	{ HAL_CMU_FREQ_1000M, 1000000 },
	{ HAL_CMU_FREQ_1200M, 1050000 },
	{ HAL_CMU_FREQ_1500M, 1125000 },
    #endif
};

static enum HAL_CMU_FREQ_T pmu_dig_v_to_freq(int uv)
{
	int i = 0;
	int count = ARRAY_SIZE(cpu_oop_table);
	for (i = 0; i < count; i++) {
		if (uv == cpu_oop_table[i].microvolt) {
			return cpu_oop_table[i].hz;
		}
	}
	return cpu_oop_table[count - 1].hz;
}

static int set_voltage(struct regulator_dev *dev, int min_uV, int max_uV,
		       unsigned int *selector)
{
	enum HAL_CMU_FREQ_T freq;
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 0;
	CHECK_MODULE(module);
	switch (module) {
	case PMU_DIG:
		//trans voltage to sys freq request to pmu controller
		freq = pmu_dig_v_to_freq(min_uV);
		hal_cmu_sys_set_freq(freq);
		break;
	default:
		LPRINTF("%s invalid module:%s", __func__,
			regulator_id_string[dev->desc.id]);
		goto erro_handler;
	}
	return 0;
erro_handler:
	return -1;
}

static int get_voltage(struct regulator_dev *dev)
{
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 900000;
	CHECK_MODULE(module);
	// pmu_module_set_volt(module,);

erro_handler:
	return -1;
}

/* enable/disable regulator */
static int enable(struct regulator_dev *dev)
{
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 0;
	CHECK_MODULE(module);
	// pmu_module_set_volt(module,);
erro_handler:
	return -1;
}

static int disable(struct regulator_dev *dev)
{
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 0;
	CHECK_MODULE(module);
	// pmu_module_set_volt(module,);
erro_handler:
	return -1;
}

static int is_enabled(struct regulator_dev *dev)
{
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 0;
	CHECK_MODULE(module);
	// pmu_module_set_volt(module,);
erro_handler:
	return -1;
}

static int set_reg(struct regulator_dev *dev, uint32_t val)
{
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 0;
	CHECK_MODULE(module);
	// pmu_module_set_volt(module,);
	return 0;
erro_handler:
	return -1;
}

static int get_reg(struct regulator_dev *dev, uint32_t * val)
{
	enum PMU_MODULE_T module = get_pmu_module(dev->desc.id);
	return 0;
	CHECK_MODULE(module);
	// pmu_module_set_volt(module,);
	return 0;
erro_handler:
	return -1;
}

static struct regulator_rpmsg_device regulators;
static struct regulator_ops ops = {
	.enable = enable,
	.disable = disable,
	.get_voltage = get_voltage,
	.set_voltage = set_voltage,
	.is_enabled = is_enabled,
	.get_reg = get_reg,
	.set_reg = set_reg,
};

struct regulator_rpmsg_device *get_regulator_rpmsg_device(void)
{
	struct regulator_rpmsg_device *reg = &regulators;
	reg->ops = &ops;
	reg->rdev = rpmsg_get_dev(0, 0);
	return reg;
}
