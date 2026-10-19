cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

obj-y += best1810/ best1813/ best1806p/ best1810p/

ifeq ($(APSRAM_ENABLE),1)
# APSRAM_VDD1
VCODEC_VOLT ?= 1.8V
else
VCODEC_VOLT ?= 1.7V
endif
ifneq ($(filter-out 1.6V 1.65V 1.7V 1.75V 1.8V 1.9V 1.95V,$(VCODEC_VOLT)),)
$(error Invalid VCODEC_VOLT=$(VCODEC_VOLT))
endif
ifneq ($(VCODEC_VOLT),)
ANA_CFG_FLAGS += -DVCODEC_VOLT=$(subst V,,$(VCODEC_VOLT))
PMU_CFG_FLAGS += -DVCODEC_VOLT=$(subst V,,$(VCODEC_VOLT))
endif

ifeq ($(APSRAM_ENABLE),1)
# APSRAM_VDD2
VANA_VOLT ?= 1.1V
else
VANA_VOLT ?= 1.1V
endif
ifneq ($(filter-out 0.95V 0.97V 1.0V 1.1V 1.15V 1.2V 1.25V 1.3V,$(VANA_VOLT)),)
$(error Invalid VANA_VOLT=$(VANA_VOLT))
endif
ifneq ($(VANA_VOLT),)
PMU_CFG_FLAGS += -DVANA_VOLT=$(subst V,,$(VANA_VOLT))
endif

VEXT_VOLT ?= 1.9V
ifneq ($(filter-out 0.7V 0.8V 0.9V 1.0V 1.1V 1.2V 1.3V 1.35V 1.4V 1.5V 1.6V 1.7V 1.8V 1.9V \
2.0V,$(VEXT_VOLT)),)
$(error Invalid VEXT_VOLT=$(VEXT_VOLT))
endif
ifneq ($(VEXT_VOLT),)
PMU_CFG_FLAGS += -DVEXT_VOLT=$(subst V,,$(VEXT_VOLT))
endif

PMU_SAFE_VOLT_MIN ?= 1
ifeq ($(PMU_SAFE_VOLT_MIN),1)
PMU_CFG_FLAGS += -DPMU_SAFE_VOLT_MIN
endif

ifneq ($(MTEST_LOGIC_VCORE),)
VCORE_STEM :=$(subst .,_,$(MTEST_LOGIC_VCORE))
PMU_CFG_FLAGS += -DMTEST_LOGIC_VCORE=PMU_ITN_VDIG_$(VCORE_STEM)
endif

LOW_POWER_ADC ?= 1
ifeq ($(LOW_POWER_ADC),1)
ANA_CFG_FLAGS += -DLOW_POWER_ADC
endif

ifeq ($(DAC_DRE_GAIN_DC_UPDATE),1)
ANA_CFG_FLAGS += -DDAC_DRE_GAIN_DC_UPDATE
endif

ifeq ($(RC_CLK_ENABLE),1)
ANA_CFG_FLAGS += -DRC_CLK_ENABLE
RC_CFG_FLAGS += -DRC_CLK_ENABLE
PMU_CFG_FLAGS += -DRC_CLK_ENABLE
ifeq ($(SYS_USE_RC_CLK),1)
RC_CFG_FLAGS += -DSYS_USE_RC_CLK
endif
ifeq ($(BTH_USE_RC_CLK),1)
RC_CFG_FLAGS += -DBTH_USE_RC_CLK
endif
ifeq ($(RC_FAST_WAKEUP),1)
RC_CFG_FLAGS += -DRC_FAST_WAKEUP
PMU_CFG_FLAGS += -DRC_FAST_WAKEUP
endif
ifeq ($(RC_USE_VCM),1)
ANA_CFG_FLAGS += -DRC_USE_VCM
RC_CFG_FLAGS += -DRC_USE_VCM
PMU_CFG_FLAGS += -DRC_USE_VCM
endif
endif

ifeq ($(AUDIO_USE_BBPLL),1)
ANA_CFG_FLAGS += -DAUDIO_USE_BBPLL
PMU_CFG_FLAGS += -DAUDIO_USE_BBPLL
endif

ifeq ($(USB_USE_USBPLL),1)
PMU_CFG_FLAGS += -DUSB_USE_USBPLL
USBPHY_CFG_FLAGS += -DUSB_USE_USBPLL
endif

ifeq ($(NO_EXT_PMU),1)
ANA_CFG_FLAGS += -DNO_EXT_PMU
PMU_CFG_FLAGS += -DNO_EXT_PMU
endif

ifeq ($(DAC_DRE_ENABLE),1)
ANA_CFG_FLAGS += -DDAC_DRE_ENABLE
endif

ifneq ($(BBPLL_MHZ),)
PMU_CFG_FLAGS += -DBBPLL_MHZ=$(BBPLL_MHZ)
endif

# USBPLL adds a 1920M option to support DSI high-frequency applications
# USBPLL always 960M
# USBPLL_SYS div from USBPLL, can sel 480M or 240M
# If DSI use USBPLL, also from USBPLL_SYS
USBPLL_MHZ ?= 960
ifneq ($(filter-out 960 980 1920,$(USBPLL_MHZ)),)
$(error Invalid USBPLL_MHZ=$(USBPLL_MHZ))
endif
ifeq ($(USB_HS_SPEED),1)
ifneq ($(USBPLL_MHZ),960)
$(error When USB_HS_SPEED is defined, USBPLL_MHZ must be 960, but got $(USBPLL_MHZ))
endif
endif
ifneq ($(USBPLL_MHZ),)
PMU_CFG_FLAGS += -DUSBPLL_MHZ=$(USBPLL_MHZ)
USBPHY_CFG_FLAGS += -DUSBPLL_MHZ=$(USBPLL_MHZ)
endif

USBPLL_SYS_DIV ?= 2
ifneq ($(filter-out 2 4,$(USBPLL_SYS_DIV)),)
$(error Invalid USBPLL_SYS_DIV=$(USBPLL_SYS_DIV))
endif
ifneq ($(USBPLL_SYS_DIV),)
PMU_CFG_FLAGS += -DUSBPLL_SYS_DIV=$(USBPLL_SYS_DIV)
USBPHY_CFG_FLAGS += -DUSBPLL_SYS_DIV=$(USBPLL_SYS_DIV)
endif

ifeq ($(DSI_USE_USBPLL),1)
PMU_CFG_FLAGS += -DDSI_USE_USBPLL
endif

ifeq ($(SYS_USE_USBPLL),1)
ifeq ($(USBPLL_MHZ),1920)
$(error Error: USBPLL_MHZ cannot be set to 1920 when SYS_USE_USBPLL is enabled!)
endif
PMU_CFG_FLAGS += -DSYS_USE_USBPLL
endif

ifeq ($(DCDC_VOLT_HW_RAMP_ONLY),1)
$(error Invalid Config! $(CHIP) can not use hw ramp!)
PMU_CFG_FLAGS += -DDCDC_VOLT_HW_RAMP_ONLY
endif

ifeq ($(PMU_REG_CFG_DUMP),1)
PMU_CFG_FLAGS += -DPMU_REG_CFG_DUMP
endif

ifneq ($(PSRAM_SPEED),)
PMU_CFG_FLAGS += -DPSRAM_SPEED=$(PSRAM_SPEED)
endif

ifneq ($(APSRAM_SPEED),)
PMU_CFG_FLAGS += -DAPSRAM_SPEED=$(APSRAM_SPEED)
endif

PMU_VDIG_CODEC_ON ?= 1
ifeq ($(PMU_VDIG_CODEC_ON),1)
PMU_CFG_FLAGS += -DPMU_VDIG_CODEC_ON
endif

ifeq ($(XTAL_NORMAL_POWER_OFF),1)
PMU_CFG_FLAGS += -DXTAL_NORMAL_POWER_OFF
endif

ifeq ($(CHIP_HAS_MIP),1)
PMU_CFG_FLAGS += -DCHIP_HAS_MIP
ANA_CFG_FLAGS += -DCHIP_HAS_MIP
endif

ifeq ($(PMU_NTC_MONITOR),1)
PMU_CFG_FLAGS += -DPMU_NTC_MONITOR
ifeq ($(NTC_MONITOR_USE_OSTIMER),1)
PMU_CFG_FLAGS += -DNTC_MONITOR_USE_OSTIMER
else
subdir-ccflags-y += -Iutils/hwtimer_list
endif
endif

ifeq ($(OSC_FAST_WAKEUP),1)
PMU_CFG_FLAGS += -DOSC_FAST_WAKEUP
endif

VUSB_VOLT ?= 3.3V
ifneq ($(filter-out 1.7V 1.8V 1.9V 2.0V 2.1V 2.2V 2.3V 2.4V 2.5V 2.6V 2.7V 2.8V 2.9V 3.0V 3.1V \
3.2V 3.3V 3.4V,$(VUSB_VOLT)),)
$(error Invalid VUSB_VOLT=$(VUSB_VOLT))
endif
ifneq ($(VUSB_VOLT),)
PMU_CFG_FLAGS += -DVUSB_VOLT=$(subst V,,$(VUSB_VOLT))
endif

VIO_VOLT ?= 1.8V
ifneq ($(filter-out 1.7V 1.8V 1.9V 2.0V 2.1V 2.2V 2.3V 2.4V 2.5V 2.6V 2.7V 2.8V 2.9V 3.0V 3.1V \
3.2V 3.3V,$(VIO_VOLT)),)
$(error Invalid VIO_VOLT=$(VIO_VOLT))
endif
ifneq ($(VIO_VOLT),)
PMU_CFG_FLAGS += -DVIO_VOLT=$(subst V,,$(VIO_VOLT))
endif

VSENSOR_VOLT ?= 1.8V
ifneq ($(filter-out 1.7V 1.8V 1.9V 2.0V 2.1V 2.2V 2.3V 2.4V 2.5V 2.6V 2.7V 2.8V 2.9V 3.0V 3.1V \
3.2V 3.3V,$(VSENSOR_VOLT)),)
$(error Invalid VSENSOR_VOLT=$(VSENSOR_VOLT))
endif
ifneq ($(VSENSOR_VOLT),)
PMU_CFG_FLAGS += -DVSENSOR_VOLT=$(subst V,,$(VSENSOR_VOLT))
endif

VEXT2VSENSOR2_VOLT ?= 1.8V
ifneq ($(filter-out 1.0V 1.1V 1.2V 1.3V 1.4V 1.5V 1.6V 1.7V 1.8V 1.9V,$(VEXT2VSENSOR2_VOLT)),)
$(error Invalid VEXT2VSENSOR2_VOLT=$(VEXT2VSENSOR2_VOLT))
endif
ifneq ($(VEXT2VSENSOR2_VOLT),)
PMU_CFG_FLAGS += -DVEXT2VSENSOR2_VOLT=$(subst V,,$(VEXT2VSENSOR2_VOLT))
endif

VEXT2VSENSOR3_VOLT ?= 1.8V
ifneq ($(filter-out 1.0V 1.1V 1.2V 1.3V 1.4V 1.5V 1.6V 1.7V 1.8V 1.9V,$(VEXT2VSENSOR3_VOLT)),)
$(error Invalid VEXT2VSENSOR3_VOLT=$(VEXT2VSENSOR3_VOLT))
endif
ifneq ($(VEXT2VSENSOR3_VOLT),)
PMU_CFG_FLAGS += -DVEXT2VSENSOR3_VOLT=$(subst V,,$(VEXT2VSENSOR3_VOLT))
endif

VEXT2VSENSOR4_VOLT ?= 1.8V
ifneq ($(filter-out 1.0V 1.1V 1.2V 1.3V 1.4V 1.5V 1.6V 1.7V 1.8V 1.9V,$(VEXT2VSENSOR4_VOLT)),)
$(error Invalid VEXT2VSENSOR4_VOLT=$(VEXT2VSENSOR4_VOLT))
endif
ifneq ($(VEXT2VSENSOR4_VOLT),)
PMU_CFG_FLAGS += -DVEXT2VSENSOR4_VOLT=$(subst V,,$(VEXT2VSENSOR4_VOLT))
endif

VEXT2VSENSOR5_VOLT ?= 1.8V
ifneq ($(filter-out 1.0V 1.1V 1.2V 1.3V 1.4V 1.5V 1.6V 1.7V 1.8V 1.9V,$(VEXT2VSENSOR5_VOLT)),)
$(error Invalid VEXT2VSENSOR5_VOLT=$(VEXT2VSENSOR5_VOLT))
endif
ifneq ($(VEXT2VSENSOR5_VOLT),)
PMU_CFG_FLAGS += -DVEXT2VSENSOR5_VOLT=$(subst V,,$(VEXT2VSENSOR5_VOLT))
endif

VAON_VOLT ?= 1.8V
ifneq ($(filter-out 1.6V 1.7V 1.8V 1.9V 2.0V,$(VAON_VOLT)),)
$(error Invalid VAON_VOLT=$(VAON_VOLT))
endif
ifneq ($(VAON_VOLT),)
PMU_CFG_FLAGS += -DVAON_VOLT=$(subst V,,$(VAON_VOLT))
endif

ifeq ($(VAON_ON),1)
PMU_CFG_FLAGS += -DVAON_ON
endif

ifeq ($(NO_VAON_PULLDOWN),1)
PMU_CFG_FLAGS += -DNO_VAON_PULLDOWN
endif

ifeq ($(FLASH_DTR),1)
PMU_CFG_FLAGS += -DFLASH_DTR
endif

ifeq ($(PMU_ITN_DIG_L_ON),1)
RC_CFG_FLAGS += -DPMU_ITN_DIG_L_ON
endif

ifeq ($(LOW_SLEEP_VCORE),1)
PMU_CFG_FLAGS += -DLOW_SLEEP_VCORE
endif

ifeq ($(PMU_BEST1810P_ENABLE), 1)
ccflags-y += -Iplatform/drivers/ana/best1810p/
PMU_CFG_FLAGS += -DCOMPAT_1810P
ANA_CFG_FLAGS += -DCOMPAT_1810P
endif

ifeq ($(PMU_BEST1813_ENABLE), 1)
ccflags-y += -Iplatform/drivers/ana/best1813/
PMU_CFG_FLAGS += -DCOMPAT_1813
ANA_CFG_FLAGS += -DCOMPAT_1813
ifneq ($(CAPSENSOR_ENABLE), 1)
PMU_CFG_FLAGS += -DCAPSENSOR_LEAKAGE_WORKAROUND
ANA_CFG_FLAGS += -DCAPSENSOR_LEAKAGE_WORKAROUND
endif
endif

ifeq ($(PMU_BEST1806P_ENABLE), 1)
ccflags-y += -Iplatform/drivers/ana/best1806p/
PMU_CFG_FLAGS += -DCOMPAT_1806P
ANA_CFG_FLAGS += -DCOMPAT_1806P
endif

CFLAGS_pmu_$(CHIP).o += $(PMU_CFG_FLAGS)
CFLAGS_pmu_itn_$(CHIP).o += $(PMU_CFG_FLAGS)
CFLAGS_pmu_1802_$(CHIP).o += $(PMU_CFG_FLAGS)

CFLAGS_analog_$(CHIP).o += $(ANA_CFG_FLAGS)
CFLAGS_analog_sens_$(CHIP).o += $(ANA_CFG_FLAGS)
CFLAGS_analog1809_$(CHIP).o += $(ANA_CFG_FLAGS)

CFLAGS_rc_$(CHIP).o += $(RC_CFG_FLAGS)

CFLAGS_usbphy_$(CHIP).o += $(USBPHY_CFG_FLAGS)

CFLAGS_xtal_$(CHIP).o += $(XTAL_CFG_FLAGS)
