ifeq ($(AI_VOICE),1)

#### alexa ai voice ####
AMA_VOICE := 1

#### xiaodu ai voice ####
DMA_VOICE := 0

#### ali ai voice ####
GMA_VOICE := 0

#### BES ai voice ####
SMART_VOICE := 0

#### samsung ai voice ####
BIXBY_WWE := 0

#### xiaowei ai voice ####
TENCENT_VOICE := 0
CUSTOMIZE_VOICE := 0

#### Google related feature ####
# the overall google service switch
# currently, google service includes BISTO and GFPS
export GOOGLE_SERVICE_ENABLE := 1

# BISTO is a GVA service on Bluetooth audio device
# BISTO is an isolated service relative to GFPS
export BISTO_ENABLE ?= 1

# macro switch for reduced_guesture
export REDUCED_GUESTURE_ENABLE ?= 0

# GSOUND_HOTWORD is a hotword library running on Bluetooth audio device
# GSOUND_HOTWORD is a subset of BISTO
export GSOUND_HOTWORD_ENABLE ?= 1

# this is a subset choice for gsound hotword
export GSOUND_HOTWORD_EXTERNAL ?= 1

# this is a subset choice for gsound hotword run m55 or m33
export GSOUND_HOTWORD_EXTERNAL_M55 ?= 0

# this is a subset choice for gsound hotword use x models or y models
export GSOUND_USE_X_MODEL ?= 0

#### VAD config are both for bisto and alexa ####
# 1 to enable the VAD feature, 0 to disable the VAD feature
export VOICE_DETECTOR_SENS_EN ?= 0

#### use the hot word lib of amazon ####
export ALEXA_WWE := 1
#### a subset choice for the hot word lib of amazon -- lite mode####
export ALEXA_WWE_LITE := 1
ifeq ($(ALEXA_WWE),1)
KBUILD_CPPFLAGS += -D__ALEXA_WWE
export USE_THIRDPARTY := 1
#TRACE_BUF_SIZE := 60*1024
FAST_XRAM_SECTION_SIZE := 0x23000

export AMA_ENCODE_USE_SBC := 1

ifeq ($(ALEXA_WWE_LITE),1)
KBUILD_CPPFLAGS += -D__ALEXA_WWE_LITE
export THIRDPARTY_LIB := kws/alexa_lite
else
export THIRDPARTY_LIB := kws/alexa
export MCU_HIGH_PERFORMANCE_MODE := 1
endif
endif

#### use the hot word lib of BES ####
export KWS_ALEXA := 0
ifeq ($(KWS_ALEXA),1)
export MCU_HIGH_PERFORMANCE_MODE :=1
export USE_THIRDPARTY := 1
export THIRDPARTY_LIB := kws/bes

FAST_XRAM_SECTION_SIZE := 0x14000
AQE_KWS_NAME := ALEXA
endif

#### use the hot word lib of bixby ####
ifeq ($(BIXBY_WWE),1)
KBUILD_CPPFLAGS += -D__BIXBY
export USE_THIRDPARTY := 1
FAST_XRAM_SECTION_SIZE ?= 0xF100
export THIRDPARTY_LIB := bixby
# Integer multiple times of encoding chunk size 456 bytes: 57*8 frames
KBUILD_CPPFLAGS += -DVOB_ENCODED_DATA_STORAGE_BUF_SIZE=18240
export BIXBY_VOICE := 1
SV_ENCODE_USE_SBC := 1

KBUILD_CPPFLAGS += -DBIXBY_USE_BESTOOL
export SS_BIXBY_INTEGRATED ?= 1
ifeq ($(SS_BIXBY_INTEGRATED),1)
KBUILD_CPPFLAGS += -DSS_BIXBY_INTEGRATED
endif
endif


# GFPS is google fastpair service
# GFPS is an isolated service relative to BISTO
export GFPS_ENABLE := 1
export SASS_ENABLE := 1
export SPOT_ENABLE := 1
#### Google related feature ####
export OS_TASKCNT ?= 25
export SPP_SERVICE_NUM ?= 6

# micro-soft feature #
export SWIFT_ENABLE := 1

endif # AI_VOICE

