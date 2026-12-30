# XZX project config (non-BES modifications).
# Included at the top of config/common.mk when the build command passes
# XZX_CFG=config/best1607_ibrt/xzx_cfg.mk (see tools/cust/build_1607_cmd_16.sh, all build stages).
# Read after config/<T>/target.mk and before the rest of config/common.mk.

# Switch for all non-BES modifications (make: ifeq ($(XZX_CODE),1), C: #ifdef XZX_CODE).
# Build with XZX_CODE=0 to get the original BES behavior.
export XZX_CODE ?= 1

ifeq ($(XZX_CODE),1)
KBUILD_CPPFLAGS += -DXZX_CODE

ifeq ($(T),best1607_ibrt)
KBUILD_CPPFLAGS += -Iuser_code/power_on_pairing
core-y += user_code/

# Power on pairing (user_code/power_on_pairing, docs/prd.md): seconds in pairing mode until power off.
# A shorter time is only for tests, e.g. XZX_POWER_ON_PAIRING_SEC=60.
export XZX_POWER_ON_PAIRING_SEC ?= 300
# With a mobile/PC record: seconds to reconnect in total, before pairing mode.
export XZX_POWER_ON_RECONNECT_SEC ?= 15
endif
endif
