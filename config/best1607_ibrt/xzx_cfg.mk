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
KBUILD_CPPFLAGS += -Iuser_code/power_on_pairing -Iuser_code/mfb_key
core-y += user_code/

# Power on pairing (user_code/power_on_pairing, docs/bt_prd.md): seconds in pairing mode until power off.
# A shorter time is only for tests, e.g. XZX_POWER_ON_PAIRING_SEC=60.
export XZX_POWER_ON_PAIRING_SEC ?= 300
# With a mobile/PC record: seconds to reconnect in total, before pairing mode.
export XZX_POWER_ON_RECONNECT_SEC ?= 15

# MFB key (user_code/mfb_key, docs/key_func.md): volume starts after a 1.5 s press, then one step every 600 ms.
KBUILD_CPPFLAGS += -DCFG_SW_KEY_LPRESS_THRESH_MS=1500 -DCFG_SW_KEY_REPEAT_THRESH_MS=600

# Separate volume tables for music and calls: codec_dac_a2dp_vol / codec_dac_hfp_vol in tgt_hardware.c.
export CODEC_DAC_MULTI_VOLUME_TABLE := 1

# Left / right comes from GPIO34 (user_code/board/xzx_side.c). Debug only, not for mass production:
# XZX_FORCE_SIDE=left or right ignores the pin, one build per earphone.
export XZX_FORCE_SIDE ?=
ifneq ($(filter-out left right,$(XZX_FORCE_SIDE)),)
$(error XZX_FORCE_SIDE must be left, right or empty, not "$(XZX_FORCE_SIDE)")
endif
endif
endif
