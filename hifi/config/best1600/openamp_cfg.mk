# ==============================
# METAL config
# ==============================
export METAL_LOG_THREAD			?= 1
export METAL_LOG_COUNT			?= 1
export METAL_LOG_TIMESTAMP		?= 1
export METAL_LOG_DEFAULT_LEVEL	?= 6
export METAL_CONDITION_DEPTH	?= 16

ifeq ($(CPU), hifi4)
export METAL_LOG_LOCALNAME ?= DSPC0
else ifeq ($(CHIP_SUBSYS),bth)
export METAL_LOG_LOCALNAME ?= BTHC0
else ifeq ($(CHIP_SUBSYS),sensor_hub)
export METAL_LOG_LOCALNAME ?= SENSC0
else
export METAL_LOG_LOCALNAME ?= M55C0
endif

# ==============================
# RPTUN MODULE
# ==============================
ifeq ($(OPENAMP_RPTUN),1)
KBUILD_CPPFLAGS += -DOPENAMP_RPTUN
endif

ifneq ($(NO_SLEEP), 1)
export RPTUN_PM ?= 1
endif

# ==============================
# RPCHAN MODULE
# ==============================
export USE_BES_RPCHAN ?= 1
ifeq ($(USE_BES_RPCHAN), 1)
KBUILD_CPPFLAGS += -DUSE_BES_RPCHAN
endif

# ==============================
# OpenAMP APP
# ==============================

