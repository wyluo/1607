# ==============================
# METAL config
# ==============================
export METAL_LOG_THREAD			?= 1
export METAL_LOG_COUNT			?= 1
export METAL_LOG_TIMESTAMP		?= 1
export METAL_LOG_DEFAULT_LEVEL	?= 6
export METAL_CONDITION_DEPTH	?= 16
export METAL_HEAP_SIZE			?= 0x1000

ifeq ($(CPU),xtensa)
export METAL_LOG_LOCALNAME ?= DSPC0
else
export METAL_LOG_LOCALNAME ?= M55C0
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
ifeq ($(RPMSG_SYSFREQ), 1)
KBUILD_CPPFLAGS +=  -DRPMSG_SYSFREQ
endif

ifeq ($(RPMSG_FACTORY),1)
KBUILD_CPPFLAGS += -DRPMSG_FACTORY
endif

ifeq ($(RPMSG_NVRECORD),1)
KBUILD_CPPFLAGS += -DRPMSG_NVRECORD
endif

ifeq ($(RPMSG_PMU),1)
KBUILD_CPPFLAGS += -DRPMSG_PMU
endif
