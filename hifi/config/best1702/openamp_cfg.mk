# ==============================
# METAL config
# ==============================
export METAL_LOG_THREAD			?= 1
export METAL_LOG_COUNT			?= 1
export METAL_LOG_TIMESTAMP		?= 1
export METAL_LOG_DEFAULT_LEVEL	?= 6
export METAL_CONDITION_DEPTH	?= 16

ifeq ($(CPU),hifi4)
export METAL_LOG_LOCALNAME ?= DSPC0
else ifeq ($(CHIP_SUBSYS),bth)
ifeq ($(CHIP_ROLE_CP), 1)
export METAL_LOG_LOCALNAME ?= BTHC1
else
export METAL_LOG_LOCALNAME ?= BTHC0
endif # CHIP_ROLE_CP
else
ifeq ($(CPU), hifi4)
export METAL_LOG_LOCALNAME ?= DSPC0
else
ifeq ($(CHIP_ROLE_CP), 1)
export METAL_LOG_LOCALNAME ?= M55C1
else
export METAL_LOG_LOCALNAME ?= M55C0
endif # CHIP_ROLE_CP
endif # hifi4
endif

# ==============================
# RPTUN MODULE
# ==============================
ifeq ($(OPENAMP_RPTUN),1)
KBUILD_CPPFLAGS += -DOPENAMP_RPTUN
endif

ifneq ($(NO_SLEEP),1)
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

