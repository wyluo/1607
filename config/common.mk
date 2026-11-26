
add_if_exists = $(foreach d,$(1),$(if $(wildcard $(srctree)/$(d)),$(d) ,))

# -------------------------------------------
# CHIP selection
# -------------------------------------------

export CHIP

include $(srctree)/config/chips/$(CHIP).mk

ifneq ($(CHIP_SUBTYPE),)
ifneq ($(SUBTYPE_VALID),1)
$(error Invalid CHIP_SUBTYPE=$(CHIP_SUBTYPE) for CHIP=$(CHIP))
endif
export CHIP_SUBTYPE
endif

ifneq ($(CHIP_SUBSYS),)
ifneq ($(SUBSYS_VALID),1)
$(error Invalid CHIP_SUBSYS=$(CHIP_SUBSYS) for CHIP=$(CHIP))
endif
export CHIP_SUBSYS
endif

ifeq ($(CPU),)
CPU := m33
endif
export CPU

ifneq ($(filter a%,$(CPU)),)
ifeq ($(filter armca%.lds,$(LDS_FILE)),)
# Override lds file
LDS_FILE := armca.lds
endif

ifeq ($(GEN_BOOT_SECTION),1)
LDS_CPPFLAGS += -DGEN_BOOT_SECTION
endif

ifeq ($(EXEC_IN_RAM),1)
LDS_CPPFLAGS += -DEXEC_IN_RAM
else ifeq ($(EXEC_IN_PSRAM),1)
LDS_CPPFLAGS += -DEXEC_IN_PSRAM
endif
endif

ifeq ($(CHIP_HAS_USB),1)
KBUILD_CPPFLAGS += -DCHIP_HAS_USB
ifeq ($(APP_UVC_DEMO),1)
KBUILD_CPPFLAGS += -DAPP_UVC_DEMO
ifeq ($(TAKE_PHOTO_MODE),1)
ifeq ($(DIRECT_STREAM_MODE),1)
$(error TAKE_PHOTO_MODE and DIRECT_STREAM_MODE cannot be enabled at the same time)
endif
export USB_SG_DMA ?= 1
export USB_ISO ?= 1
endif # TAKE_PHOTO_MODE

ifeq ($(DIRECT_STREAM_MODE),1)
override USB_SG_DMA := 0
endif # DIRECT_STREAM_MODE
endif # APP_UVC_DEMO
endif # CHIP_HAS_USB

ifeq ($(NO_TRUSTZONE),1)
KBUILD_CPPFLAGS += -DNO_TRUSTZONE
endif

ifeq ($(RAM_SIMU_CMU_REG),1)
KBUILD_CPPFLAGS += -DRAM_SIMU_CMU_REG
export ROM_ENTRY_HOOK := 1
endif

ifneq ($(filter 1,$(NO_CP) $(ARM_CMSE)),)
export CHIP_HAS_CP := 0
export CP_IN_SAME_EE := 0
export CP_AS_SUBSYS := 0
export CHIP_ROLE_CP := 0
endif
ifeq ($(CHIP_HAS_CP),1)
ifneq ($(CP_AS_SUBSYS),1)
ifneq ($(CHIP_ROLE_CP),1)
export CP_IN_SAME_EE ?= 1
endif
endif
endif
ifneq ($(filter 1, $(CP_IN_SAME_EE) $(CP_AS_SUBSYS) $(CHIP_ROLE_CP)),)
ifneq ($(CHIP_HAS_CP),1)
$(error CP_IN_SAME_EE/CP_AS_SUBSYS/CHIP_ROLE_CP is invalid without CHIP_HAS_CP)
endif
ifneq ($(words $(filter 1, $(CP_IN_SAME_EE) $(CP_AS_SUBSYS) $(CHIP_ROLE_CP))),1)
$(error CP_IN_SAME_EE/CP_AS_SUBSYS/CHIP_ROLE_CP can NOT be enabled at the same time)
endif
ifeq ($(CP_IN_SAME_EE),1)
# Main CPU and CP CPU are running in the same execution environment (sharing the same code and data)
KBUILD_CPPFLAGS += -DCP_IN_SAME_EE
ifeq ($(CP_ALWAYS_ON_DATA),1)
KBUILD_CPPFLAGS += -DCP_ALWAYS_ON_DATA
endif
endif
ifeq ($(CP_AS_SUBSYS),1)
# This is main CPU and CP CPU will run as subsys
KBUILD_CPPFLAGS += -DCP_AS_SUBSYS
endif
ifeq ($(CHIP_ROLE_CP),1)
# This is CP CPU, running as subsys
KBUILD_CPPFLAGS += -DCHIP_ROLE_CP
NO_ISPI ?= 1
export NO_CMU_INIT ?= 1
endif
endif

ifeq ($(CP1_AS_SUBSYS),1)
KBUILD_CPPFLAGS += -DCP1_AS_SUBSYS
endif

ifeq ($(CP2_AS_SUBSYS),1)
KBUILD_CPPFLAGS += -DCP2_AS_SUBSYS
endif

ifeq ($(CHIP_HAS_AUDIO_CONST_ROM),1)
KBUILD_CPPFLAGS += -DCHIP_HAS_AUDIO_CONST_ROM
endif

ifneq ($(CHIP_DMA_CFG_IDX),)
KBUILD_CPPFLAGS += -DCHIP_DMA_CFG_IDX=$(CHIP_DMA_CFG_IDX)
endif

ifeq ($(CORE_SLEEP_POWER_DOWN),1)
KBUILD_CPPFLAGS += -DCORE_SLEEP_POWER_DOWN
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
KBUILD_CPPFLAGS += -DSUBSYS_FLASH_BOOT
endif

ifeq ($(COMMON_IRQ_ENTRY),1)
KBUILD_CPPFLAGS += -DCOMMON_IRQ_ENTRY
ifeq ($(NO_IRQ_EXIT_CB),1)
KBUILD_CPPFLAGS += -DNO_IRQ_EXIT_CB
endif
endif

ifneq ($(SECURE_BOOT_VER),)
KBUILD_CPPFLAGS += -DSECURE_BOOT_VER=$(SECURE_BOOT_VER)
endif

ifeq ($(CHIP_HAS_EXT_PMU),1)
export PMU_IRQ_UNIFIED ?= 1
endif

# -------------------------------------------
# Standard C library
# -------------------------------------------
export NUTTX_BUILD ?= 0

export NOSTD
export LIBC_ROM

ifeq ($(NOSTD),1)

ifeq ($(AOS_FS_ENABLE),1)
$(error Invalid configuration: AOS_FS_ENABLE needs standard C library support)
endif
ifeq ($(RTOS),1)
ifneq ($(NO_LIBC),1)
$(error Invalid configuration: RTOS needs standard C library support)
endif
endif

ifneq ($(NO_LIBC),1)
core-y += utils/libc/
KBUILD_CPPFLAGS += -Iutils/libc/inc
endif

SPECS_CFLAGS :=

LIB_LDFLAGS := $(filter-out -lstdc++ -lsupc++ -lm -lc -lgcc -lnosys,$(LIB_LDFLAGS))

KBUILD_CPPFLAGS += -ffreestanding
ifeq ($(TOOLCHAIN),armclang)
# 1) Avoid -nostdinc
#    CMSIS header files need arm_compat.h, which is one of toolchain's standard header files
# 2) Always -nostdlib for compiling C/C++ files
#    Never convert standard API calls to non-standard library calls, but just emit standard API calls
# 3) Avoid -nostdlib for linking final image
#    Some 64-bit calculations and math functions need toolchain's standard library
KBUILD_CPPFLAGS += -nostdlib
else
KBUILD_CPPFLAGS += -nostdinc
CFLAGS_IMAGE += -nostdlib
endif

KBUILD_CPPFLAGS += -DNOSTD

else # NOSTD != 1

ifneq ($(filter 1,$(LIBC_ROM) $(LIBC_OVERRIDE)),)
core-y += utils/libc/
endif

ifeq ($(TOOLCHAIN),armclang)
LIB_LDFLAGS := $(filter-out -lsupc++,$(LIB_LDFLAGS))
else
LIB_LDFLAGS += -lm -lc -lgcc
ifeq ($(SEMIHOST_ENABLE), 1)
SPECS_CFLAGS := --specs=rdimon.specs
LIB_LDFLAGS += -lrdimon
else
SPECS_CFLAGS := --specs=nano.specs
LIB_LDFLAGS += -lnosys
endif
endif

endif # NOSTD != 1

# -------------------------------------------
# RTOS library
# -------------------------------------------

export RTOS

ifeq ($(RTOS),1)

ifeq ($(CPU),m4)
KERNEL ?= RTX
else
KERNEL ?= RTX5
ifeq ($(KERNEL),RTX)
$(error RTX doesn't support $(CPU))
endif
endif

export KERNEL

VALID_KERNEL_LIST := RTX RTX5 FREERTOS NUTTX RTTHREAD LITEOS_M LITEOS_A RHINO

ifeq ($(filter $(VALID_KERNEL_LIST),$(KERNEL)),)
$(error Bad KERNEL=$(KERNEL). Valid values are: $(VALID_KERNEL_LIST))
endif

core-y += rtos/

KBUILD_CPPFLAGS += -DRTOS
KBUILD_CPPFLAGS += -DKERNEL_$(KERNEL)

ifeq ($(KERNEL),LITEOS_M)
KBUILD_CPPFLAGS += -DPOSIX_SUPPORT
ifeq ($(GEN_LIB),1)
KBUILD_CPPFLAGS += -DOHOS_LIB
endif
ifeq ($(SDK),1)
KBUILD_CPPFLAGS += -DOHOS_SDK
endif
endif

ifeq ($(KERNEL),NUTTX)
LIB_LDFLAGS := $(filter-out -lstdc++ -lc -lnosys,$(LIB_LDFLAGS)) -nodefaultlibs -nostdlib
KBUILD_CPPFLAGS += \
	-Iinclude/rtos/nuttx/
else ifeq ($(KERNEL),RTX)
KBUILD_CPPFLAGS += \
	-Iinclude/rtos/rtx/
KBUILD_CPPFLAGS += -D__RTX_CPU_STATISTICS__=1
#KBUILD_CPPFLAGS += -DTASK_HUNG_CHECK_ENABLED=1
else ifeq ($(KERNEL),RTX5)
OS_IDLESTKSIZE ?= 1024
KBUILD_CPPFLAGS += \
	-Iinclude/rtos/rtx5/
KBUILD_CPPFLAGS += -D__RTX_CPU_STATISTICS__=1
#KBUILD_CPPFLAGS += -DTASK_HUNG_CHECK_ENABLED=1
else ifeq ($(KERNEL),RTTHREAD)
export OSTICK_USE_FAST_TIMER ?= 1
KBUILD_CPPFLAGS += -DRTT_APP_SUPPORT
KBUILD_CPPFLAGS +=  -Irtos/rt_thread/CMSIS/RTOS2/RT_Thread/board/   \
    				-Irtos/rt_thread/CMSIS/RTOS2/RT_Thread/src/		\
					-Irtos/rt_thread/CMSIS/CMSIS_5/CMSIS/Core/Include/ \
					-Irtos/rt_thread/CMSIS/CMSIS_5/CMSIS/RTOS2/Include/ \
					-Irtos/rt_thread/CMSIS/CMSIS_5/CMSIS/RTOS2/Template/ \
					-Irtos/rt_thread/include/ \
					-Irtos/rt_thread/

KBUILD_CPPFLAGS += -D__NO_STARTFILES__
LIB_LDFLAGS += -nostartfiles
ifeq ($(CPU),a7)
KBUILD_CPPFLAGS += -Irtos/rt_thread/libcpu/arm/cortex-a/
KBUILD_CPPFLAGS += -Wno-stringop-truncation -Wno-stringop-overflow
else
KBUILD_CPPFLAGS += -Irtos/rt_thread/libcpu/arm/cortex-m33/
endif
cflags-y += -Wno-error=implicit-function-declaration -Wno-error=implicit-function-declaration
else ifeq ($(KERNEL),RHINO)
KBUILD_CPPFLAGS += \
    -Irtos/rhino \
    -Irtos/rhino/include \
    -Irtos/rhino/$(RHINO_VER)/include \
    -Irtos/rhino/$(RHINO_VER)/components \
    -Irtos/rhino/cmsis
ifneq ($(CPU),a7)
KBUILD_CPPFLAGS += \
    -Irtos/rhino/arch/arm/armv7m/include
else
KBUILD_CPPFLAGS += \
    -Irtos/rhino/arch/arm/armv7a/include \
    -Irtos/rhino/smp
endif
else ifeq ($(KERNEL),FREERTOS)
KBUILD_CPPFLAGS += \
    -Iinclude/rtos/freertos/

ifeq ($(OS_HAVE_POSIX),1)
KBUILD_CPPFLAGS += -Irtos/freertos/POSIX/include/
KBUILD_CPPFLAGS += -DOS_HAVE_POSIX
endif

ifeq ($(CPU),m33)
KBUILD_CPPFLAGS += -Iinclude/rtos/freertos/ARM_CM33/
else ifeq ($(CPU),m55)
KBUILD_CPPFLAGS += -Iinclude/rtos/freertos/ARM_CM55/
else
KBUILD_CPPFLAGS += -Iinclude/rtos/freertos/ARM_CM4F/
endif

else ifneq (, $(filter $(KERNEL),LITEOS_M LITEOS_A))
KBUILD_CPPFLAGS += -DCMSIS_OS_VER=2
RTOS_NAME := $(shell echo $(KERNEL) | tr A-Z a-z)
KBUILD_CPPFLAGS += -Iinclude/rtos/liteos/$(RTOS_NAME)/kal/cmsis
# KBUILD_CPPFLAGS += -Iinclude/rtos/liteos/$(RTOS_NAME)/kal/posix/include
ifeq ($(KERNEL),LITEOS_A)
CPPFLAGS_${LDS_FILE} += -DOS_HEAP_SIZE=$(OS_HEAP_SIZE)
endif #LITEOS
endif #rtx

ifeq ($(TWS),1)
OS_TASKCNT ?= 12
OS_SCHEDULERSTKSIZE ?= 768
OS_IDLESTKSIZE ?= 512
else
OS_TASKCNT ?= 22
OS_SCHEDULERSTKSIZE ?= 512
OS_IDLESTKSIZE ?= 256
endif
OS_CLOCK_NOMINAL ?= 16000
ifeq ($(or $(A2DP_DECODER_CROSS_CORE_USE_M55) $(GAF_CODEC_CROSS_CORE) $(A2DP_ENCODER_CROSS_CORE_USE_M55)),1)
OS_FIFOSZ ?= 36
else
OS_FIFOSZ ?= 24
endif

export OS_TASKCNT
export OS_SCHEDULERSTKSIZE
export OS_IDLESTKSIZE
export OS_CLOCK_NOMINAL
export OS_FIFOSZ
export OS_TIMER_NUM
export OS_DYNAMIC_MEM_SIZE

ifeq ($(OS_THREAD_TIMING_STATISTICS_ENABLE),1)
export OS_THREAD_TIMING_STATISTICS_ENABLE
KBUILD_CPPFLAGS += -DOS_THREAD_TIMING_STATISTICS_ENABLE
KBUILD_CPPFLAGS += -DOS_THREAD_TIMING_STATISTICS_PEROID_MS=6000
endif

# shall set WATCHER_DOG ?= 0 when enable this feature
ifeq ($(SPECIFIC_FREQ_POWER_CONSUMPTION_MEASUREMENT_ENABLE),1)
export SPECIFIC_FREQ_POWER_CONSUMPTION_MEASUREMENT_ENABLE
KBUILD_CPPFLAGS += -DSPECIFIC_FREQ_POWER_CONSUMPTION_MEASUREMENT_ENABLE
IGNORE_POWER_ON_KEY_DURING_BOOT_UP ?= 1
endif

ifneq ($(OS_TIMER_NUM), )
KBUILD_CPPFLAGS += -DOS_TIMER_NUM=$(OS_TIMER_NUM)
endif

ifneq ($(OS_DYNAMIC_MEM_SIZE), )
KBUILD_CPPFLAGS += -DOS_DYNAMIC_MEM_SIZE=$(OS_DYNAMIC_MEM_SIZE)
endif

endif # RTOS

export EVR_TRACING ?= 0
ifeq ($(EVR_TRACING), 1)
KBUILD_CPPFLAGS += \
	-Iutils/sysview/SEGGER/ \
	-Iutils/sysview/Config

ifeq ($(KERNEL), LITEOS_M)
KBUILD_CPPFLAGS += -DLOSCFG_DEBUG_HOOK=1
endif

ifeq ($(KERNEL), FREERTOS)
KBUILD_CPPFLAGS += \
	-Iutils/sysview/Sample/FreeRTOSV10/
endif

KBUILD_CPPFLAGS += -DEVR_TRACING

core-y += utils/sysview/

export EVR_TRACING_A2DP ?= 0
ifeq ($(EVR_TRACING_A2DP), 1)
KBUILD_CPPFLAGS += -DEVR_TRACING_A2DP
endif
endif

# -------------------------------------------
# DEBUG functions
# -------------------------------------------

export DEBUG

ifeq ($(CHIP),best1400)
OPT_LEVEL ?= s
endif

ifneq ($(OPT_LEVEL),)
KBUILD_CFLAGS	+= -O$(OPT_LEVEL)
else
KBUILD_CFLAGS	+= -O2
endif

ifneq ($(filter 1,$(NOSTD) $(SIMU)),)
STACK_PROTECTOR := 0
endif

ifeq ($(DEBUG),1)

KBUILD_CPPFLAGS	+= -DDEBUG

STACK_PROTECTOR ?= 1
ifeq ($(STACK_PROTECTOR),1)
KBUILD_CFLAGS  	+= -fstack-protector-strong
endif

else # !DEBUG

KBUILD_CPPFLAGS	+= -DNDEBUG

REL_TRACE_ENABLE ?= 1
ifeq ($(REL_TRACE_ENABLE),1)
KBUILD_CPPFLAGS	+= -DREL_TRACE_ENABLE
endif

endif # !DEBUG

ifeq ($(NO_CHK_TRC_FMT),1)
KBUILD_CPPFLAGS	+= -DNO_CHK_TRC_FMT
else
# Typedef int32_t to int, and typedef uint32_t to unsigned int
KBUILD_CPPFLAGS	+= -U__INT32_TYPE__ -D__INT32_TYPE__=int -U__UINT32_TYPE__
endif

ifeq ($(MERGE_CONST),1)
ifeq ($(TOOLCHAIN),armclang)
$(error MERGE_CONST is not supported in $(TOOLCHAIN))
else
KBUILD_CPPFLAGS += -fmerge-constants -fmerge-all-constants
endif
endif

ifeq ($(CORE_DUMP),1)
export CORE_DUMP
core-y += utils/crash_catcher/ utils/xyzmodem/
endif

# -------------------------------------------
# SIMU functions
# -------------------------------------------

export SIMU

ifeq ($(SIMU),1)

KBUILD_CPPFLAGS += -DSIMU

ifeq ($(ROM_SRAM_TEXT_SIMU),1)
KBUILD_CPPFLAGS += -DROM_SRAM_TEXT_SIMU
endif

endif

# -------------------------------------------
# FPGA functions
# -------------------------------------------

export FPGA

ifeq ($(FPGA),1)

KBUILD_CPPFLAGS += -DFPGA

endif

# -------------------------------------------
# ROM_BUILD functions
# -------------------------------------------

export ROM_BUILD

ifeq ($(ROM_BUILD),1)

KBUILD_CPPFLAGS += -DROM_BUILD

ifeq ($(BOOT_CONN_MODE_SUPPORT),1)
KBUILD_CPPFLAGS += -DBOOT_CONN_MODE_SUPPORT
export USB_HIGH_SPEED ?= 1
endif

endif

# Limit the length of REVISION_INFO if ROM_BUILD or using rom.lds
ifneq ($(filter 1,$(ROM_BUILD))$(filter rom.lds,$(LDS_FILE)),)
ifeq ($(CHIP),best1000)
REVISION_INFO := x
else
REVISION_INFO := $(GIT_REVISION)
endif
endif

# -------------------------------------------
# PROGRAMMER functions
# -------------------------------------------

export PROGRAMMER

ifeq ($(PROGRAMMER),1)

KBUILD_CPPFLAGS += -DPROGRAMMER

ifeq ($(NO_SIMPLE_TASK_SWITCH),1)
KBUILD_CPPFLAGS += -DNO_SIMPLE_TASK_SWITCH
endif

ifeq ($(PROGRAMMER_LOAD_RAM),1)
KBUILD_CPPFLAGS += -DPROGRAMMER_LOAD_RAM
endif

ifeq ($(PROGRAMMER_INFLASH),1)
KBUILD_CPPFLAGS += -DPROGRAMMER_INFLASH
endif

endif

# -------------------------------------------
# ROM_UTILS functions
# -------------------------------------------

export ROM_UTILS_ON ?= 0
ifeq ($(ROM_UTILS_ON),1)
KBUILD_CPPFLAGS += -DROM_UTILS_ON
core-y += utils/rom_utils/
endif

# -------------------------------------------
# NANDFLASH_BUILD functions
# -------------------------------------------

export NANDFLASH_BUILD

ifeq ($(NANDFLASH_BUILD),1)

KBUILD_CPPFLAGS += -DNANDFLASH_BUILD

endif


export LC3_IN_ROM_V2 ?= 0
ifeq ($(LC3_IN_ROM_V2),1)
KBUILD_CPPFLAGS += -DLC3_IN_ROM_V2
endif


# -------------------------------------------
# Predefined common features
# -------------------------------------------

ifeq ($(OSC_26M_X4_AUD2BB),1)
export OSC_26M_X4_AUD2BB
export ANA_26M_X4_ENABLE ?= 1
export FLASH_LOW_SPEED ?= 0
endif

ifeq ($(USB_AUDIO_APP),1)
export CODEC_HIGH_QUALITY ?= 1
endif

ifeq ($(BT_ANC),1)
export ANC_APP := 1
endif
ifeq ($(ANC_APP),1)
export CODEC_HIGH_QUALITY ?= 1
KBUILD_CPPFLAGS += -DANC_APP
endif

ifeq ($(CHIP),best1000)
export AUDIO_OUTPUT_DIFF ?= 1
AUDIO_OUTPUT_DC_CALIB ?= $(AUDIO_OUTPUT_DIFF)
export AUDIO_OUTPUT_SMALL_GAIN_ATTN ?= 1
export AUDIO_OUTPUT_SW_GAIN ?= 1
export ANC_L_R_MISALIGN_WORKAROUND ?= 1
else ifeq ($(CHIP),best2000)
ifeq ($(CODEC_HIGH_QUALITY),1)
export VCODEC_VOLT ?= 2.5V
else
export VCODEC_VOLT ?= 1.6V
endif
ifeq ($(VCODEC_VOLT),2.5V)
AUDIO_OUTPUT_DC_CALIB ?= 0
AUDIO_OUTPUT_DC_CALIB_ANA ?= 1
else
AUDIO_OUTPUT_DC_CALIB ?= 1
AUDIO_OUTPUT_DC_CALIB_ANA ?= 0
endif
ifneq ($(AUDIO_OUTPUT_DIFF),1)
# Class-G module still needs improving
#DAC_CLASSG_ENABLE ?= 1
endif
else ifeq ($(CHIP),best2001)
export VCODEC_VOLT ?= 1.8V
AUDIO_OUTPUT_DC_CALIB ?= 0
AUDIO_OUTPUT_DC_CALIB_ANA ?= 1
else ifneq ($(filter best3001 best3003 best3005,$(CHIP)),)
export VCODEC_VOLT ?= 2.5V
AUDIO_OUTPUT_DC_CALIB ?= 1
AUDIO_OUTPUT_DC_CALIB_ANA ?= 0
else
AUDIO_OUTPUT_DC_CALIB ?= 0
AUDIO_OUTPUT_DC_CALIB_ANA ?= 1
endif

ifeq ($(AUDIO_OUTPUT_DC_CALIB)-$(AUDIO_OUTPUT_DC_CALIB_ANA),1-1)
$(error AUDIO_OUTPUT_DC_CALIB and AUDIO_OUTPUT_DC_CALIB_ANA cannot be enabled at the same time)
endif
export AUDIO_OUTPUT_DC_CALIB
export AUDIO_OUTPUT_DC_CALIB_ANA

ifeq ($(PLAYBACK_USE_I2S),1)
export PLAYBACK_USE_I2S
KBUILD_CPPFLAGS += -DPLAYBACK_USE_I2S
export AF_DEVICE_I2S := 1
ifeq ($(CHIP_HAS_I2S_TDM_TRIGGER),1)
KBUILD_CPPFLAGS += -DHW_I2S_TDM_TRIGGER
endif
endif

export AF_DELAY_HANDLE_DMA_IRQ_SUPPORT ?= 0
ifeq ($(AF_DELAY_HANDLE_DMA_IRQ_SUPPORT),1)
KBUILD_CPPFLAGS += -DAF_DELAY_HANDLE_DMA_IRQ_SUPPORT
endif


ifneq ($(I2S_PLAYBACK_USE_ADCX),)
export AF_DEVICE_I2S ?= 1
export CODEC_ADC1_DSF := 1

ifeq ($(I2S_PLAYBACK_USE_ADCX),ADC2)
export CODEC_ADC2_DSF := 1
export AUDIO_OUTPUT_DAC2 ?= 1
KBUILD_CPPFLAGS += -DI2S_PLAYBACK_USE_ADCX=2
else ifeq ($(I2S_PLAYBACK_USE_ADCX), ADC3)
export CODEC_ADC3_DSF := 1
export AUDIO_OUTPUT_DAC3 ?= 1
KBUILD_CPPFLAGS += -DI2S_PLAYBACK_USE_ADCX=3
else
$(error Unsupported value for I2S_PLAYBACK_USE_ADCX: $(I2S_PLAYBACK_USE_ADCX))
endif
endif

ifeq ($(CHIP),best1400)
export AUDIO_RESAMPLE ?= 1
export PMU_IRQ_UNIFIED ?= 1
else ifeq ($(CHIP),best2001)
export AUDIO_RESAMPLE ?= 1
else ifeq ($(CHIP),best2003)
export AUDIO_RESAMPLE := 1
else
export AUDIO_RESAMPLE ?= 0
endif

ifeq ($(AUDIO_RESAMPLE),1)
ifeq ($(CHIP),best1000)
export SW_PLAYBACK_RESAMPLE ?= 1
export SW_CAPTURE_RESAMPLE ?= 1
export NO_SCO_RESAMPLE ?= 1
endif # CHIP is best1000
ifeq ($(CHIP),best2000)
export SW_CAPTURE_RESAMPLE ?= 1
export SW_SCO_RESAMPLE ?= 1
export NO_SCO_RESAMPLE ?= 0
endif # CHIP is best2000
ifeq ($(BT_ANC),1)
ifeq ($(NO_SCO_RESAMPLE),1)
$(error BT_ANC and NO_SCO_RESAMPLE cannot be enabled at the same time)
endif
endif # BT_ANC
endif # AUDIO_RESAMPLE

ifeq ($(SW_IIR_EQ_PROCESS),1)
export SW_IIR_EQ_PROCESS
export A2DP_EQ_24BIT = 1
endif

ifeq ($(HW_DC_FILTER_WITH_IIR),1)
export HW_DC_FILTER_WITH_IIR
KBUILD_CPPFLAGS += -DHW_DC_FILTER_WITH_IIR
export HW_FILTER_CODEC_IIR ?= 1
endif

ifeq ($(USB_AUDIO_APP),1)
export ANDROID_ACCESSORY_SPEC ?= 1
export FIXED_CODEC_ADC_VOL ?= 0

ifneq ($(BTUSB_AUDIO_MODE),1)
NO_PWRKEY ?= 1
NO_GROUPKEY ?= 1
endif
endif

ifneq ($(CHIP),best1000)
ifneq ($(CHIP)-$(TWS),best2000-1)
# For bt
export A2DP_EQ_24BIT ?= 1
# For usb audio
ifeq ($(APP_USB_A2DP_SOURCE),1)
export AUDIO_PLAYBACK_24BIT ?= 0
else
export AUDIO_PLAYBACK_24BIT ?= 1
endif
endif
endif

ifeq ($(PLAYBACK_FORCE_48K),1)
export PLAYBACK_FORCE_48K
endif

ifeq ($(ANC_ASSIST_ENABLED),1)
core-y += utils/simo_fifo/
KBUILD_CPPFLAGS += -DANC_ASSIST_ENABLED
# KBUILD_CPPFLAGS += -DANC_ASSIST_PLAYBACK
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT

export SPEECH_TX_24BIT := 1

ifeq ($(VOICE_ASSIST_USE_ADCX),1)
export ANC_ASSIST_LE_AUDIO_SUPPORT ?= 1
else
export ANC_ASSIST_LE_AUDIO_SUPPORT ?= 0
endif

ifeq ($(ANC_ASSIST_LE_AUDIO_SUPPORT),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_LE_AUDIO_SUPPORT
endif

ifeq ($(VOICE_ASSIST_VPU_VAD_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_VPU_VAD_ENABLED
endif

ifeq ($(VOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED
export NN_VAD := 1
endif

ifneq ($(VOICE_ASSIST_ASC_DSP),)
export VOICE_ASSIST_ASC_ENABLED := 1
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := BTH
ifeq ($(VOICE_ASSIST_ASC_DSP),HIFI)
export APP_MCPP_BTH_HIFI := 1
else ifeq ($(VOICE_ASSIST_ASC_DSP),M55)
export APP_MCPP_BTH_M55 := 1
else ifeq ($(VOICE_ASSIST_ASC_DSP),SENS)
export APP_MCPP_BTH_SENS := 1
else ifeq ($(VOICE_ASSIST_ASC_DSP),CP_SUBSYS)
export APP_MCPP_BTH_CP_SUBSYS := 1
else ifeq ($(VOICE_ASSIST_ASC_DSP),CP_SUBSYS1)
export APP_MCPP_BTH_CP_SUBSYS1 := 1
else
$(error VOICE_ASSIST_ASC_DSP is invalid, expected HIFI, M55, SENS or CP_SUBSYS)
endif
else # ifneq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := M55
ifeq ($(VOICE_ASSIST_ASC_DSP),HIFI)
export APP_MCPP_M55_HIFI := 1
else ifeq ($(VOICE_ASSIST_ASC_DSP),CP_SUBSYS)
export APP_MCPP_M55_CP_SUBSYS := 1
else ifeq ($(VOICE_ASSIST_ASC_DSP),CP_SUBSYS1)
export APP_MCPP_M55_CP_SUBSYS1 := 1
else
$(error VOICE_ASSIST_ASC_DSP is invalid, expected HIFI or CP_SUBSYS)
endif
endif
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_DSP
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_DSP_$(VOICE_ASSIST_ASC_DSP)
endif

ifeq ($(VOICE_ASSIST_ASC_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_ENABLED
export NN_ASC := 1
endif

ifeq ($(VOICE_ASSIST_VPU_WSD_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_VPU_WSD_ENABLED
export NN_VAD4 := 1
endif

ifeq ($(ANC_ASSIST_VPU),TDM)
export VOICE_ASSIST_SYNC_MIC_AND_VPU ?= 1
ifeq ($(VOICE_ASSIST_SYNC_MIC_AND_VPU),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_SYNC_MIC_AND_VPU
export CODEC_SW_SYNC := 1
export I2S_SW_SYNC := 1
endif
endif

ifeq ($(ANC_ASSIST_ALGO_ON_DSP),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_ALGO_ON_DSP
endif
ifeq ($(CHIP),best2300p)
export ANC_ASSIST_USE_INT_CODEC := 1
export PLAYBACK_FORCE_48K := 1
export SPEECH_RX_24BIT := 1
export AF_STREAM_ID_0_PLAYBACK_FADEOUT := 1
endif

ifeq ($(CHIP),best1305)
KBUILD_CPPFLAGS += -DASSIST_LOW_RAM_MOD
endif
endif #ANC_ASSIST_ENABLED

ifeq ($(NN_VAD4),1)
export NN_LIB := 1
export BECO ?= 1
KBUILD_CPPFLAGS += -DNN_VAD4
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifeq ($(NN_ASC),1)
ifneq ($(filter best1607 best1702,$(CHIP)),)
export BECO := 1
export NN_LIB ?= 1
export DSP_LIB ?= 1
export CMSIS_M55_LIB ?= 0
export CMSIS_NN_M55_LIB ?= 0
KBUILD_CPPFLAGS += -DASC_USE_BECO_NN
else
export BECO := 0
export NN_LIB ?= 1
export DSP_LIB ?= 1
export CMSIS_M55_LIB ?= 0
export CMSIS_NN_M55_LIB ?= 0
endif
KBUILD_CPPFLAGS += -DNN_ASC
endif

ifeq ($(AUDIO_ANC_FB_ADJ_MC),1)
KBUILD_CPPFLAGS += -DAUDIO_ANC_FB_ADJ_MC
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifeq ($(AUDIO_ADJ_EQ),1)
export AUDIO_OUTPUT_SW_GAIN := 1
KBUILD_CPPFLAGS += -DAUDIO_ADJ_EQ
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
KBUILD_CPPFLAGS += -DARM_TABLE_TWIDDLECOEF_F32_32
KBUILD_CPPFLAGS += -DARM_TABLE_TWIDDLECOEF_RFFT_F32_64
KBUILD_CPPFLAGS += -DARM_TABLE_BITREVIDX_FLT_32
endif

ifeq ($(AUDIO_BASS_ENHANCER),1)
export AUDIO_BASS_ENHANCER
export AUDIO_LIMITER := 1
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
KBUILD_CPPFLAGS += -DAUDIO_BASS_ENHANCER
endif

ifeq ($(VOICE_ASSIST_STERO_WSD_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_STERO_WSD_ENABLED
endif

ifeq ($(AUDIO_DYNAMIC_BOOST),1)
export AUDIO_DYNAMIC_BOOST
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
KBUILD_CPPFLAGS += -DAUDIO_DYNAMIC_BOOST
endif

ifeq ($(AUDIO_DYNAMIC_EQ),1)
export AUDIO_DYNAMIC_EQ
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
KBUILD_CPPFLAGS += -DAUDIO_DYNAMIC_EQ
endif

ifeq ($(AUDIO_ADJ_EQ_REV),1)
# export AUDIO_LIMITER := 1
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
export A2DP_EQ_24BIT := 1
KBUILD_CPPFLAGS += -DAUDIO_ADJ_EQ_REV

endif

export ULTRA_LOW_POWER ?= 0
ifeq ($(ULTRA_LOW_POWER),1)
export FLASH_LOW_SPEED ?= 1
export PSRAM_LOW_SPEED ?= 1
endif

ifeq ($(CHIP),best2000)
ifeq ($(USB_HIGH_SPEED),1)
export AUDIO_USE_BBPLL ?= 1
endif
ifeq ($(AUDIO_USE_BBPLL),1)
ifeq ($(MCU_HIGH_PERFORMANCE_MODE),1)
$(error MCU_HIGH_PERFORMANCE_MODE conflicts with AUDIO_USE_BBPLL)
endif
else # !AUDIO_USE_BBPLL
ifeq ($(USB_HIGH_SPEED),1)
$(error AUDIO_USE_BBPLL must be used with USB_HIGH_SPEED)
endif
endif # !AUDIO_USE_BBPLL
endif # best2000

ifeq ($(FAST_TIMER_COMPENSATE),1)
export CALIB_SLOW_TIMER := 1
export TIMER_USE_FPU := 1
endif

### voice compression feature switch
export VOC_ENCODE_ENABLE ?= 0

ifeq ($(MAGIC_NUM),1)
KBUILD_CPPFLAGS += -DMAGIC_NUM_AUTO
endif

ifeq ($(IS_USE_DEFAULT_XTAL_FCAP),1)
export IS_USE_DEFAULT_XTAL_FCAP
KBUILD_CPPFLAGS += -DIS_USE_DEFAULT_XTAL_FCAP
export DEFAULT_XTAL_FCAP ?= 0x128F
KBUILD_CPPFLAGS += -DDEFAULT_XTAL_FCAP=$(DEFAULT_XTAL_FCAP)
endif

ifeq ($(HOST_SIMU),1)
export HOST_SIMU
KBUILD_CPPFLAGS += -DHOST_SIMU
endif

ifneq ($(filter apps/ tests/speech_test/ tests/ota_boot/, $(core-y)),)
export BTHOST_CONFIG ?= 1
FULL_APP_PROJECT ?= 1
endif

include config/bt_common/bthost_config.mk

export AUDIO_ALGORITHMS_INCLUDES = \
    -Imultimedia/algorithms/inc/algorithm/fft/include \
    -Imultimedia/algorithms/inc/audio/process/bass_enhancer/include \
    -Imultimedia/algorithms/inc/audio/process/eq/include \
    -Imultimedia/algorithms/inc/audio/process/drc/include \
    -Imultimedia/algorithms/inc/audio/process/iir/include \
    -Imultimedia/algorithms/inc/audio/process/adj_mc/inc \
    -Imultimedia/algorithms/inc/audio/process/resample/include \
    -Imultimedia/algorithms/inc/audio/process/integer_resampling/include \
    -Imultimedia/algorithms/inc/audio/process/limiter/include \
    -Imultimedia/algorithms/inc/audio/process/audio_down_mixer \
    -Imultimedia/algorithms/inc/audio/process/sbcplc/include \
    -Imultimedia/algorithms/inc/audio/process/reverberator/include \
    -Imultimedia/algorithms/inc/audio/process/adp/include \
    -Imultimedia/algorithms/inc/audio/process/reverb/include \
    -Imultimedia/algorithms/inc/audio/process/floatlimiter/include \
    -Imultimedia/algorithms/inc/audio/process/dynamic_eq/include \
    -Imultimedia/algorithms/inc/audio/process/dynamic_boost/include \
	-Imultimedia/algorithms/inc/audio/process/dynamic_eq/include \
    -Imultimedia/algorithms/inc/audio/process/common/include \
    -Imultimedia/algorithms/inc/audio/process/resample/coef/include \
    -Imultimedia/algorithms/inc/audio/process/bes_fir_filter/inc \
    -Imultimedia/algorithms/inc/audio/process/audio_down_mixer \
    -Imultimedia/algorithms/inc/audio/process/fir2iir/include \
    -Imultimedia/algorithms/inc/audio/process/adaptive_volume/inc \
    -Imultimedia/algorithms/inc/audio/process/virtual_surround_process/include \
    -Imultimedia/algorithms/inc/fm/inc \
    -Imultimedia/algorithms/inc/audio/process/audio_ramp \
    -Imultimedia/algorithms/inc/audio/process/xover/include \
    -Imultimedia/algorithms/inc/speech/inc

export CODEC_DSP_INCLUDES = \
    -Iplatform/drivers/codec_dsp \
    -Imultimedia/algorithms/inc/audio/process/iir/include

export SMF_PATH ?= multimedia/smf
export SMF_DEFINES :=
SMF_DEFINES += -I$(SMF_PATH)/inc
SMF_DEFINES += -I$(SMF_PATH)/inc/common
SMF_DEFINES += -I$(SMF_PATH)/inc/elements
SMF_DEFINES += -I$(SMF_PATH)/inc/algo
SMF_DEFINES += -I$(SMF_PATH)/inc/apps
SMF_DEFINES += -I$(SMF_PATH)/inc/3th
SMF_DEFINES += -I$(SMF_PATH)/inc/smf

export SMF_ENABLE ?= 0

ifeq ($(FULL_APP_PROJECT),1)

export AF_STREAM_SW_GAIN_ENABLE ?= 1
ifeq ($(AF_STREAM_SW_GAIN_ENABLE),1)
KBUILD_CPPFLAGS += -DAF_STREAM_SW_GAIN_ENABLE
endif

export DRIVER_CODEC_DSP_ENABLE ?= 1
ifeq ($(DRIVER_CODEC_DSP_ENABLE),1)
KBUILD_CPPFLAGS += -DDRIVER_CODEC_DSP_ENABLE
endif

export IS_BES_OTA_USE_CUSTOM_RFCOMM_UUID ?= 1
ifeq ($(IS_BES_OTA_USE_CUSTOM_RFCOMM_UUID),1)
KBUILD_CPPFLAGS += -DIS_BES_OTA_USE_CUSTOM_RFCOMM_UUID
endif

export IS_TOTA_RFCOMM_UUID_CUSTOMIZED ?= 0
ifeq ($(IS_TOTA_RFCOMM_UUID_CUSTOMIZED),1)
KBUILD_CPPFLAGS += -DIS_TOTA_RFCOMM_UUID_CUSTOMIZED
endif

export SBC_FUNC_IN_ROM ?= 0
ifeq ($(SBC_FUNC_IN_ROM),1)
KBUILD_CPPFLAGS += -D__SBC_FUNC_IN_ROM__
ifeq ($(CHIP),best2000)
UNALIGNED_ACCESS ?= 1
KBUILD_CPPFLAGS += -D__SBC_FUNC_IN_ROM_VBEST2000_ONLYSBC__
KBUILD_CPPFLAGS += -D__SBC_FUNC_IN_ROM_VBEST2000__
endif
endif

ifeq ($(HFP_SUPPORT_LC3_SWB),1)
# Fix codec and vqe sample rate
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
export SMF_ENABLE := 1
endif

ifeq ($(SPEECH_BONE_SENSOR),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(SPEECH_TX_NS7),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(SPEECH_TX_NS8),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(SPEECH_TX_1MIC_NS),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(SPEECH_TX_2MIC_NS8),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(SPEECH_TX_3MIC_NS),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(SPEECH_TX_4MIC_NS),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(ANC_ASSIST_ENABLED),1)
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 16000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(VOICE_ASSIST_FIR_LMS_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FIR_LMS_ENABLED
KBUILD_CPPFLAGS += -DAUDIO_ANC_FIR_HW
export ANC_ASSIST_SAMPLE_RATE_MAX := 32000
export SPEECH_CODEC_FIXED_SAMPLE_RATE := 32000
export SPEECH_VQE_FIXED_SAMPLE_RATE := 16000
endif

ifeq ($(AUDIO_ADAPTIVE_IIR_EQ),1)
export AUDIO_ADAPTIVE_IIR_EQ := 1
export HW_DAC_IIR_EQ_PROCESS := 1
endif

ifeq ($(AUDIO_ADAPTIVE_FIR_EQ),1)
export AUDIO_ADAPTIVE_FIR_EQ := 1
export HW_FIR_EQ_PROCESS := 1
endif

ifeq ($(AUDIO_EQ_MC),1)
export AUDIO_EQ_MC
endif

export SPEECH_CODEC_FIXED_SAMPLE_RATE ?= 0
ifneq ($(filter 8000 16000 32000 48000,$(SPEECH_CODEC_FIXED_SAMPLE_RATE)),)
KBUILD_CPPFLAGS += -DSPEECH_CODEC_FIXED_SAMPLE_RATE=$(SPEECH_CODEC_FIXED_SAMPLE_RATE)
#export DSP_LIB ?= 1
endif

export SPEECH_VQE_FIXED_SAMPLE_RATE ?= 0
ifneq ($(filter 8000 16000 32000,$(SPEECH_VQE_FIXED_SAMPLE_RATE)),)
#export DSP_LIB ?= 1
endif

export BLE_AUDIO_SPEECH_ALGORITHM_SUPPORT ?= 1
ifeq ($(BLE_AUDIO_SPEECH_ALGORITHM_SUPPORT),1)
KBUILD_CPPFLAGS += -DBLE_AUDIO_SPEECH_ALGORITHM_SUPPORT
export LEA_CALL_FIX_ADC_SAMPLE_RATE ?= 1
export LEA_CALL_FIX_DAC_SAMPLE_RATE ?= 0
endif

ifeq ($(LEA_CALL_FIX_ADC_SAMPLE_RATE),1)
KBUILD_CPPFLAGS += -DLEA_CALL_FIX_ADC_SAMPLE_RATE
endif

ifeq ($(LEA_CALL_FIX_DAC_SAMPLE_RATE),1)
KBUILD_CPPFLAGS += -DLEA_CALL_FIX_DAC_SAMPLE_RATE
endif

ifeq ($(GAF_ENCODER_CROSS_CORE_USE_M55),1)
export STREAM_PROCESS_ENABLE_USE_CC_CAPTURE ?= 1
endif

ifeq ($(STREAM_PROCESS_ENABLE_USE_CC_CAPTURE),1)
KBUILD_CPPFLAGS += -DSTREAM_PROCESS_ENABLE_USE_CC_CAPTURE
endif

ifeq ($(STREAM_PROCESS_ENABLE_USE_CC_PLAYBACK),1)
KBUILD_CPPFLAGS += -DSTREAM_PROCESS_ENABLE_USE_CC_PLAYBACK
endif

export GAF_CONVERSATIONAL_STREAM_PROCESS_ENABLE ?= 0
ifeq ($(GAF_CONVERSATIONAL_STREAM_PROCESS_ENABLE),1)
KBUILD_CPPFLAGS += -DGAF_CONVERSATIONAL_STREAM_PROCESS_ENABLE
core-y += utils/mfifo/
endif

export FDKAAC_VERSION ?= 2
ifneq ($(FDKAAC_VERSION),)
KBUILD_CPPFLAGS += -DFDKAAC_VERSION=$(FDKAAC_VERSION)
endif

ifeq ($(LC3_CODEC_ON),1)
KBUILD_CPPFLAGS += -DLC3_CODEC_ON
endif

export IS_USE_NEW_LC3_CODEC ?= 1
ifeq ($(IS_USE_NEW_LC3_CODEC),1)
KBUILD_CPPFLAGS += -DIS_USE_NEW_LC3_CODEC
endif

export FAST_RAM_RUN_LC3_CODEC ?= 1
ifeq ($(FAST_RAM_RUN_LC3_CODEC),1)
KBUILD_CPPFLAGS += -DFAST_RAM_RUN_LC3_CODEC
endif

export LEA_LHDC ?= 0
ifeq ($(LEA_LHDC),1)
KBUILD_CPPFLAGS += -DLEA_LHDC
endif

export ADVANCE_FILL_ENABLED ?= 0
ifeq ($(ADVANCE_FILL_ENABLED),1)
KBUILD_CPPFLAGS += -DADVANCE_FILL_ENABLED
endif

export SMF_RPC_M55 ?= 0
ifeq (SMF_RPC_M55, 1)
KBUILD_CPPFLAGS += -DSMF_RPC_M55
KBUILD_CFLAGS  += -DSMF_RPC_M55
endif

ifneq ($(AUDIO_DSP_ACCEL),)
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := BTH
else
export APP_MCPP_CLI := M55
endif

ifeq ($(AUDIO_DSP_ACCEL),$(APP_MCPP_CLI))
export APP_MCPP_SRV := 1
export MCPP_AUDIO_ALGO ?= thirdparty
else
export APP_MCPP_$(APP_MCPP_CLI)_$(AUDIO_DSP_ACCEL) := 1
endif
KBUILD_CPPFLAGS += -DAUDIO_DSP_ACCEL
KBUILD_CPPFLAGS += -DAUDIO_DSP_ACCEL_$(AUDIO_DSP_ACCEL)
endif # ifneq ($(AUDIO_DSP_ACCEL),)

ifneq ($(SPEECH_ALGO_DSP),)
export SPEECH_ALGO_DSP_CAPTURE ?= $(SPEECH_ALGO_DSP)
export SPEECH_ALGO_DSP_PLAYBACK ?= $(SPEECH_ALGO_DSP)
KBUILD_CPPFLAGS += -DSPEECH_ALGO_DSP
KBUILD_CPPFLAGS += -DSPEECH_ALGO_DSP_$(SPEECH_ALGO_DSP)
export SPEECH_TX_24BIT ?= 1
export SPEECH_RX_24BIT ?= 1
export SPEECH_TX_THIRDPARTY ?= 1
endif

ifneq ($(SPEECH_ALGO_DSP_CAPTURE),)
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := BTH
else
export APP_MCPP_CLI := M55
endif

ifeq ($(SPEECH_ALGO_DSP_CAPTURE),$(APP_MCPP_CLI))
export APP_MCPP_SRV := 1
export MCPP_SPEECH_ALGO ?= thirdparty
else
export APP_MCPP_$(APP_MCPP_CLI)_$(SPEECH_ALGO_DSP_CAPTURE) := 1
endif

KBUILD_CPPFLAGS += -DSPEECH_ALGO_DSP_CAPTURE
KBUILD_CPPFLAGS += -DSPEECH_ALGO_DSP_CAPTURE_$(SPEECH_ALGO_DSP_CAPTURE)
endif # ifneq ($(SPEECH_ALGO_DSP_CAPTURE),)

ifneq ($(SPEECH_ALGO_DSP_PLAYBACK),)
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := BTH
else
export APP_MCPP_CLI := M55
endif

ifeq ($(SPEECH_ALGO_DSP_PLAYBACK),$(APP_MCPP_CLI))
export APP_MCPP_SRV := 1
export MCPP_SPEECH_ALGO ?= thirdparty
else
export APP_MCPP_$(APP_MCPP_CLI)_$(SPEECH_ALGO_DSP_PLAYBACK) := 1
endif

KBUILD_CPPFLAGS += -DSPEECH_ALGO_DSP_PLAYBACK
KBUILD_CPPFLAGS += -DSPEECH_ALGO_DSP_PLAYBACK_$(SPEECH_ALGO_DSP_PLAYBACK)
endif # ifneq ($(SPEECH_ALGO_DSP_PLAYBACK),)

ifneq ($(FIR_ADAPT_ANC_DSP),)
export VOICE_ASSIST_FIR_LMS_ENABLED := 1
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := BTH
ifeq ($(FIR_ADAPT_ANC_DSP),HIFI)
export APP_MCPP_BTH_HIFI := 1
else ifeq ($(FIR_ADAPT_ANC_DSP),M55)
export APP_MCPP_BTH_M55 := 1
else ifeq ($(FIR_ADAPT_ANC_DSP),SENS)
export APP_MCPP_BTH_SENS := 1
else ifeq ($(FIR_ADAPT_ANC_DSP),CP_SUBSYS)
export APP_MCPP_BTH_CP_SUBSYS := 1
else
$(error FIR_ADAPT_ANC_DSP is invalid, expected HIFI, M55, SENS or CP_SUBSYS)
endif
else # ifneq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_CLI := M55
ifeq ($(FIR_ADAPT_ANC_DSP),HIFI)
export APP_MCPP_M55_HIFI := 1
else ifeq ($(FIR_ADAPT_ANC_DSP),CP_SUBSYS)
export APP_MCPP_M55_CP_SUBSYS := 1
else ifeq ($(FIR_ADAPT_ANC_DSP),CP_SUBSYS1)
export APP_MCPP_M55_CP_SUBSYS1 := 1
else
$(error FIR_ADAPT_ANC_DSP is invalid, expected HIFI or CP_SUBSYS)
endif
endif
KBUILD_CPPFLAGS += -DFIR_ADAPT_ANC_DSP
KBUILD_CPPFLAGS += -DFIR_ADAPT_ANC_DSP_$(FIR_ADAPT_ANC_DSP)
endif

ifeq ($(APP_MCPP_CLI),M55)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_M55
else ifeq ($(APP_MCPP_CLI),SENS)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_SENS
export BECO ?= 1
else ifeq ($(APP_MCPP_CLI),HIFI)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_HIFI
endif

export AAC_TEXT_PARTIAL_IN_FLASH ?= 0
ifeq ($(AAC_TEXT_PARTIAL_IN_FLASH),1)
KBUILD_CPPFLAGS += -DAAC_TEXT_PARTIAL_IN_FLASH
endif

export IS_BES_BATTERY_MANAGER_ENABLED ?= 1
ifeq ($(IS_BES_BATTERY_MANAGER_ENABLED),1)
KBUILD_CPPFLAGS += -DIS_BES_BATTERY_MANAGER_ENABLED
endif

ifeq ($(LBRT),1)
export LBRT
KBUILD_CPPFLAGS += -DLBRT
endif


ifeq ($(FREEMAN_ENABLED_STERO),1)
export VOICE_ASSIST_STEREO := 1
export FREEMAN_OTA_ENABLE  := 1
KBUILD_CPPFLAGS += -DFREEMAN_ENABLED_STERO
endif

export VOICE_ASSIST_STEREO ?= 0
ifeq ($(VOICE_ASSIST_STEREO),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_STEREO
endif

export AUDIO_MANAGER_TEST_ENABLE ?= 0
ifeq ($(AUDIO_MANAGER_TEST_ENABLE),1)
KBUILD_CPPFLAGS += -DAUDIO_MANAGER_TEST_ENABLE
endif

export AF_STREAM_ID_0_PLAYBACK_FADEOUT ?= 1
ifneq ($(AF_STREAM_ID_0_PLAYBACK_FADEOUT),0)
KBUILD_CPPFLAGS += -DAF_STREAM_ID_0_PLAYBACK_FADEOUT
endif

export FREEMAN_OTA_ENABLE ?= 0
ifeq ($(FREEMAN_OTA_ENABLE),1)
KBUILD_CPPFLAGS += -DFREEMAN_OTA_ENABLED
endif

export IS_ACCELARATED_BOOTUP_FEATURE_ENABLED ?= 1
ifeq ($(IS_ACCELARATED_BOOTUP_FEATURE_ENABLED),1)
KBUILD_CPPFLAGS += -DIS_ACCELARATED_BOOTUP_FEATURE_ENABLED
endif

export IGNORE_POWER_ON_KEY_DURING_BOOT_UP ?= 0
ifeq ($(IGNORE_POWER_ON_KEY_DURING_BOOT_UP),1)
KBUILD_CPPFLAGS += -DIGNORE_POWER_ON_KEY_DURING_BOOT_UP
endif

export WIRELESS_MIC ?= 0
ifeq ($(WIRELESS_MIC),1)
KBUILD_CPPFLAGS += -DWIRELESS_MIC
endif

ifeq ($(ENABLE_EVENT_DETECTION_VPU_AEC),1)
KBUILD_CPPFLAGS += -DENABLE_EVENT_DETECTION_VPU_AEC
endif

ifeq ($(DISABLE_OPTIMAL_TF),1)
KBUILD_CPPFLAGS += -DDISABLE_OPTIMAL_TF
endif

ifeq ($(ENABLE_ADAPTIVE_FF_IIR),1)
KBUILD_CPPFLAGS += -DENABLE_ADAPTIVE_FF_IIR
endif

ifeq ($(ENABLE_SERIES_FIR),1)
KBUILD_CPPFLAGS += -DENABLE_SERIES_FIR
endif

ifeq ($(ENABLE_FIR_HEAP_FROM_AXIRAM),1)
KBUILD_CPPFLAGS += -DENABLE_FIR_HEAP_FROM_AXIRAM
endif

ifeq ($(ENABLE_DUAL_ADAPT_FIR),1)
KBUILD_CPPFLAGS += -DENABLE_DUAL_ADAPT_FIR
endif

ifeq ($(FIR_LMS_ADAPT_HT_ENABLED),1)
KBUILD_CPPFLAGS += -DFIR_LMS_ADAPT_HT_ENABLED
endif

ifeq ($(ENABLE_ADAPT_ANC_TEST_MODE),1)
KBUILD_CPPFLAGS += -DENABLE_ADAPT_ANC_TEST_MODE
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# BT watch related features
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
export BT_WATCH_MASTER ?= 0
export BT_WATCH_SLAVE ?= 0

export EPLAYER_ON ?= 0
export EPLAYER_TEST ?= 0
export ECOMM_ON ?= 0
export EAUDIO_ON ?= 0
export EAUDIO_TEST ?= 0
export BT_WATCH_SERVICE_ON ?= 0
export BT_WATCH_SERVICE_NATIVE ?= 0
export BT_WATCH_SERVICE_DISTRIBUTE ?= 0
export BT_WATCH_SERVICE_DISTRIBUTE_CLIENT ?= 0
export BT_WATCH_SERVICE_DISTRIBUTE_SERVER ?= 0
export BT_WATCH_SERVICE_DISTRIBUTE_TRANSPORT_ECOMM ?= 0
export BT_WATCH_SERVICE_DISTRIBUTE_TRANSPORT_INTERSYS ?= 0
export BT_WATCH_SERVICE_TEST ?= 0

export CODEC_MORE ?= 0
ifeq ($(CODEC_MORE),1)
KBUILD_CPPFLAGS += -DCODEC_MORE
endif

export AUDIO_PCM_PLAYER ?= 0
ifeq ($(AUDIO_PCM_PLAYER),1)
KBUILD_CPPFLAGS += -DAUDIO_PCM_PLAYER
endif

export EPLAYER_INCLUDES ?=
EPLAYER_INCLUDES += \
    -Iservices/eplayer/eplayer \
    -Iservices/eplayer/eplayer/source \
    -Iservices/eplayer/eplayer/sink \
    -Iservices/eplayer/eplayer/decoder \
    -Iservices/eplayer/eplayer/mediainfo \
    -Iservices/eplayer/eplayer/platform/besrtx \
    -Iutils/eindexfifo \
    -Iutils/evf/ \
    -Iutils/evf/impl

export ECOMM_INCLUDES ?=
ECOMM_INCLUDES += \
    -Iservices/ecomm/ecomm \
    -Iservices/ecomm/ecomm/transport \
    -Iservices/ecomm/ecomm/platform \
    -Iservices/ecomm/ecomm/platform/bes_cmsisos \
    -Iservices/ecomm/api \
    -Iservices/ecomm/component \
    -Iutils/eindexfifo \
    -Iutils/evf/ \
    -Iutils/evf/impl \
    -Iutils/crc

export ESHELL_INCLUDES ?=
ESHELL_INCLUDES += \
    -Iutils/eshell \
    -Iapps/app_eshell

export EAUDIO_INCLUDES ?=
EAUDIO_INCLUDES += \
    -Iservices/eaudio/inc \
    -Iservices/eaudio/effect \
    -Iservices/eaudio/device \
    -Iservices/eaudio/policy \
    -Iservices/eaudio/heap \
    -Iservices/eaudio/resample \
    -Iservices/bt_app \
    -Iutils/cqueue \
    -Iutils/heap \
    $(AUDIO_ALGORITHMS_INCLUDES)

export BT_SERVICE_INCLUDES ?=
BT_SERVICE_INCLUDES += \
    -Iservices/bt_watch_service \
    -Iservices/bt_watch_service/inc \
    -Iservices/bt_watch_service/distribute/inc \
    -Iservices/bt_watch_service/distribute/client/inc \
    -Iservices/bt_watch_service/distribute/server/inc \
    -Iservices/bt_watch_service/distribute/transport/ecomm \
    -Iutils/transport_if \

EINDEXFIFO_ON ?= 0
EVF_ON ?= 0

ifeq ($(EPLAYER_ON),1)
EINDEXFIFO_ON := 1
EVF_ON := 1
KBUILD_CPPFLAGS += -D__BESRTX__
endif

ifeq ($(ECOMM_ON),1)
EINDEXFIFO_ON := 1
EVF_ON := 1
endif

ifeq ($(EINDEXFIFO_ON),1)
core-y += utils/eindexfifo/
endif

ifeq ($(EVF_ON),1)
core-y += utils/evf/
endif

export UTILS_INTERSYSHCI_ENABLE ?= 1
ifneq ($(filter 1,$(UTILS_UARTHCI_ENABLE) $(UTILS_INTERSYSHCI_ENABLE) $(UTILS_SDIOHCI_ENABLE)),)
core-y += utils/hci_transport_if/
endif

ifeq ($(EAUDIO_ON),1)
KBUILD_CPPFLAGS += -DEAUDIO_ON
endif

ifeq ($(BT_WATCH_SERVICE_ON),1)
KBUILD_CPPFLAGS += -DBT_WATCH_SERVICE_ON
endif

ifeq ($(BT_WATCH_MASTER),1)
KBUILD_CPPFLAGS += -DBT_WATCH_MASTER
endif

ifeq ($(BT_WATCH_SLAVE),1)
KBUILD_CPPFLAGS += -DBT_WATCH_SLAVE
endif

export SPEECH_LIB ?= 1

# Standalone headset USB HID OTA reuses the existing local Dongle route.
export USB_HID_DIRECT_HEADSET_OTA_ENABLE ?= 0
ifeq ($(USB_HID_DIRECT_HEADSET_OTA_ENABLE),1)
ifeq ($(CFG_APP_OTAC),1)
$(error USB_HID_DIRECT_HEADSET_OTA_ENABLE requires CFG_APP_OTAC=0)
endif
ifneq ($(BES_OTA),1)
$(error USB_HID_DIRECT_HEADSET_OTA_ENABLE requires BES_OTA=1)
endif
ifeq ($(filter 1,$(BTUSB_AUDIO_MODE) $(BT_USB_AUDIO_DUAL_MODE) $(BLE_USB_AUDIO_SUPPORT)),)
$(error USB_HID_DIRECT_HEADSET_OTA_ENABLE requires an existing USB audio device mode)
endif
ifneq ($(filter 1,$(TOTA) $(TOTA_CROSS_CHIP_OTA) $(OTA_OVER_TOTA_ENABLED)),)
$(error Direct headset USB OTA requires TOTA v2 without OTA_OVER_TOTA_ENABLED)
endif
export USB_HID_COMMAND_ENABLE := 1
export TOTA_v2 := 1
export IS_BLE_TOTA_ENABLED ?= 0
endif

# CFG_APP_OTAC uses the existing TOTA v2 wire protocol on USB, but routes
# OP_TOTA_OTA to either local OTA (role 'D') or the OTAC peer (role 'M').
# It does not require OTA_OVER_TOTA_ENABLED on the target earbud.
ifeq ($(CFG_APP_OTAC),1)
ifneq ($(filter 1,$(USB_HID_COMMAND_ENABLE) $(BTUSB_AUDIO_MODE) $(BT_USB_AUDIO_DUAL_MODE) $(BLE_USB_AUDIO_SUPPORT)),)
export USB_HID_COMMAND_ENABLE := 1
export TOTA_v2 := 1
export IS_BLE_TOTA_ENABLED ?= 0
export OTA_OVER_TOTA_ENABLED := 0
endif
endif

# make sure the value of GFPS_ENABLE and GMA_VOICE is confirmed above here
ifneq ($(filter 1,$(GFPS_ENABLE) $(GMA_VOICE) $(TOTA) $(TOTA_v2) $(BLE) $(CTKD_ENABLE)),)
core-y += utils/encrypt/
endif

ifeq ($(CPPOBJ_ENABLE),1)
export CPPOBJ_ENABLE
core-y += utils/cppobject/
KBUILD_CPPFLAGS += -DCPPOBJ_ENABLE
endif

SIGNAL_GENERATOR ?= 1
ifeq ($(SIGNAL_GENERATOR),1)
core-y += utils/signal_generator/
endif

ifeq ($(LOCAL_PCM),1)
core-y += utils/local_pcm/
endif

ifeq ($(TDM_RELAY),1)
export TDM_RELAY
export AF_DEVICE_I2S ?= 1
export AF_DEVICE_TDM ?= 1
export CODEC_SW_SYNC ?= 1

# Sync debug
ifeq ($(TDM_RELAY_SYNC_DBG),1)
export TDM_RELAY_SYNC_DBG
endif

ifeq ($(TDM_RELAY_SYNC_BYPASS_TUNING),1)
export TDM_RELAY_SYNC_BYPASS_TUNING
endif
endif

export FLASH_PROTECTION ?= 1

export APP_TEST_AUDIO ?= 0
ifeq ($(APP_TEST_AUDIO),1)
KBUILD_CPPFLAGS += -DAPP_TEST_AUDIO
endif

ifeq ($(APP_TEST_MODE),1)
export APP_TEST_MODE
KBUILD_CPPFLAGS += -DAPP_TEST_MODE
endif

ifeq ($(APP_SAMPLES),1)
export APP_SAMPLES
KBUILD_CPPFLAGS += -DAPP_SAMPLES
endif

export VOICE_PROMPT ?= 1

export AUDIO_QUEUE_SUPPORT ?= 1

export VOICE_RECOGNITION ?= 0

export FLASH_SUSPEND ?= 1

export ENGINEER_MODE ?= 1
ifeq ($(ENGINEER_MODE),1)
FACTORY_MODE := 1
endif
ifeq ($(FACTORY_MODE),1)
export FACTORY_MODE
KBUILD_CPPFLAGS += -D__FACTORY_MODE_SUPPORT__
endif

ifeq ($(FPGA),1)
RAM_NV_RECORD ?= 1
endif

ifeq ($(RAM_NV_RECORD),1)
KBUILD_CPPFLAGS += -DRAM_NV_RECORD
endif

NEW_NV_RECORD_ENABLED ?= 1
ifeq ($(NEW_NV_RECORD_ENABLED),1)
KBUILD_CPPFLAGS += -DNEW_NV_RECORD_ENABLED
KBUILD_CPPFLAGS += -Iservices/nv_section/userdata_section
endif

ifeq ($(APP_USE_LED_INDICATE_IBRT_STATUS),1)
KBUILD_CPPFLAGS += -D__APP_USE_LED_INDICATE_IBRT_STATUS__
endif

ifeq ($(AMR_WB_CODE_IN_SRAM),1)
LDS_CPPFLAGS += -DAMR_WB_CODE_IN_SRAM
endif

ifeq ($(AMR_NB_CODE_IN_SRAM),1)
LDS_CPPFLAGS += -DAMR_NB_CODE_IN_SRAM
endif

ifeq ($(VOICE_TX_AEC),1)
export VOICE_TX_AEC
KBUILD_CPPFLAGS += -DVOICE_TX_AEC
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifeq ($(VOICE_PROMPT),1)
KBUILD_CPPFLAGS += -DMEDIA_PLAYER_SUPPORT
endif

ifeq ($(VOICE_SERVER),1)
KBUILD_CPPFLAGS += -DVOICE_SERVER
export AUDIO_OUTPUT_DAC3 ?= 1
export VOICE_STREAM_AUDIO_DUMP ?= 0
ifeq ($(VOICE_STREAM_AUDIO_DUMP),1)
KBUILD_CPPFLAGS += -DVOICE_STREAM_AUDIO_DUMP
endif
endif

ifeq ($(DMA_POLLING),1)
KBUILD_CPPFLAGS += -DDMA_POLLING
endif

ifeq ($(MEDIA_STEREO_ENABLE),1)
KBUILD_CPPFLAGS += -DMEDIA_STEREO_ENABLE
endif

export IS_BES_OTA_USE_CUSTOM_RFCOMM_UUID ?= 1
ifeq ($(IS_BES_OTA_USE_CUSTOM_RFCOMM_UUID),1)
KBUILD_CPPFLAGS += -DIS_BES_OTA_USE_CUSTOM_RFCOMM_UUID
endif

export IS_TOTA_RFCOMM_UUID_CUSTOMIZED ?= 0
ifeq ($(IS_TOTA_RFCOMM_UUID_CUSTOMIZED),1)
KBUILD_CPPFLAGS += -DIS_TOTA_RFCOMM_UUID_CUSTOMIZED
endif

ifeq ($(TOTA),1)
KBUILD_CPPFLAGS += -DTOTA
export IS_BLE_TOTA_ENABLED ?= 1
ifeq ($(IS_BLE_TOTA_ENABLED),1)
ifeq ($(BLE),1)
KBUILD_CPPFLAGS += -DBLE_TOTA_ENABLED
endif
endif
KBUILD_CPPFLAGS += -DSHOW_RSSI
KBUILD_CPPFLAGS += -DTEST_OVER_THE_AIR_ENANBLED
export TEST_OVER_THE_AIR ?= 1
endif

ifeq ($(TOTA_v2),1)
KBUILD_CPPFLAGS += -DTOTA_v2
export IS_BLE_TOTA_ENABLED ?= 1
ifeq ($(IS_BLE_TOTA_ENABLED),1)
ifeq ($(BLE),1)
KBUILD_CPPFLAGS += -DBLE_TOTA_ENABLED
endif
endif
KBUILD_CPPFLAGS += -DSHOW_RSSI
KBUILD_CPPFLAGS += -DTEST_OVER_THE_AIR_ENANBLED
export TEST_OVER_THE_AIR_v2 ?= 1
endif

export RESUME_MUSIC_AFTER_CRASH_REBOOT ?= 0
ifeq ($(RESUME_MUSIC_AFTER_CRASH_REBOOT),1)
KBUILD_CPPFLAGS += -DRESUME_MUSIC_AFTER_CRASH_REBOOT
endif

ifeq ($(TEST_OVER_THE_AIR),1)
export TEST_OVER_THE_AIR
KBUILD_CPPFLAGS += -DTEST_OVER_THE_AIR_ENANBLED=1
endif

ifeq ($(TEST_OVER_THE_AIR_v2),1)
export TEST_OVER_THE_AIR_v2
KBUILD_CPPFLAGS += -DTEST_OVER_THE_AIR_ENANBLED=1
endif

export SBC_FUNC_IN_ROM ?= 0
ifeq ($(SBC_FUNC_IN_ROM),1)
KBUILD_CPPFLAGS += -D__SBC_FUNC_IN_ROM__
ifeq ($(CHIP),best2000)
UNALIGNED_ACCESS ?= 1
KBUILD_CPPFLAGS += -D__SBC_FUNC_IN_ROM_VBEST2000_ONLYSBC__
KBUILD_CPPFLAGS += -D__SBC_FUNC_IN_ROM_VBEST2000__
endif
endif

ifeq ($(USE_THIRDPARTY),1)
KBUILD_CPPFLAGS += -D__THIRDPARTY
core-y += thirdparty/
endif

ifeq ($(SENSOR),1)
export SENSOR
KBUILD_CPPFLAGS += -D__SENSOR__
endif

ifeq ($(UART_TOGGLE_MODE),1)
export UART_TOGGLE_MODE
KBUILD_CPPFLAGS += -DUART_TOGGLE_MODE
endif

export APP_KEY_ENABLE ?= 1
ifeq ($(APP_KEY_ENABLE),1)
KBUILD_CPPFLAGS += -DAPP_KEY_ENABLE
endif

export APP_BATTERY_ENABLE ?= 1
ifeq ($(APP_BATTERY_ENABLE),1)
KBUILD_CPPFLAGS += -DAPP_BATTERY_ENABLE
endif

ifeq ($(APP_ANC_TEST),1)
export APP_ANC_TEST
KBUILD_CPPFLAGS += -DAPP_ANC_TEST
endif

export SPEECH_TUNING_CALL_VIA_CMD ?= 0
ifeq ($(SPEECH_TUNING_CALL_VIA_CMD),1)
export AUDIO_DEBUG := 1
KBUILD_CPPFLAGS += -DSPEECH_TUNING_CALL_VIA_CMD
endif

ifeq ($(SPEECH_TUNING),1)
export AUDIO_DEBUG_CMD ?= 1
endif

ifeq ($(AUDIO_DEBUG_VIA_SPP),1)
export AUDIO_DEBUG_VIA_SPP
export AUDIO_DEBUG_VIA_TOTA ?= 1
KBUILD_CPPFLAGS += -DAUDIO_DEBUG_VIA_SPP
KBUILD_CPPFLAGS += -DSPP_DEBUG_TOOL
endif

ifeq ($(AUDIO_DEBUG_VIA_TOTA),1)
export AUDIO_DEBUG_VIA_TOTA
export AUDIO_DEBUG ?= 1
KBUILD_CPPFLAGS += -DAUDIO_DEBUG_VIA_TOTA
endif

ifneq ($(filter BT_HFP_AT BT_SPP TOTA,$(APP_DEBUG_TOOL)),)
export APP_DEBUG_TOOL
endif

ifeq ($(APP_DEBUG_TOOL), TOTA)
KBUILD_CPPFLAGS += -DAPP_DEBUG_TOOL
KBUILD_CPPFLAGS += -DAPP_DEBUG_TOOL_TOTA
APP_TRACE_RX_ENABLE := 1
AUDIO_DEBUG_CMD := 1
endif

# AUDIO_DEBUG
ifeq ($(AUDIO_DEBUG_CMD),1)
export AUDIO_DEBUG_CMD
endif

ifeq ($(AUDIO_DEBUG),1)
export AUDIO_DEBUG
export AUDIO_DEBUG_CMD ?= 1
KBUILD_CPPFLAGS += -DAUDIO_DEBUG

# Kept for backward compatibility with the old SDK;
# Will be deprecated and removed in the future.
export SPEECH_TUNING
endif
# AUDIO_DEBUG END

ifeq ($(MUTE_FRAME_DETECT),1)
KBUILD_CPPFLAGS += -DMUTE_FRAME_DETECT
endif

export SLT_AUTO_TEST :=0
ifeq ($(SLT_AUTO_TEST),1)
KBUILD_CPPFLAGS += -DSLT_AUTO_TEST
KBUILD_CPPFLAGS += -DGPIO_WAKEUP_ENABLE
endif

export BT_WIFI_COEX_P12 ?=0
ifeq ($(DEBUG),1)
ifneq ($(filter 1, $(AUDIO_DEBUG_CMD) $(AUTO_TEST) $(BES_AUTOMATE_TEST), $(SLT_AUTO_TEST)),)
export APP_TRACE_RX_ENABLE := 1
endif
endif
ifeq ($(APP_TRACE_RX_ENABLE),1)
KBUILD_CPPFLAGS += -DAPP_TRACE_RX_ENABLE
endif

# Trace RX buffer size override from the build command line,
# e.g. make ... APP_TRACE_RX_BUF_SIZE=2048; default in app_trace_rx.h
ifneq ($(APP_TRACE_RX_BUF_SIZE),)
KBUILD_CPPFLAGS += -DAPP_TRACE_RX_BUF_SIZE=$(APP_TRACE_RX_BUF_SIZE)
endif

ifeq ($(AUTO_TEST),1)
export AUTO_TEST
KBUILD_CFLAGS += -D_AUTO_TEST_
endif

ifeq ($(BES_AUTOMATE_TEST),1)
export BES_AUTOMATE_TEST
KBUILD_CFLAGS += -DBES_AUTOMATE_TEST
endif

ifeq ($(QUICK_POWER_OFF_ENABLED),1)
KBUILD_CPPFLAGS += -DQUICK_POWER_OFF_ENABLED
endif

ifeq ($(CODEC_ERROR_HANDLING),1)
KBUILD_CPPFLAGS += -DCODEC_ERROR_HANDLING
endif

ifeq ($(IS_CUSTOM_UART_APPLICATION_ENABLED),1)
KBUILD_CPPFLAGS += -DIS_CUSTOM_UART_APPLICATION_ENABLED
endif

ifeq ($(FACTORY_REVERT_INSTRUMENT_ADDR),1)
KBUILD_CPPFLAGS += -DFACTORY_REVERT_INSTRUMENT_ADDR
endif

ifeq ($(TEST_UART_LOOP_BACK),1)
KBUILD_CPPFLAGS += -DTEST_UART_LOOP_BACK
endif

ifeq ($(DISABLE_AUTO_ACCEPT_TWS_CONN),1)
KBUILD_CPPFLAGS += -DDISABLE_AUTO_ACCEPT_TWS_CONN
endif

ifeq ($(SPEECH_BONE_SENSOR),1)
export SPEECH_BONE_SENSOR

ifneq ($(VPU_NAME),)
export VPU_NAME
else
export VPU_NAME ?= LIS25BA
endif

# ADC and I2S use PLL
# export NO_SCO_RESAMPLE := 1
KBUILD_CPPFLAGS += -DSPEECH_BONE_SENSOR

# Configure IIC
KBUILD_CPPFLAGS += -DI2C_TASK_MODE
KBUILD_CPPFLAGS += -DVPU_I2C_ID=0

# Configure I2S/TDM
ifneq ($(filter best2300,$(CHIP)),)
# 2300
export AF_DEVICE_I2S := 1
export SPEECH_BONE_SENSOR_I2S := 1
ifeq ($(VPU_NAME),LIS25BA)
KBUILD_CPPFLAGS += -DI2S_MCLK_FROM_SPDIF
KBUILD_CPPFLAGS += -DI2S_MCLK_PIN
KBUILD_CPPFLAGS += -DI2S_MCLK_IOMUX_INDEX=13
KBUILD_CPPFLAGS += -DCLKOUT_IOMUX_INDEX=13
endif
else
# 2300p/2300a...
export AF_DEVICE_TDM := 1
export SPEECH_BONE_SENSOR_TDM := 1
ifeq ($(VPU_NAME),LIS25BA)
KBUILD_CPPFLAGS += -DI2S_MCLK_FROM_SPDIF
KBUILD_CPPFLAGS += -DI2S_MCLK_PIN
KBUILD_CPPFLAGS += -DI2S_MCLK_IOMUX_INDEX=33
endif
endif

# Sync ADC and I2S
ifeq ($(CHIP_HAS_I2S_TDM_TRIGGER),1)
# Hardware trigger method
KBUILD_CPPFLAGS += -DHW_I2S_TDM_TRIGGER
else
# Software method
export INT_LOCK_EXCEPTION ?= 1
KBUILD_CPPFLAGS += -DAF_ADC_I2S_SYNC
endif
ifeq ($(VPU_STREAM_SYNC_TUNING),1)
KBUILD_CPPFLAGS += -DVPU_STREAM_SYNC_TUNING
endif
export VPU_DEBUG_CODEC_I2S_SYNC ?= 0
endif # SPEECH_BONE_SENSOR

export IS_AUTOPOWEROFF_ENABLED ?= 1
ifeq ($(IS_AUTOPOWEROFF_ENABLED),1)
KBUILD_CFLAGS += -D__BTIF_AUTOPOWEROFF__
endif

export HCI_BRIDGE_MODE ?= 0
ifeq ($(HCI_BRIDGE_MODE),1)  # remote mode: only has BTC
KBUILD_CFLAGS += -D__HCI_BRIDGE_REMOTE_MODE__
endif
ifeq ($(HCI_BRIDGE_MODE),2) # local mode: APP and BTH
KBUILD_CFLAGS += -D__HCI_BRIDGE_LOCAL_MODE__
endif
# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# BISTO feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(BISTO_ENABLE),1)

KBUILD_CFLAGS += -DBISTO_ENABLED

KBUILD_CPPFLAGS += -DCFG_SW_KEY_LPRESS_THRESH_MS=1000

KBUILD_CFLAGS += -DCRC32_OF_IMAGE

ASSERT_SHOW_FILE_FUNC ?= 1

#KBUILD_CPPFLAGS += -DSAVING_AUDIO_DATA_TO_SD_ENABLED=1

KBUILD_CPPFLAGS += -DIS_GSOUND_BUTTION_HANDLER_WORKAROUND_ENABLED

ifeq ($(GSOUND_HOTWORD_ENABLE), 1)
export GSOUND_HOTWORD_ENABLE
KBUILD_CPPFLAGS += -DGSOUND_HOTWORD_ENABLED

ifeq ($(GSOUND_HOTWORD_EXTERNAL), 1)
export GSOUND_HOTWORD_EXTERNAL
KBUILD_CPPFLAGS += -DGSOUND_HOTWORD_EXTERNAL
# MAIN/CP/DSP
# CP: only for CP_IN_SAME_EE
export GSOUND_HOTWORD_ON_CORE ?= DSP
ifeq ($(GSOUND_HOTWORD_ON_CORE), DSP)
KBUILD_CPPFLAGS += -DGSOUND_HOTWORD_ON_DSP
else ifeq ($(GSOUND_HOTWORD_ON_CORE), CP)
KBUILD_CPPFLAGS += -DGSOUND_HOTWORD_ON_CP
else
KBUILD_CPPFLAGS += -DGSOUND_HOTWORD_ON_MAIN
endif

ifeq ($(CHIP_CORE_RUN_HOTWORD_IS_M55), 1)
KBUILD_CPPFLAGS += -DCHIP_CORE_RUN_HOTWORD_IS_M55
endif

export AI_OTA ?= 0
export MODEL_FILE_EMBEDED := 1

ifeq ($(MODEL_FILE_EMBEDED), 1)
KBUILD_CPPFLAGS += -DMODEL_FILE_EMBEDED
LDS_CPPFLAGS += -DMODEL_FILE_EMBEDED
endif

endif
endif

REDUCED_GUESTURE_ENABLE ?= 0

ifeq ($(REDUCED_GUESTURE_ENABLE), 1)
KBUILD_CFLAGS += -DREDUCED_GUESTURE_ENABLED
endif
endif # BISTO_ENABLE

ifeq ($(FINDMY_ENABLE),1)
BT_DIP_SUPPORT := 1
BLE_PRF_TXP := 1
KBUILD_CPPFLAGS += -DFINDMY_ENABLED
FINDMY_INFO_SECTION_SIZE ?= 0x1000
core-y += thirdparty/ios-find-my/
#KBUILD_CFLAGS += -DRTC_ENABLE
endif # FINDMY_ENABLE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# GFPS feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(GFPS_ENABLE),1)
export BLE_SECURITY_ENABLED := 1
export GFPS_ENABLE

KBUILD_CPPFLAGS += -DGFPS_ENABLED

#spot feature
export SPOT_ENABLE := 0
ifeq ($(SPOT_ENABLE),1)
KBUILD_CPPFLAGS += -DSPOT_ENABLED
endif
endif # GFPS

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# GFPS battery report feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
# set GFPS_BATTERY_REPORT_ENABLE=0 to disable GFPS battery reporting
# (battery in adv / battery notification / spot beacon)
export GFPS_BATTERY_REPORT_ENABLE ?= 1
ifeq ($(GFPS_BATTERY_REPORT_ENABLE),1)
KBUILD_CPPFLAGS += -DGFPS_BATTERY_REPORT_ENABLE
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# AMA feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(AMA_VOICE),1)
export AMA_VOICE

KBUILD_CPPFLAGS += -D__AMA_VOICE__
KBUILD_CPPFLAGS += -DAMA_ENCODE_USE_OPUS
endif # AMA_VOICE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# DMA feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(DMA_VOICE),1)
export DMA_VOICE
KBUILD_CPPFLAGS += -D__DMA_VOICE__
KBUILD_CPPFLAGS += -D__BES__
KBUILD_CPPFLAGS += -DNVREC_BAIDU_DATA_SECTION
KBUILD_CPPFLAGS += -DBAIDU_DATA_RAND_LEN=8
KBUILD_CPPFLAGS += -DFM_MIN_FREQ=875
KBUILD_CPPFLAGS += -DFM_MAX_FREQ=1079
KBUILD_CPPFLAGS += -DBAIDU_DATA_DEF_FM_FREQ=893
KBUILD_CPPFLAGS += -DBAIDU_DATA_SN_LEN=16
export SHA256_ROM ?= 1
ifeq ($(LIBC_ROM),1)
$(error LIBC_ROM should be 0 when DMA_VOICE=1)
endif
endif # DMA_VOICE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# GMA feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(GMA_VOICE),1)
export GMA_VOICE
KBUILD_CPPFLAGS += -D__GMA_VOICE__

#KBUILD_CPPFLAGS += -DKEYWORD_WAKEUP_ENABLED=0
#KBUILD_CPPFLAGS += -DPUSH_AND_HOLD_ENABLED=1
#KBUILD_CPPFLAGS += -DAI_32KBPS_VOICE=0

KBUILD_CPPFLAGS += -D__GMA_OTA_TWS__
#KBUILD_CPPFLAGS += -DMCU_HIGH_PERFORMANCE_MODE
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# SMART_VOICE feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(SMART_VOICE),1)
export SMART_VOICE
KBUILD_CPPFLAGS += -D__SMART_VOICE__
ifeq ($(SMART_VOICE_KWS_AQE),1)
export SMART_VOICE_KWS_AQE
export AQE_KWS := 1
AQE_KWS_NAME := ALEXA
KBUILD_CPPFLAGS += -D__SMART_VOICE_KWS_AQE__
endif
#SPEECH_CODEC_CAPTURE_CHANNEL_NUM ?= 2
#KBUILD_CPPFLAGS += -DMCU_HIGH_PERFORMANCE_MODE
#KBUILD_CPPFLAGS += -DSPEECH_CAPTURE_TWO_CHANNEL
endif # SMART_VOICE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# TENCENT_VOICE feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(TENCENT_VOICE),1)
export TENCENT_VOICE
KBUILD_CPPFLAGS += -D__TENCENT_VOICE__
endif # TENCENT_VOICE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# CUSTOMIZE feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(CUSTOMIZE_VOICE),1)
export CUSTOMIZE_VOICE
KBUILD_CPPFLAGS += -D__CUSTOMIZE_VOICE__
#SPEECH_CODEC_CAPTURE_CHANNEL_NUM ?= 2
#KBUILD_CPPFLAGS += -DMCU_HIGH_PERFORMANCE_MODE
#KBUILD_CPPFLAGS += -DSPEECH_CAPTURE_TWO_CHANNEL
endif # CUSTOMIZE_VOICE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# Dual MIC recording feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(DUAL_MIC_RECORDING),1)
export DUAL_MIC_RECORDING
KBUILD_CPPFLAGS += -DDUAL_MIC_RECORDING
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_KISS_FFT

ifeq ($(SINGLE_DEVICE_REC),1)
export SINGLE_DEVICE_REC
KBUILD_CPPFLAGS += -DSINGLE_DEVICE_REC
endif

endif # DUAL_MIC_RECORDING

ifeq ($(BINAURAL_RECORD_PROCESS),1)
export BINAURAL_RECORD_PROCESS
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# Bixby voice feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(BIXBY_VOICE),1)
KBUILD_CPPFLAGS += -D__BIXBY_VOICE__
ifeq ($(SV_ENCODE_USE_SBC),1)
KBUILD_CPPFLAGS += -DSV_ENCODE_USE_SBC
endif
endif # BIXBY_VOICE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# AI_VOICE feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifneq ($(filter 1,$(BISTO_ENABLE) $(AMA_VOICE) $(DMA_VOICE) $(SMART_VOICE) $(TENCENT_VOICE) $(GMA_VOICE) $(CUSTOMIZE_VOICE) $(DUAL_MIC_RECORDING) $(BIXBY_VOICE) $(MMA_VOICE)),)
export AI_VOICE := 1
ifneq ($(filter 1,$(ALEXA_WWE) $(ALEXA_WWE_LITE) $(SMART_VOICE_KWS_AQE) $(BIXBY_VOICE)),)
USE_THIRDPARTY := 1
endif
endif

ifeq ($(AI_VOICE),1)
KBUILD_CPPFLAGS += -D__AI_VOICE__
BT_DIP_SUPPORT := 1

ifeq ($(BLE),1)
KBUILD_CPPFLAGS += -D__AI_VOICE_BLE_ENABLE__
endif

ifeq ($(ALEXA_WWE),1)
KBUILD_CPPFLAGS += -DAPP_THREAD_STACK_SIZE=3072
endif
endif # AI_VOICE

ifeq ($(PSAP_SW_APP),1)
KBUILD_CPPFLAGS += -DPSAP_SW_APP
ifeq ($(CP_AS_SUBSYS),1)
export AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED ?= 0
endif
endif

ifeq ($(VOICE_ASSIST_LL_HOWLING),1)
export VOICE_ASSIST_LL := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL_HOWLING
endif

ifeq ($(VOICE_ASSIST_LL),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL
endif

export AI_VOICE_MAX_TX_CREDIT ?= 3
export AI_VOICE_AI_CMD_TRANSPORT_BUFF_FIFO_SIZE ?= 1024

ifeq ($(THROUGH_PUT),1)
KBUILD_CPPFLAGS += -D__THROUGH_PUT__
AI_VOICE_MAX_TX_CREDIT := 6
AI_VOICE_AI_CMD_TRANSPORT_BUFF_FIFO_SIZE := 2048
endif # THROUGH_PUT

KBUILD_CPPFLAGS += -DMAX_TX_CREDIT=$(AI_VOICE_MAX_TX_CREDIT)
KBUILD_CPPFLAGS += -DAI_CMD_TRANSPORT_BUFF_FIFO_SIZE=$(AI_VOICE_AI_CMD_TRANSPORT_BUFF_FIFO_SIZE)

ifeq ($(USE_KNOWLES),1)
KBUILD_CPPFLAGS += -D__KNOWLES
KBUILD_CPPFLAGS += -DIDLE_ALEXA_KWD
export THIRDPARTY_LIB := knowles_uart
endif

AI_CAPTURE_CHANNEL_NUM ?= 0
ifneq ($(AI_CAPTURE_CHANNEL_NUM),0)
KBUILD_CPPFLAGS += -DAI_CAPTURE_CHANNEL_NUM=$(AI_CAPTURE_CHANNEL_NUM)
endif

AI_CAPTURE_DATA_AEC ?= 0
ifeq ($(AI_CAPTURE_DATA_AEC),1)
KBUILD_CPPFLAGS += -DAI_CAPTURE_DATA_AEC
KBUILD_CPPFLAGS += -DAI_ALGORITHM_ENABLE
KBUILD_CPPFLAGS += -DAEC_STERE_ON
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

export AI_AEC_CP_ACCEL ?= 0
ifeq ($(AI_AEC_CP_ACCEL),1)
KBUILD_CPPFLAGS += -DAI_AEC_CP_ACCEL
endif

export BT_DIP_SUPPORT ?= 0
ifeq ($(BT_DIP_SUPPORT),1)
KBUILD_CPPFLAGS += -DBT_DIP_SUPPORT
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# MULTI_AI feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
# change func
define bool_to_num
$(if $(filter y yes true 1,$(1)),1,0)
endef

# NOTE: value of AI_VOICE and BISTO_ENABLE must already confirmed above here
AI_COUNT := \
$(call bool_to_num,$(BISTO_ENABLE))+\
$(call bool_to_num,$(AMA_VOICE))+\
$(call bool_to_num,$(DMA_VOICE))+\
$(call bool_to_num,$(SMART_VOICE))+\
$(call bool_to_num,$(TENCENT_VOICE))+\
$(call bool_to_num,$(GMA_VOICE))+\
$(call bool_to_num,$(CUSTOMIZE_VOICE))+\
$(call bool_to_num,$(DUAL_MIC_RECORDING))+\
$(call bool_to_num,$(BIXBY_VOICE))

IS_MULTI_AI_ENABLE := $(shell echo $(AI_COUNT) | bc)

ifeq ($(AI_VOICE),1)
export VOC_ENCODE_ENABLE := 1
KBUILD_CPPFLAGS += -DVOC_ENCODE_ENABLE
ifeq ($(shell [ $(IS_MULTI_AI_ENABLE) -gt 1 ] && echo true),true)
# if IS_MULTI_AI_ENABLE > 1  define IS_MULTI_AI_ENABLED
KBUILD_CPPFLAGS += -DIS_MULTI_AI_ENABLED
endif # MULTI_AI
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# VOICE COMPRESSION feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
DUAL_MIC_RECORDING ?= 0
RECORDING_USE_OPUS ?= 0
RECORDING_USE_OPUS_LOWER_BANDWIDTH ?= 0
RECORDING_USE_SCALABLE ?= 0
## determine the value of VOC_ENCODE_ENABLE
ifneq ($(filter 1, $(AMA_VOICE) $(DMA_VOICE) $(GMA_VOICE) $(SMART_VOICE) $(TENCENT_VOICE) $(CUSTOMIZE_VOICE) $(DUAL_MIC_RECORDING) $(BIXBY_VOICE)),)
export VOC_ENCODE_ENABLE := 1
KBUILD_CPPFLAGS += -DVOC_ENCODE_ENABLE
endif

## voice compression use ADPCM
# KBUILD_CPPFLAGS += -DVOC_ENCODE_ADPCM=1

## voice compression use OPUS
### record use OPUS
VOC_RECORD_ENCODE_USE_OPUS ?= 0
ifeq ($(filter 0, $(DUAL_MIC_RECORDING) $(RECORDING_USE_OPUS)),)
VOC_RECORD_ENCODE_USE_OPUS := 1
#### recording use opus config
KBUILD_CPPFLAGS += -DRECORDING_USE_OPUS
#### low bandwidth config
ifeq ($(RECORDING_USE_OPUS_LOWER_BANDWIDTH),1)
KBUILD_CPPFLAGS += -DRECORDING_USE_OPUS_LOW_BANDWIDTH
endif
endif
### AI use OPUS
VOC_AI_ENCODE_USE_OPUS ?= 0
ifneq ($(filter 1, $(AMA_VOICE) $(DMA_VOICE) $(GMA_VOICE) $(SMART_VOICE) $(TENCENT_VOICE) $(CUSTOMIZE_VOICE)),)
VOC_AI_ENCODE_USE_OPUS := 1
endif
### voice compression codec type determine
ifneq ($(filter 1, $(VOC_RECORD_ENCODE_USE_OPUS) $(VOC_AI_ENCODE_USE_OPUS)),)
export VOC_ENCODE_OPUS := 1
KBUILD_CPPFLAGS += -DVOC_ENCODE_OPUS=2
KBUILD_CPPFLAGS += -DOPUS_IN_OVERLAY
endif

## voice compression use SBC
ifeq ($(SV_ENCODE_USE_SBC),1)
export VOC_ENCODE_SBC := 1
KBUILD_CPPFLAGS += -DVOC_ENCODE_SBC=3
endif

## voice compression use SCALABLE
ifeq ($(filter 0, $(DUAL_MIC_RECORDING) $(RECORDING_USE_SCALABLE)),)
export VOC_ENCODE_SCALABLE := 1
KBUILD_CPPFLAGS += -DVOC_ENCODE_SCALABLE=4
KBUILD_CPPFLAGS += -DRECORDING_USE_SCALABLE
endif

export SLAVE_ADV_BLE_ENABLED ?= 0
ifeq ($(SLAVE_ADV_BLE_ENABLED),1)
KBUILD_CPPFLAGS += -DSLAVE_ADV_BLE
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# TILE feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(TILE_DATAPATH_ENABLED),1)
export TILE_DATAPATH_ENABLED
KBUILD_CPPFLAGS += -DTILE_DATAPATH
endif

export CUSTOM_INFORMATION_TILE_ENABLE ?= 0
ifeq ($(CUSTOM_INFORMATION_TILE_ENABLE),1)
KBUILD_CPPFLAGS += -DCUSTOM_INFORMATION_TILE=1
endif # TILE

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# MFI feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
export IOS_IAP2_BLUETOOTH ?= 0
ifeq ($(IOS_IAP2_BLUETOOTH),1)
KBUILD_CPPFLAGS += -DIOS_IAP2_BLUETOOTH
endif # IOS_IAP2_BLUETOOTH

export IOS_IAP2_BES_OTA_SUPPORT ?= 0
ifeq ($(IOS_IAP2_BES_OTA_SUPPORT),1)
KBUILD_CPPFLAGS += -DIOS_IAP2_BES_OTA_SUPPORT
endif # IOS_IAP2_BES_OTA_SUPPORT

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# SAS feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
export BES_SAS ?= 0
ifeq ($(BES_SAS),1)
KBUILD_CPPFLAGS += -DBES_SAS
KBUILD_CPPFLAGS += -DCFG_APP_SAS_SERVER
endif

export BES_MOBILE_SAS ?= 0
ifeq ($(BES_MOBILE_SAS),1)
KBUILD_CPPFLAGS += -DBES_MOBILE_SAS
endif
# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# OTA feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
export VERSION_INFO

export IS_BLE_RX_HANDLER_THREAD_ENABLED ?= 0
ifeq ($(IS_BLE_RX_HANDLER_THREAD_ENABLED),1)
KBUILD_CPPFLAGS += -DIS_BLE_RX_HANDLER_THREAD_ENABLED
endif

export OTA_ENABLE ?= 0
ifneq ($(filter 1,$(BES_OTA) $(AI_OTA)),)
OTA_ENABLE := 1
endif

ifeq ($(OTA_ENABLE),1)
ifeq ($(FPGA),1)
export OTA_CODE_OFFSET ?= 0
else
ifneq ($(filter best1400 best2300 best2300p best2001 best1603 best1600 best1605 best1700 best1702,$(CHIP)),)
export OTA_CODE_OFFSET ?= 0x18000
export OTA_BOOT_INFO_OFFSET ?= 0x10000
else
export OTA_CODE_OFFSET ?= 0x20000
export OTA_BOOT_INFO_OFFSET ?= 0x18000
endif
endif
export OTA_OVER_TOTA_ENABLED ?= 0
ifeq ($(OTA_OVER_TOTA_ENABLED),1)
KBUILD_CPPFLAGS += -DOTA_OVER_TOTA_ENABLED
endif

ifeq ($(CFG_APP_OTAC),1)
export CFG_APP_OTAC
KBUILD_CPPFLAGS += -DCFG_APP_OTAC
core-y += apps/ota_app/
ifeq ($(USB_HID_COMMAND_ENABLE),1)
KBUILD_CPPFLAGS += -DUSB_HID_COMMAND_ENABLE
endif
endif

ifeq ($(USB_HID_DIRECT_HEADSET_OTA_ENABLE),1)
KBUILD_CPPFLAGS += -DUSB_HID_DIRECT_HEADSET_OTA_ENABLE -DUSB_HID_COMMAND_ENABLE
core-y += apps/ota_app/
endif

KBUILD_CPPFLAGS += -DOTA_ENABLE
KBUILD_CPPFLAGS += -DOTA_CODE_OFFSET=$(OTA_CODE_OFFSET)
KBUILD_CPPFLAGS += -DFIRMWARE_REV

ifeq ($(FLASH_REMAP),1)
# OTA_REMAP_OFFSET corresponds to the size of the code a or code b partition
# can change this value if it cannot fit the application image
export OTA_REMAP_OFFSET ?= $(FLASH_SIZE)/2-$(OTA_CODE_OFFSET)
KBUILD_CPPFLAGS += -DOTA_REMAP_OFFSET=$(OTA_REMAP_OFFSET)
KBUILD_CPPFLAGS += -DFLASH_REMAP
NEW_IMAGE_FLASH_OFFSET := $(OTA_CODE_OFFSET)
else
ifeq ($(USE_MULTI_FLASH),1)
NEW_IMAGE_FLASH_OFFSET ?= 0
else
ifeq ($(OTA_BIN_COMPRESSED),1)
ifeq ($(FLASH_SIZE),0x400000)
NEW_IMAGE_FLASH_OFFSET ?= 0x260000
else ifeq ($(FLASH_SIZE),0x800000)
NEW_IMAGE_FLASH_OFFSET ?= 0x4C0000
else ifeq ($(FLASH_SIZE),0x200000)
NEW_IMAGE_FLASH_OFFSET ?= 0x130000
endif
else
NEW_IMAGE_FLASH_OFFSET ?= $(FLASH_SIZE)/2
endif # OTA_BIN_COMPRESSED
endif # USE_MULTI_FLASH
endif # REMAP
ifneq ($(NEW_IMAGE_FLASH_OFFSET),)
KBUILD_CPPFLAGS += -DNEW_IMAGE_FLASH_OFFSET=$(NEW_IMAGE_FLASH_OFFSET)
endif
endif # OTA

ifeq ($(BES_OTA),1)
export BES_OTA
KBUILD_CPPFLAGS += -DBES_OTA

ifeq ($(IBRT),1)
export IBRT_OTA := 1
KBUILD_CPPFLAGS += -DIBRT_OTA
endif
endif

export AI_OTA ?= 0
ifeq ($(AI_OTA),1)
KBUILD_CPPFLAGS += -DAI_OTA
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# MIX_MIC_DURING_MUSIC feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(MIX_MIC_DURING_MUSIC_ENABLED),1)
KBUILD_CPPFLAGS += -DMIX_MIC_DURING_MUSIC
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# PROMPT_IN_FLASH feature
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(PROMPT_IN_FLASH),1)
export PROMPT_IN_FLASH
KBUILD_CPPFLAGS += -DPROMPT_IN_FLASH

ifeq ($(PROMPT_EMBEDED),1)
export PROMPT_EMBEDED
KBUILD_CPPFLAGS += -DPROMPT_EMBEDED
endif
endif

ifeq ($(COMBO_CUSBIN_IN_FLASH),1)
KBUILD_CPPFLAGS += -DCOMBO_CUSBIN_IN_FLASH
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# Flash suspend features
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(FLASH_SUSPEND), 1)
KBUILD_CPPFLAGS += -DFLASH_SUSPEND
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# Sensor Hub features
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
ifeq ($(SENSOR_HUB),1)
KBUILD_CPPFLAGS += -DSENSOR_HUB
endif

ifeq ($(DSP_M55),1)
KBUILD_CPPFLAGS += -DDSP_M55
endif

ifneq ($(HW_VERSION_STRING),)
export HW_VERSION_STRING
endif

endif # FULL_APP_PROJECT

ifneq ($(filter 1,$(BT_A2DP_SUPPORT) $(BT_HFP_SUPPORT) $(BLE_AUDIO_ENABLED) $(A2DP_LC3_ON) $(A2DP_AAC_ON)),)
export SMF_ENABLE := 1
endif

# -------------------------------------------
# Uart features
# -------------------------------------------

ifeq ($(APP_UART_MODULE),1)
export APP_UART_MODULE
KBUILD_CPPFLAGS += -DAPP_UART_MODULE
endif

ifeq ($(APP_UART_BRIDGE_MODULE),1)
export APP_UART_BRIDGE_MODULE
KBUILD_CPPFLAGS += -DAPP_UART_BRIDGE_MODULE
endif

# -------------------------------------------
# Speech features
# -------------------------------------------

ifeq ($(USB_AUDIO_SPEECH),1)
export USB_AUDIO_SPEECH
export USB_AUDIO_DYN_CFG := 0
export KEEP_SAME_LATENCY := 1
export SPEECH_LIB := 1
export USB_AUDIO_SPEECH_MCPP := 1
endif

ifeq ($(USB_AUDIO_SPEECH_MCPP),1)
KBUILD_CPPFLAGS += -DUSB_AUDIO_SPEECH_MCPP
export APP_MCPP_CLI ?= BTH
export APP_MCPP_SRV := 1
endif

export ENABLE_CALL_TX_STARTUP_FADEIN ?= 1
ifeq ($(ENABLE_CALL_TX_STARTUP_FADEIN),1)
KBUILD_CPPFLAGS += -DENABLE_CALL_TX_STARTUP_FADEIN
endif

ifeq ($(SPEECH_LIB),1)

export DSP_LIB ?= 1

ifneq ($(USB_AS_DONGLE),1)
ifeq ($(USB_AUDIO_APP),1)

ifneq ($(USB_AUDIO_SEND_CHAN),$(SPEECH_CODEC_CAPTURE_CHANNEL_NUM))
$(warning Override USB_AUDIO_SEND_CHAN: $(USB_AUDIO_SEND_CHAN) -> $(SPEECH_CODEC_CAPTURE_CHANNEL_NUM))
endif

export USB_AUDIO_SEND_CHAN := $(SPEECH_CODEC_CAPTURE_CHANNEL_NUM)

endif
endif
#export HFP_DISABLE_NREC ?= 0

ifeq ($(SCO_ADD_CUSTOMER_CODEC),1)
export SCO_ADD_CUSTOMER_CODEC
KBUILD_CPPFLAGS += -DSCO_ADD_CUSTOMER_CODEC
endif

ifeq ($(SPEECH_ALGO_DSP_TEST),1)
export SPEECH_ALGO_DSP_TEST
export SPEECH_TX_24BIT := 1
endif

ifeq ($(SPEECH_TX_24BIT),1)
export SPEECH_TX_24BIT
KBUILD_CPPFLAGS += -DSPEECH_TX_24BIT
endif

ifeq ($(SPEECH_TX_DC_FILTER),1)
export SPEECH_TX_DC_FILTER
KBUILD_CPPFLAGS += -DSPEECH_TX_DC_FILTER
export HFP_DISABLE_NREC := 1
endif

#export SPEECH_TX_AEC_CODEC_REF ?= 0

ifeq ($(SPEECH_TX_AEC2FLOAT),1)
export SPEECH_TX_AEC2FLOAT
KBUILD_CPPFLAGS += -DSPEECH_TX_AEC2FLOAT
export HFP_DISABLE_NREC := 1
#export DSP_LIB ?= 1
ifeq ($(CHIP_HAS_EC_CODEC_REF),1)
export SPEECH_TX_AEC_CODEC_REF := 1
endif
export NN_LIB ?= 1
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_NS2FLOAT),1)
export SPEECH_TX_NS2FLOAT
KBUILD_CPPFLAGS += -DSPEECH_TX_NS2FLOAT
export HFP_DISABLE_NREC := 1
#export DSP_LIB ?= 1
endif

ifeq ($(SPEECH_TX_NS3),1)
export SPEECH_TX_NS3
KBUILD_CPPFLAGS += -DSPEECH_TX_NS3
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_TX_NS4),1)
export SPEECH_TX_NS4
KBUILD_CPPFLAGS += -DSPEECH_TX_NS4
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_TX_1MIC_PREAF),1)
export SPEECH_TX_1MIC_PREAF
KBUILD_CPPFLAGS += -DSPEECH_TX_1MIC_PREAF
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 1
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_1MIC_NS),1)
export SPEECH_TX_1MIC_NS
KBUILD_CPPFLAGS += -DSPEECH_TX_1MIC_NS
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9L
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_CS_VAD),1)
export SPEECH_CS_VAD
KBUILD_CPPFLAGS += -DSPEECH_CS_VAD
export HFP_DISABLE_NREC := 1
endif

export SPEECH_CODEC_CAPTURE_CHANNEL_NUM ?= 1
export AEC_OUT_BUF_CHAN_NUM ?= 1

#export SPEECH_TX_2MIC_SWAP_CHANNELS ?= 0

ifeq ($(SPEECH_TX_2MIC_NS),1)
export SPEECH_TX_2MIC_NS
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 1
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_2MIC_NS4),1)
export SPEECH_TX_2MIC_NS4
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS4
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_TX_2MIC_NS4_PREAF := 1
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
# export SPEECH_NS9L ?= 1
# KBUILD_CPPFLAGS += -DSPEECH_NS9L
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9S
KBUILD_CPPFLAGS += -DSPEECH_NN_NS11L
export NN_NS9_5S_WIND ?= 1
KBUILD_CPPFLAGS += -DNN_NS9_5S_WIND
#export LIBM_ALL_IN_RAM := 1
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 2
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_2MIC_NS4_PREAF),1)
export SPEECH_TX_2MIC_NS4_PREAF
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS4_PREAF
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 3
endif

ifeq ($(SPEECH_TX_2MIC_NS7),1)
export SPEECH_TX_2MIC_NS7
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS7
export HFP_DISABLE_NREC := 1
KBUILD_CPPFLAGS += -DCOH_FRAME_LENGTH=$(COH_FRAME_LENGTH)
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export NN_LIB ?= 1
export SPEECH_TX_AEC_CODEC_REF := 1
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_2MIC_NS8),1)
export SPEECH_TX_2MIC_NS8
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS8
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9S
export LIBM_ALL_IN_RAM := 1
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 2
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
endif

ifeq ($(SPEECH_TX_2MIC_NS9),1)
export SPEECH_TX_2MIC_NS9
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS9
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export SPEECH_TX_2MIC_PREAF := 1
export AEC_OUT_BUF_CHAN_NUM = 0
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
export LIBM_ALL_IN_RAM := 1
endif

ifeq ($(SPEECH_TX_2MIC_NS11),1)
export SPEECH_TX_2MIC_NS11
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS11
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9L
export SPEECH_NS11L ?= 1
ifeq ($(SPEECH_NS11L),1)
KBUILD_CPPFLAGS += -DSPEECH_NS11L
endif
export SPEECH_NS11S ?= 0
ifeq ($(SPEECH_NS11S),1)
KBUILD_CPPFLAGS += -DSPEECH_NS11S
endif
export LIBM_ALL_IN_RAM := 1
export AEC_OUT_BUF_CHAN_NUM = 0
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_2MIC_PREAF),1)
export SPEECH_TX_2MIC_PREAF
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_PREAF
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 2
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_2MIC_NS10),1)
export SPEECH_TX_2MIC_NS10
KBUILD_CPPFLAGS += -DSPEECH_TX_2MIC_NS10
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 2
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9S
#export SPEECH_TX_AEC_CODEC_REF ?= 1
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_3MIC_NS),1)
export SPEECH_TX_3MIC_NS
KBUILD_CPPFLAGS += -DSPEECH_TX_3MIC_NS
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_TX_3MIC_PREAF := 1
export SPEECH_ROM_PATCH_1307P_3MIC := 1
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 3
export SPEECH_TX_3MIC_SWAP_CHANNELS ?= 1
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9S
export LIBM_ALL_IN_RAM := 1
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 3
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
endif

ifeq ($(SPEECH_TX_3MIC_NS5),1)
export SPEECH_TX_3MIC_NS5
KBUILD_CPPFLAGS += -DSPEECH_TX_3MIC_NS5
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 3
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9S
export LIBM_ALL_IN_RAM := 1
export SPEECH_TX_AEC_CODEC_REF := 1
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
#export NS9S_5MS_0915 ?= 1
#KBUILD_CPPFLAGS += -DNS9S_5MS_0915
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
endif

ifeq ($(SPEECH_TX_3MIC_PREAF),1)
export SPEECH_TX_3MIC_PREAF
KBUILD_CPPFLAGS += -DSPEECH_TX_3MIC_PREAF
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 3
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 3
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_3MIC_NS2),1)
export SPEECH_TX_3MIC_NS2
KBUILD_CPPFLAGS += -DSPEECH_TX_3MIC_NS2
KBUILD_CPPFLAGS += -DHFP_DISABLE_NREC
export SPEECH_TX_3MIC_PREAF := 1
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 3
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9L
export LIBM_ALL_IN_RAM := 1
# NN_NS9_6L is a special version.
export NN_NS9_6L ?= 1
KBUILD_CPPFLAGS += -DNN_NS9_6L
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
export SPEECH_TX_AEC_CODEC_REF := 1
export AEC_OUT_BUF_CHAN_NUM = 3
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
endif

ifeq ($(SPEECH_TX_4MIC_NS),1)
export SPEECH_TX_4MIC_NS
KBUILD_CPPFLAGS += -DSPEECH_TX_4MIC_NS
export HFP_DISABLE_NREC := 1
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM = 4
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
export LIBM_ALL_IN_RAM := 1
export SPEECH_TX_AEC_CODEC_REF := 1
KBUILD_CPPFLAGS += -DSPEECH_NN_NS9S
export AEC_OUT_BUF_CHAN_NUM = 0
KBUILD_CPPFLAGS += -DSPEECH_TX_REF
export NN_NS9_OLD
KBUILD_CPPFLAGS += -DNN_NS9_OLD
export USE_CMSIS_FFT_LEN_1024 := 1
endif

ifeq ($(SPEECH_TX_THIRDPARTY_ALANGO),1)
export SPEECH_TX_THIRDPARTY_ALANGO
export SPEECH_TX_THIRDPARTY := 1
core-y += thirdparty/alango_lib/
endif

ifeq ($(SPEECH_TX_THIRDPARTY),1)
export SPEECH_TX_THIRDPARTY
KBUILD_CPPFLAGS += -DSPEECH_TX_THIRDPARTY
export HFP_DISABLE_NREC := 1
export SPEECH_CODEC_CAPTURE_CHANNEL_NUM ?= 2
ifeq ($(CHIP_HAS_EC_CODEC_REF),1)
export SPEECH_TX_AEC_CODEC_REF := 1
endif
endif

ifeq ($(SPEECH_TX_NOISE_GATE),1)
export SPEECH_TX_NOISE_GATE
KBUILD_CPPFLAGS += -DSPEECH_TX_NOISE_GATE
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_TX_COMPEXP),1)
export SPEECH_TX_COMPEXP
KBUILD_CPPFLAGS += -DSPEECH_TX_COMPEXP
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_TX_AGC),1)
export SPEECH_TX_AGC
KBUILD_CPPFLAGS += -DSPEECH_TX_AGC
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_TX_EQ),1)
export SPEECH_TX_EQ
KBUILD_CPPFLAGS += -DSPEECH_TX_EQ
export HFP_DISABLE_NREC := 1
#export DSP_LIB ?= 1
endif

ifeq ($(SPEECH_TX_POST_GAIN),1)
export SPEECH_TX_POST_GAIN
KBUILD_CPPFLAGS += -DSPEECH_TX_POST_GAIN
endif

ifeq ($(SPEECH_NS_CMSIS),1)
KBUILD_CPPFLAGS += -DSPEECH_NS_CMSIS
endif

ifeq ($(SPEECH_NS_BECO),1)
KBUILD_CPPFLAGS += -DSPEECH_NS_BECO
endif

ifeq ($(SPEECH_NS_NAIVE),1)
KBUILD_CPPFLAGS += -DSPEECH_NS_NAIVE
endif

ifneq ($(SCO_DMA_SNAPSHOT),1)
export SPEECH_TX_AEC_CODEC_REF := 0
endif

# disable codec ref when 2300a enable anc
ifeq ($(CHIP),best2300a)
ifeq ($(ANC_APP),1)
export SPEECH_TX_AEC_CODEC_REF := 0
endif
endif

# disable codec ref when enable sidetone
ifeq ($(SPEECH_SIDETONE), 1)
export SPEECH_TX_AEC_CODEC_REF := 0
endif

ifeq ($(SPEECH_TX_AEC_CODEC_REF),1)
KBUILD_CPPFLAGS += -DSPEECH_TX_AEC_CODEC_REF
endif

ifeq ($(SPEECH_RX_NS),1)
export SPEECH_RX_NS
KBUILD_CPPFLAGS += -DSPEECH_RX_NS
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_NS2),1)
export SPEECH_RX_NS2
KBUILD_CPPFLAGS += -DSPEECH_RX_NS2
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_NS2FLOAT),1)
export SPEECH_RX_NS2FLOAT
KBUILD_CPPFLAGS += -DSPEECH_RX_NS2FLOAT
export HFP_DISABLE_NREC := 1
#export DSP_LIB ?= 1
export USE_CMSIS_FFT_LEN_1024 := 1
endif

ifeq ($(SPEECH_RX_NS3),1)
export SPEECH_RX_NS3
KBUILD_CPPFLAGS += -DSPEECH_RX_NS3
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_AGC),1)
export SPEECH_RX_AGC
KBUILD_CPPFLAGS += -DSPEECH_RX_AGC
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_COMPEXP),1)
export SPEECH_RX_COMPEXP
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_EQ),1)
export SPEECH_RX_EQ
KBUILD_CPPFLAGS += -DSPEECH_RX_EQ
export HFP_DISABLE_NREC := 1
#export DSP_LIB ?= 1
endif

ifeq ($(SPEECH_RX_HW_EQ),1)
export SPEECH_RX_HW_EQ
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_DAC_EQ),1)
export SPEECH_RX_DAC_EQ
export HFP_DISABLE_NREC := 1
endif

ifeq ($(SPEECH_RX_HW_DAC_DRC),1)
export SPEECH_RX_HW_DAC_DRC
endif

ifeq ($(AUDIO_ADAPTIVE_VOLUME),1)
export SPEECH_RX_POST_GAIN :=1
endif

ifeq ($(SPEECH_RX_POST_GAIN),1)
export SPEECH_RX_POST_GAIN
KBUILD_CPPFLAGS += -DSPEECH_RX_POST_GAIN
endif

ifeq ($(SPEECH_RX_EQ),1)
# enable 24bit to fix low level signal distortion
export SPEECH_RX_24BIT := 1
endif

ifeq ($(SPEECH_DC_FILTER_IN_ROM),1)
KBUILD_CPPFLAGS += -DSPEECH_DC_FILTER_IN_ROM
endif

ifeq ($(SPEECH_AEC2FLOAT_IN_ROM),1)
KBUILD_CPPFLAGS += -DSPEECH_AEC2FLOAT_IN_ROM
endif

ifeq ($(SPEECH_NS2FLOAT_IN_ROM),1)
KBUILD_CPPFLAGS += -DSPEECH_NS2FLOAT_IN_ROM
endif


ifeq ($(SPEECH_2MIC_NS8_IN_ROM),1)
KBUILD_CPPFLAGS += -DSPEECH_2MIC_NS8_IN_ROM
KBUILD_CPPFLAGS += -DSPEECH_NS7_IN_ROM
endif

ifeq ($(SPEECH_EQ_IN_ROM),1)
KBUILD_CPPFLAGS += -DSPEECH_EQ_IN_ROM
endif

export SPEECH_PROCESS_FRAME_MS 	?= 15
ifeq ($(SPEECH_CODEC_CAPTURE_CHANNEL_NUM),1)
export SPEECH_PROCESS_FRAME_MS := 15
endif
ifeq ($(SPEECH_TX_2MIC_NS4),1)
export SPEECH_PROCESS_FRAME_MS := 15
endif
ifeq ($(SPEECH_TX_3MIC_NS),1)
export SPEECH_PROCESS_FRAME_MS := 15
endif
ifeq ($(SPEECH_TX_4MIC_NS),1)
export SPEECH_PROCESS_FRAME_MS := 15
endif
ifeq ($(SPEECH_TX_THIRDPARTY),1)
export SPEECH_PROCESS_FRAME_MS := 15
endif
ifeq ($(SPEECH_TX_DTLN),1)
export SPEECH_PROCESS_FRAME_MS := 16
endif
ifeq ($(SPEECH_TX_NS8),1)
export SPEECH_PROCESS_FRAME_MS := 15
endif

KBUILD_CPPFLAGS += -DSPEECH_PROCESS_FRAME_MS=$(SPEECH_PROCESS_FRAME_MS)

export SPEECH_SCO_FRAME_MS 		?= 15
KBUILD_CPPFLAGS += -DSPEECH_SCO_FRAME_MS=$(SPEECH_SCO_FRAME_MS)

ifeq ($(SPEECH_SIDETONE),1)
export SPEECH_SIDETONE
KBUILD_CPPFLAGS += -DSPEECH_SIDETONE
ifeq ($(HW_SIDETONE_IIR_PROCESS),1)
ifeq ($(ANC_APP),1)
$(error ANC_APP conflicts with HW_SIDETONE_IIR_PROCESS)
endif
export HW_SIDETONE_IIR_PROCESS
KBUILD_CPPFLAGS += -DHW_SIDETONE_IIR_PROCESS
endif
ifeq ($(CHIP),best2000)
# Disable SCO resample
export SW_SCO_RESAMPLE := 0
export NO_SCO_RESAMPLE := 1
endif
endif

ifeq ($(THIRDPARTY_LIB),aispeech)
#export DSP_LIB ?= 1
endif

ifeq ($(THIRDPARTY_LIB),kws/bes)
export AQE_KWS := 1
endif

ifeq ($(AQE_KWS),1)
export AQE_KWS
export NN_LIB := 1
KBUILD_CPPFLAGS += -DAQE_KWS
KBUILD_CPPFLAGS += -DAQE_KWS_$(AQE_KWS_NAME)
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifneq ($(VOICE_ASSIST_BES_LOCAL_KWS),)
export NN_KWS := 1
endif

ifeq ($(NN_KWS),1)
#CN:Chinese model, EN:English model
export AQE_KWS_NAME ?= CN
export NN_KWS
export NN_LIB := 1
# export DSP_LIB ?= 1
export BECO ?= 1
KBUILD_CPPFLAGS += -DNN_KWS
ifeq ($(BECO),1)
KBUILD_CPPFLAGS += -DUSE_BECO_NN
endif
ifeq ($(NN_VPR),1)
KBUILD_CPPFLAGS += -DNN_VPR
endif
KBUILD_CPPFLAGS += -DNN_KWS_$(AQE_KWS_NAME)
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifeq ($(VOICE_ASSIST_ADAPTIVE_MODE_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ADAPTIVE_MODE_ENABLED
export NN_VAD := 1
export BECO ?= 1
endif

ifeq ($(AUDIO_ADAPTIVE_VOLUME),1)
KBUILD_CPPFLAGS += -DAUDIO_ADAPTIVE_VOLUME
export AUDIO_LIMITER := 1
endif

ifeq ($(NN_VAD),1)
export NN_LIB := 1
export DSP_LIB ?= 1
export BECO ?= 1
KBUILD_CFLAGS += -DNN_VAD
ifeq ($(BECO),1)
KBUILD_CPPFLAGS += -DUSE_BECO_NN
endif
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifeq ($(AUDIO_HEARING_COMPSATN),1)
export AUDIO_HEARING_COMPSATN
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
KBUILD_CPPFLAGS += -DAUDIO_HEARING_COMPSATN
KBUILD_CPPFLAGS += -DHEARING_MOD_VAL=$(HEARING_MOD_VAL)
endif

ifeq ($(HEARING_USE_STATIC_RAM),1)
KBUILD_CPPFLAGS += -DHEARING_USE_STATIC_RAM
endif

ifeq ($(AUDIO_CUSTOM_EQ),1)
export AUDIO_CUSTOM_EQ
export USE_CMSIS_FFT_LEN_1024 := 1
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifeq ($(USE_CMSIS_FFT_LEN_32),1)
KBUILD_CPPFLAGS += -DARM_TABLE_TWIDDLECOEF_F32_16
KBUILD_CPPFLAGS += -DARM_TABLE_TWIDDLECOEF_RFFT_F32_32
KBUILD_CPPFLAGS += -DARM_TABLE_BITREVIDX_FLT_16
KBUILD_CPPFLAGS += -DARM_TABLE_BITREVIDX_FXT_16
endif

ifeq ($(USE_CMSIS_FFT_LEN_1024),1)
KBUILD_CPPFLAGS += -DARM_TABLE_TWIDDLECOEF_F32_512
KBUILD_CPPFLAGS += -DARM_TABLE_TWIDDLECOEF_RFFT_F32_1024
KBUILD_CPPFLAGS += -DARM_TABLE_BITREVIDX_FLT_512
endif

KBUILD_CPPFLAGS += -DSPEECH_CODEC_CAPTURE_CHANNEL_NUM=$(SPEECH_CODEC_CAPTURE_CHANNEL_NUM)
KBUILD_CPPFLAGS += -DAEC_OUT_BUF_CHAN_NUM=$(AEC_OUT_BUF_CHAN_NUM)

endif # SPEECH_LIB

# -------------------------------------------
# ANC ASSIST features
# -------------------------------------------

ifneq ($(ANC_ASSIST_MAIN_CORE),)
    export ANC_ASSIST_STREAM_CORE := APP_ANC_ASSIST_CORE_$(ANC_ASSIST_MAIN_CORE)
    KBUILD_CPPFLAGS += -DANC_ASSIST_MAIN_CORE=APP_ANC_ASSIST_CORE_$(ANC_ASSIST_MAIN_CORE)
endif

# -------------------------------------------
# MCPP features
# -------------------------------------------

ifneq ($(APP_MCPP_CLI),)
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI_$(APP_MCPP_CLI)
export APP_RPC_ENABLE ?= 1

ifneq ($(APP_MCPP_SRV),)
KBUILD_CPPFLAGS += -DAPP_MCPP_SRV
endif

ifeq ($(MCPP_DSP_CORE),1)
KBUILD_CPPFLAGS += -DMCPP_DSP_CORE
endif

ifeq ($(APP_MCPP_BTH_CP),1)
KBUILD_CPPFLAGS += -DAPP_MCPP_BTH_CP
endif

MCPP_CLI_CORE_LIST = \
    BTH \
    M55

MCPP_SRV_CORE_LIST = \
    BTH \
    M55 \
    HIFI \
    SENS \
    CP_SUBSYS \
    CP_SUBSYS1 \
    CP_SUBSYS2

MCPP_SRV_CO_CORE_LIST = \
    CP

MCPP_APP_LINK_MACRO = APP_MCPP_$(1)_$(2)
MCPP_APP_LINK_MACRO_LIST := $(foreach core1,$(MCPP_CLI_CORE_LIST),\
    $(foreach core2,$(filter-out $(core1),$(MCPP_SRV_CORE_LIST)),\
        $(call MCPP_APP_LINK_MACRO,$(core1),$(core2))))

MCPP_LINK_MACRO = MCX_$(1)_$(2)
MCPP_LINK_MACRO_LIST := $(foreach core1,$(MCPP_CLI_CORE_LIST),\
    $(foreach core2,$(filter-out $(core1),$(MCPP_SRV_CORE_LIST)),\
        $(call MCPP_LINK_MACRO,$(core1),$(core2))))

define mcpp_derive_mcx_link
KBUILD_CPPFLAGS += -DAPP_MCPP_$(1)
ifeq ($$(APP_MCPP_$(1)_NO_RTOS),1)
export MCX_$(1) := ipc
KBUILD_CPPFLAGS += -DAPP_MCPP_$(1)_NO_RTOS
else
export MCX_$(1) := 1
endif
endef

MCPP_ANY_MCX_LINK_ACTIVE :=
$(foreach link_var,$(MCPP_APP_LINK_MACRO_LIST),\
    $(if $(filter-out 0,$($(link_var))),\
        $(eval MCPP_ANY_MCX_LINK_ACTIVE := 1) \
        $(eval $(call mcpp_derive_mcx_link,$(subst APP_MCPP_,,$(link_var))))))
ifneq ($(MCPP_ANY_MCX_LINK_ACTIVE),)
export MCX_ENABLE := 1
export MCX_TARGET_NODE ?= $(APP_MCPP_CLI)
endif

# filter-out 0 matches any non-zero value including transport names
# (1, corebridge, ipc), so it covers both MCPP-derived and direct MCX config.
export MCPP_CLI_SIMPLE_COMPILATION := 1
$(foreach core_marco, $(MCPP_LINK_MACRO_LIST),\
    $(if $(filter-out 0,$($(core_marco))), \
        $(eval export MCPP_CLI_SIMPLE_COMPILATION := 0)))

MCPP_CO_CORE_MACRO = APP_MCPP_$(1)_$(2)
MCPP_CO_CORE_MACRO_LIST := $(foreach core1,$(MCPP_CLI_CORE_LIST),\
    $(foreach core2,$(filter-out $(core1),$(MCPP_SRV_CO_CORE_LIST)),\
        $(call MCPP_CO_CORE_MACRO,$(core1),$(core2))))

$(foreach core_marco, $(MCPP_CO_CORE_MACRO_LIST),\
    $(if $(filter 1-1,$($(core_marco))-$(MCPP_CLI_SIMPLE_COMPILATION)), \
        $(eval export MCPP_CLI_SIMPLE_COMPILATION := 0) \
        $(eval export MCPP_CMD_SIMPLE_COMPILATION := 1)) \
    $(if $(filter 1,$($(core_marco))), \
        $(eval export MCPP_COPROCESSOR_FLAG := 1)))

ifeq ($(MCPP_CLI_SIMPLE_COMPILATION),1)
KBUILD_CPPFLAGS += -DMCPP_CLI_SIMPLE_COMPILATION
export MCPP_CMD_SIMPLE_COMPILATION := 1
endif

ifeq ($(MCPP_CMD_SIMPLE_COMPILATION),1)
KBUILD_CPPFLAGS += -DMCPP_CMD_SIMPLE_COMPILATION
endif

ifneq ($(RTOS),1)
export MCPP_SRV_CORE_SIMPLE_COMPILATION := 1
endif

ifeq ($(MCPP_SRV_CORE_SIMPLE_COMPILATION),1)
KBUILD_CPPFLAGS += -DMCPP_SRV_CORE_SIMPLE_COMPILATION
endif

ifeq ($(MCPP_COPROCESSOR_FLAG),1)
KBUILD_CPPFLAGS += -DMCPP_COPROCESSOR_FLAG
endif

ifeq ($(PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF),1)
KBUILD_CPPFLAGS += -DPCM_PROCESS_HEAP_USE_EXTERNAL_BUFF
ifneq ($(PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE),)
KBUILD_CPPFLAGS += -DPCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE=$(PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE)
endif
endif

ifeq ($(MEMMAP_CMD_01),1)
KBUILD_CPPFLAGS += -DMEMMAP_CMD_01
endif

endif # APP_MCPP_CLI

# -------------------------------------------
# Multi-Core eXchange Framework (MCX) features
# -------------------------------------------

ifeq ($(MCX_ENABLE),1)
ifeq ($(MCX_TARGET_NODE),)
$(error Please set MCX_TARGET_NODE)
endif

KBUILD_CPPFLAGS += -DMCX_ENABLE
KBUILD_CPPFLAGS += -DMCX_TARGET_NODE_$(MCX_TARGET_NODE)

ifeq ($(MCX_DSP_NODE),1)
KBUILD_CPPFLAGS += -DMCX_DSP_NODE
endif

ifeq ($(AUDIO_DEBUG_CMD),1)
export MCX_DEMO := 1
endif

ifeq ($(MCX_DEMO),1)
KBUILD_CPPFLAGS += -DMCX_DEMO
endif

MCX_DEFAULT_TRANSPORT ?= corebridge

MCX_TRANSPORTS := ipc corebridge

MCX_TRANSPORT_ipc_MACRO_PREFIX         := MCX_IPC
MCX_TRANSPORT_ipc_EXTRA_FIELD          :=
MCX_TRANSPORT_ipc_GLOBAL_ENABLE        := MCX_IPC_TRANSPORT
MCX_TRANSPORT_ipc_MACRO_LIST           := MCX_IPC_MACRO_LIST

MCX_TRANSPORT_corebridge_MACRO_PREFIX  := MCX_COREBRIDGE
MCX_TRANSPORT_corebridge_EXTRA_FIELD   := 1
MCX_TRANSPORT_corebridge_GLOBAL_ENABLE := MCX_COREBRIDGE_TRANSPORT
MCX_TRANSPORT_corebridge_MACRO_LIST    := MCX_COREBRIDGE_MACRO_LIST

MCX_LINKS := \
    BTH_M55|corebridge|APP_RPC_BTH_M55_EN                   \
    BTH_HIFI|ipc,corebridge|APP_RPC_BTH_DSP_EN              \
    BTH_CP_SUBSYS|ipc|-                                     \
    BTH_SENS|corebridge|APP_RPC_MCU_SENSOR_EN               \
    M55_CP_SUBSYS|corebridge|APP_RPC_BTH_M55_EN             \
    M55_HIFI|ipc,corebridge|APP_RPC_M55_DSP_EN              \
    M55_CP_SUBSYS1|ipc,corebridge|APP_RPC_M55_CP_SUBSYS1_EN \
    M55_CP_SUBSYS2|ipc,corebridge|APP_RPC_M55_CP_SUBSYS2_EN

comma := ,
mcx_field = $(word $(2),$(subst |, ,$(1)))

$(foreach t,$(MCX_TRANSPORTS),$(eval MCX_TRANSPORT_$(t)_USED := 0))
$(foreach t,$(MCX_TRANSPORTS), \
    $(if $(MCX_TRANSPORT_$(t)_MACRO_LIST), \
        $(eval $(MCX_TRANSPORT_$(t)_MACRO_LIST) :=)))

$(foreach link,$(MCX_LINKS), \
    $(eval __mcx_name := $(strip $(call mcx_field,$(link),1))) \
    $(eval __mcx_caps := $(subst $(comma), ,$(strip $(call mcx_field,$(link),2)))) \
    $(foreach t,$(__mcx_caps), \
        $(if $(MCX_TRANSPORT_$(t)_MACRO_LIST), \
            $(eval $(MCX_TRANSPORT_$(t)_MACRO_LIST) += $(MCX_TRANSPORT_$(t)_MACRO_PREFIX)_$(__mcx_name)))))

define mcx_link_setup
$$(eval __n  := $$(strip $(1)))
$$(eval __cs := $$(strip $(2)))
$$(eval __x1 := $$(strip $(3)))
$$(eval __x2 := $$(strip $(4)))
$$(eval __x3 := $$(strip $(5)))
$$(eval __x4 := $$(strip $(6)))
$$(eval __x5 := $$(strip $(7)))
ifneq ($$(MCX_$$(__n)),)
ifneq ($$(MCX_$$(__n)),0)

ifeq ($$(MCX_$$(__n)),1)
ifeq ($$(filter $$(MCX_DEFAULT_TRANSPORT),$$(subst $$(comma), ,$$(__cs))),)
MCX_$$(__n)_MODE := $$(firstword $$(subst $$(comma), ,$$(__cs)))
else
MCX_$$(__n)_MODE := $$(MCX_DEFAULT_TRANSPORT)
endif
else
ifeq ($$(filter $$(MCX_$$(__n)),$$(MCX_TRANSPORTS)),)
$$(error Invalid MCX_$$(__n)='$$(MCX_$$(__n))', expect 1 / 0 / one of: $$(MCX_TRANSPORTS))
endif
MCX_$$(__n)_MODE := $$(MCX_$$(__n))
endif

ifeq ($$(filter $$(MCX_$$(__n)_MODE),$$(subst $$(comma), ,$$(__cs))),)
$$(error MCX_$$(__n) does not support transport '$$(MCX_$$(__n)_MODE)', allowed: $$(__cs))
endif

KBUILD_CPPFLAGS += -DMCX_$$(__n)
export $$(MCX_TRANSPORT_$$(MCX_$$(__n)_MODE)_MACRO_PREFIX)_$$(__n) := 1

MCX_TRANSPORT_$$(MCX_$$(__n)_MODE)_USED := 1

MCX_$$(__n)_EXTRA_IDX := $$(MCX_TRANSPORT_$$(MCX_$$(__n)_MODE)_EXTRA_FIELD)
ifneq ($$(MCX_$$(__n)_EXTRA_IDX),)
MCX_$$(__n)_EXTRA_VAL := $$(call mcx_pick_extra,$$(MCX_$$(__n)_EXTRA_IDX),$$(__x1),$$(__x2),$$(__x3),$$(__x4))
ifneq ($$(MCX_$$(__n)_EXTRA_VAL),)
ifneq ($$(MCX_$$(__n)_EXTRA_VAL),-)
export $$(MCX_$$(__n)_EXTRA_VAL) := 1
endif
endif
endif

endif
endif
endef

mcx_pick_extra = $(if $(1),$(word $(1),$(2) $(3) $(4) $(5) $(6)),)

$(foreach link,$(MCX_LINKS),\
    $(eval $(call mcx_link_setup\
        ,$(call mcx_field,$(link),1)\
        ,$(call mcx_field,$(link),2)\
        ,$(call mcx_field,$(link),3)\
        ,$(call mcx_field,$(link),4)\
        ,$(call mcx_field,$(link),5)\
        ,$(call mcx_field,$(link),6)\
        ,$(call mcx_field,$(link),7))))

$(foreach t,$(MCX_TRANSPORTS), \
    $(if $(MCX_TRANSPORT_$(t)_GLOBAL_ENABLE), \
        $(eval export $(MCX_TRANSPORT_$(t)_GLOBAL_ENABLE) := $(MCX_TRANSPORT_$(t)_USED))))
$(foreach t,$(MCX_TRANSPORTS), \
    $(if $(MCX_TRANSPORT_$(t)_MACRO_LIST), \
        $(eval export $(MCX_TRANSPORT_$(t)_MACRO_LIST))))

ifeq ($(MCX_TRANSPORT_corebridge_USED),1)
export APP_RPC_ENABLE := 1
endif

endif # MCX_ENABLE

# -------------------------------------------
# DSP features
# -------------------------------------------

export APP_RPC_ENABLE ?= 0
ifeq ($(APP_RPC_ENABLE),1)
KBUILD_CPPFLAGS += -DAPP_RPC_ENABLE
endif

ifeq ($(APP_RPC_BTH_DSP_EN), 1)
KBUILD_CPPFLAGS += -DAPP_RPC_BTH_DSP_EN
endif

ifeq ($(APP_RPC_M55_DSP_EN), 1)
KBUILD_CPPFLAGS += -DAPP_RPC_M55_DSP_EN
endif

ifeq ($(APP_RPC_MCU_SENSOR_EN), 1)
KBUILD_CPPFLAGS += -DAPP_RPC_MCU_SENSOR_EN
endif

ifeq ($(APP_RPC_M55_CP_SUBSYS1_EN), 1)
KBUILD_CPPFLAGS += -DAPP_RPC_M55_CP_SUBSYS1_EN
endif

ifeq ($(APP_RPC_M55_CP_SUBSYS2_EN), 1)
KBUILD_CPPFLAGS += -DAPP_RPC_M55_CP_SUBSYS2_EN
endif
# -------------------------------------------
# Common features
# -------------------------------------------

export DEBUG_PORT ?= 1

export BESLIB_INFO := $(GIT_REVISION)

ifneq ($(AUD_SECTION_STRUCT_VERSION),)
KBUILD_CPPFLAGS += -DAUD_SECTION_STRUCT_VERSION=$(AUD_SECTION_STRUCT_VERSION)
endif

ifeq ($(FLASH_CHIP),)
FLASH_CHIP := ALL
endif
VALID_FLASH_CHIP_LIST := ALL SIMU \
	GD25LE255E GD25LE128E GD25UF128E GD25LF128E GD25Q128E GD25LQ64C GD25UF64E GD25LF64E GD25LQ32C GD25LF32E GD25LQ16C GD25LF16E GD25LQ80C GD25LF80E \
	GD25Q32C GD25Q80C GD25Q40C GD25D20C \
	P25Q256L PY25Q256LC P25Q128L PY25Q128LAA PY25Q128LAC P25Q128SN P25Q64L P25Q64SLE P25Q64SLD P25Q64SN P25Q64HA \
	P25Q32L P25Q32SL P25Q32SN P25Q16L P25Q16SL \
	P25Q80H P25Q40H P25Q21H \
	ZB25VQ128B ZB25LQ64A \
	XM25QU256C XM25QU128C XM25LU64C XM25QH16C XM25QH80B \
	XT25Q08B \
	EN25S80B \
	W25Q128JW W25Q32FW \
	SK25LE064 SK25LE032
export FLASH_CHIP_LIST := $(subst $(comma),$(space),$(FLASH_CHIP))
ifeq ($(SIMU),1)
ifeq ($(filter SIMU,$(FLASH_CHIP_LIST)),)
FLASH_CHIP_LIST += SIMU
endif
endif
BAD_FLASH_CHIP := $(filter-out $(VALID_FLASH_CHIP_LIST),$(FLASH_CHIP_LIST))
ifneq ($(BAD_FLASH_CHIP),)
$(error Invalid FLASH_CHIP: $(BAD_FLASH_CHIP))
endif

ifneq ($(NANDFLASH_CHIP),)
export NANDFLASH_CHIP_LIST := $(subst $(comma),$(space),$(NANDFLASH_CHIP))
endif

ifeq ($(WATCHER_DOG),1)
KBUILD_CPPFLAGS += -D__WATCHER_DOG_RESET__
endif

ifeq ($(OTA_BIN_COMPRESSED),1)
ifeq ($(FLASH_REMAP),1)
$(error OTA_BIN_COMPRESSED conflicts with FLASH_REMAP)
endif
KBUILD_CPPFLAGS += -DOTA_BIN_COMPRESSED
endif

export FAULT_DUMP ?= 1

export CODEC_POWER_DOWN ?= 1

NV_REC_DEV_VER ?= 2

ifeq ($(UTILS_ESHELL_EN),1)
export UTILS_ESHELL_EN
core-y += utils/eshell/
core-y += apps/app_eshell/
KBUILD_CPPFLAGS += -Iutils/eshell/
KBUILD_CPPFLAGS += -DUTILS_ESHELL_EN
export ESHELL_ON_TRACE ?= 1

ifeq ($(ESHELL_ON_TRACE),1)
KBUILD_CPPFLAGS += -DESHELL_ON_TRACE
else
export ESHELL_BAUDRATE ?= 1152000
KBUILD_CPPFLAGS += -DESHELL_BAUDRATE=$(ESHELL_BAUDRATE)
endif #ESHELL_ON_TRACE

export ESHELL_USB_CDC ?= 0
ifeq ($(ESHELL_USB_CDC),1)
KBUILD_CPPFLAGS += -DESHELL_USB_CDC -DDUMP_LOG_ENABLE
ifeq ($(PROGRAMMER),1)
KBUILD_CPPFLAGS += -DTRACE_TO_APP -DCRASH_DUMP_ENABLE
endif  #PROGRAMMER
endif  #ESHELL_USB_CDC
endif  #UTILS_ESHELL_EN

ifeq ($(NO_PWRKEY),1)
export NO_PWRKEY
endif

ifeq ($(NO_GROUPKEY),1)
export NO_GROUPKEY
endif

ifeq ($(NO_SLEEP),1)
export NO_SLEEP
endif

ifeq ($(CRASH_BOOT),1)
export CRASH_BOOT
endif

ifeq ($(USB_HIGH_SPEED),1)
export USB_HIGH_SPEED
endif

ifeq ($(AUDIO_CODEC_ASYNC_CLOSE),1)
export AUDIO_CODEC_ASYNC_CLOSE
endif

ifeq ($(CODEC_PLAY_BEFORE_CAPTURE),1)
# Enable the workaround for BEST1000 version C & earlier chips
export CODEC_PLAY_BEFORE_CAPTURE
endif

ifeq ($(AUDIO_INPUT_CAPLESSMODE),1)
export AUDIO_INPUT_CAPLESSMODE
endif

ifeq ($(AUDIO_INPUT_LARGEGAIN),1)
export AUDIO_INPUT_LARGEGAIN
endif

ifeq ($(AUDIO_INPUT_MONO),1)
export AUDIO_INPUT_MONO
endif

ifeq ($(AUDIO_OUTPUT_MONO),1)
export AUDIO_OUTPUT_MONO
endif

ifeq ($(AUDIO_OUTPUT_INVERT_RIGHT_CHANNEL),1)
export AUDIO_OUTPUT_INVERT_RIGHT_CHANNEL
endif

ifeq ($(AUDIO_OUTPUT_CALIB_GAIN_MISSMATCH),1)
export AUDIO_OUTPUT_CALIB_GAIN_MISSMATCH
endif

ifeq ($(CODEC_DAC_MULTI_VOLUME_TABLE),1)
export CODEC_DAC_MULTI_VOLUME_TABLE
endif

ifeq ($(AUDIO_OUTPUT_I2S_SW_GAIN),1)
export AUDIO_OUTPUT_I2S_SW_GAIN
endif

ifeq ($(AUDIO_OUTPUT_TDM_SW_GAIN),1)
export AUDIO_OUTPUT_TDM_SW_GAIN
endif

ifeq ($(AUDIO_OUTPUT_DAC2_SW_GAIN),1)
export AUDIO_OUTPUT_DAC2_SW_GAIN
endif

ifeq ($(AUDIO_OUTPUT_DAC3_SW_GAIN),1)
export AUDIO_OUTPUT_DAC3_SW_GAIN
endif

ifeq ($(AUDIO_OUTPUT_DAC4_SW_GAIN),1)
export AUDIO_OUTPUT_DAC4_SW_GAIN
endif

ifeq ($(AUDIO_OUTPUT_DAC2),1)
export AUDIO_OUTPUT_DAC2
endif

ifeq ($(AUDIO_OUTPUT_DAC3),1)
export AUDIO_OUTPUT_DAC3
endif

ifeq ($(AUDIO_OUTPUT_DAC4),1)
export AUDIO_OUTPUT_DAC4
endif

ifeq ($(DAC_CLASSG_ENABLE),1)
export DAC_CLASSG_ENABLE
endif

ifeq ($(HW_FIR_DSD_PROCESS),1)
export HW_FIR_DSD_PROCESS
endif

ifeq ($(HW_FIR_EQ_PROCESS),1)
export HW_FIR_EQ_PROCESS
endif

ifeq ($(IIR_EQ_PROCESS_LR_2CH),1)
export IIR_EQ_PROCESS_LR_2CH
KBUILD_CPPFLAGS += -D__IIR_EQ_PROCESS_LR_2CH__
# export HW_DAC_IIR_EQ_PROCESS := 1
endif

ifeq ($(HW_IIR_EQ_PROCESS),1)
export HW_IIR_EQ_PROCESS
endif

ifeq ($(HW_DAC_IIR_EQ_PROCESS),1)
export HW_DAC_IIR_EQ_PROCESS
endif

ifeq ($(A2DP_VIRTUAL_SURROUND),1)
export A2DP_VIRTUAL_SURROUND
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
KBUILD_CPPFLAGS += -D__VIRTUAL_SURROUND__
endif

ifeq ($(A2DP_VIRTUAL_SURROUND_HWFIR),1)
export A2DP_VIRTUAL_SURROUND_HWFIR
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
KBUILD_CPPFLAGS += -D__VIRTUAL_SURROUND_HWFIR__
endif

ifeq ($(A2DP_VIRTUAL_SURROUND_STEREO),1)
export A2DP_VIRTUAL_SURROUND_STEREO
export AUDIO_OUTPUT_SW_GAIN := 1
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC := 1
KBUILD_CPPFLAGS += -D__VIRTUAL_SURROUND_STEREO__
endif

ifeq ($(AUDIO_DRC),1)
export AUDIO_DRC
export AUDIO_OUTPUT_SW_GAIN ?= 1
# alsa need set to 0 in target for multi-instances
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC ?= 1
endif

ifeq ($(AUDIO_LIMITER),1)
export AUDIO_LIMITER
export AUDIO_OUTPUT_SW_GAIN ?= 1
# alsa need set to 0 in target for multi-instances
export AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC ?= 1
KBUILD_CPPFLAGS += -DAUDIO_LIMITER
endif

ifeq ($(AUDIO_REVERB),1)
export AUDIO_REVERB
endif

ifeq ($(HW_DAC_DRC),1)
export HW_DAC_DRC
endif

ifeq ($(HW_FIR_EQ_PROCESS_2CH),1)
export HW_FIR_EQ_PROCESS_2CH
KBUILD_CPPFLAGS += -D__HW_FIR_EQ_PROCESS_2CH__
endif

ifeq ($(AUDIO_PROCESS_STEREO_INPUT),1)
KBUILD_CPPFLAGS += -DAUDIO_PROCESS_STEREO_INPUT
# KBUILD_CPPFLAGS += -DAUDIO_PROCESS_STEREO_INPUT_DEBUG
endif

ifeq ($(BTH_SUBSYS_ONLY),1)
export AUDIO_PROCESS_ENABLE ?= 0
else
export AUDIO_PROCESS_ENABLE ?= 1
endif

ifeq ($(NO_ISPI),1)
KBUILD_CPPFLAGS += -DNO_ISPI
endif

ifeq ($(USER_SECURE_BOOT),1)
#export BOOT_LOADER_POST_INIT_HOOK := 1
core-y += utils/user_secure_boot/ \
          utils/secure_boot/

KBUILD_CPPFLAGS += -DUSER_SECURE_BOOT
endif

ifeq ($(ASSERT_SHOW_FILE_FUNC),1)
KBUILD_CPPFLAGS += -DASSERT_SHOW_FILE_FUNC
else
ifeq ($(ASSERT_SHOW_FILE),1)
KBUILD_CPPFLAGS += -DASSERT_SHOW_FILE
else
ifeq ($(ASSERT_SHOW_FUNC),1)
KBUILD_CPPFLAGS += -DASSERT_SHOW_FUNC
endif
endif
endif

ifeq ($(LARGE_SENS_RAM),1)
KBUILD_CPPFLAGS += -DLARGE_SENS_RAM
endif

ifeq ($(TWS),1)
LARGE_RAM ?= 1
endif
ifeq ($(LARGE_RAM),1)
ifeq ($(DSP_ENABLE), 1)
$(error LARGE_RAM conflicts with DSP_ENABLE)
endif
KBUILD_CPPFLAGS += -DLARGE_RAM
endif

ifeq ($(LARGE_DSP_RAM),1)
KBUILD_CPPFLAGS += -DLARGE_DSP_RAM
endif

ifeq ($(SMALL_RET_RAM),1)
KBUILD_CPPFLAGS += -DSMALL_RET_RAM
endif

ifeq ($(SIMPLE_TASK_SWITCH),1)
KBUILD_CPPFLAGS += -DSIMPLE_TASK_SWITCH
endif

ifeq ($(ALT_BOOT_FLASH),1)
KBUILD_CPPFLAGS += -DALT_BOOT_FLASH
endif

ifneq ($(FLASH_DUAL_CHIP),)
KBUILD_CPPFLAGS += -DFLASH_DUAL_CHIP=$(FLASH_DUAL_CHIP)
endif

ifeq ($(USB_AUDIO_APP),1)
ifneq ($(BTUSB_AUDIO_MODE),1)
export NO_OVERLAY ?= 1
endif
endif

ifeq ($(NO_OVERLAY),1)
KBUILD_CPPFLAGS += -DNO_OVERLAY
endif

ifeq ($(NO_SPEECH_ALGO_OVERLAY),1)
KBUILD_CPPFLAGS += -DNO_SPEECH_ALGO_OVERLAY
endif

ifeq ($(CALIB_SLOW_TIMER),1)
KBUILD_CPPFLAGS += -DCALIB_SLOW_TIMER
endif

ifneq ($(CHIP_SUBSYS),dsp)
export INT_LOCK_EXCEPTION ?= 1
endif

ifeq ($(INT_LOCK_EXCEPTION),1)
KBUILD_CPPFLAGS += -DINT_LOCK_EXCEPTION
endif

ifeq ($(USE_TRACE_ID),1)
export USE_TRACE_ID
KBUILD_CPPFLAGS += -DUSE_TRACE_ID
BT_LOGGER_SECTION ?= 1
TRACE_STR_SECTION ?= 1
ifeq ($(TRACE_STR_SECTION),1)
KBUILD_CPPFLAGS += -DTRACE_STR_SECTION
ifeq ($(RODATA_STR_IN_TRACE_STR_SECTION),1)
LDS_CPPFLAGS += -DRODATA_STR_IN_TRACE_STR_SECTION
endif
endif
export BT_LOGGER_SECTION ?= 0
ifeq ($(BT_LOGGER_SECTION),1)
KBUILD_CPPFLAGS += -DBT_LOGGER_SECTION
endif
endif

ifeq ($(ANC_APP),1)
export ANC_FF_ENABLED ?= 1
ifeq ($(ANC_FB_CHECK),1)
KBUILD_CPPFLAGS += -DANC_FB_CHECK
endif
ifeq ($(ANC_FF_CHECK),1)
KBUILD_CPPFLAGS += -DANC_FF_CHECK
endif
ifeq ($(ANC_TT_CHECK),1)
KBUILD_CPPFLAGS += -DANC_TT_CHECK
endif
ifeq ($(ANC_CALIB_WITH_GAIN),1)
KBUILD_CPPFLAGS += -DANC_CALIB_WITH_GAIN
endif
ifeq ($(ANC_CALIB_WITH_CFG),1)
KBUILD_CPPFLAGS += -DANC_CALIB_WITH_CFG
endif
ifneq ($(ANC_SET_GAIN_DELAY_LONG_MS),)
KBUILD_CPPFLAGS += -DANC_SET_GAIN_DELAY_LONG_MS=$(ANC_SET_GAIN_DELAY_LONG_MS)
endif
ifeq ($(ANC_IIR_DYNAMIC_RAMP_TIME),1)
KBUILD_CPPFLAGS += -DANC_IIR_DYNAMIC_RAMP_TIME
endif
endif

ifeq ($(PSAP_APP),1)
KBUILD_CPPFLAGS += -DPSAP_APP
# KBUILD_CPPFLAGS += -DPSAP_FORCE_STREAM_48K
endif

ifeq ($(AUDIO_PSAP_DEHOWLING_HW),1)
KBUILD_CPPFLAGS += -DAUDIO_PSAP_DEHOWLING_HW
endif

ifeq ($(AUDIO_ANC_SPKCALIB_HW),1)
KBUILD_CPPFLAGS += -DAUDIO_ANC_SPKCALIB_HW
endif

ifeq ($(AUDIO_PSAP_EQ_HW),1)
KBUILD_CPPFLAGS += -DAUDIO_PSAP_EQ_HW
endif

ifeq ($(AUD_PLL_DOUBLE),1)
KBUILD_CPPFLAGS += -DAUD_PLL_DOUBLE
endif

export ISO_USE_INTERSYS2 ?=0
ifeq ($(ISO_USE_INTERSYS2),1)
KBUILD_CPPFLAGS += -DISO_USE_INTERSYS2
endif

export BLE_USB_AUDIO_IS_HEADSET_ROLE ?= 0
ifeq ($(BLE_USB_AUDIO_IS_HEADSET_ROLE),1)
KBUILD_CPPFLAGS += -DBLE_USB_AUDIO_IS_HEADSET_ROLE
export IMAGE_FILE ?= $(T)_headset.elf
endif

export BLE_USB_AUDIO_IS_DONGLE_ROLE ?= 0
ifeq ($(BLE_USB_AUDIO_IS_DONGLE_ROLE),1)
KBUILD_CPPFLAGS += -DBLE_USB_AUDIO_IS_DONGLE_ROLE

export IMAGE_FILE ?= $(T)_dongle.elf
endif

ifeq ($(OPENAMP_ENABLE),1)
KBUILD_CPPFLAGS += -DOPENAMP_ENABLE
KBUILD_CPPFLAGS += -Iinclude/open-amp/

export OPENAMP_ECHO_EXAMPLE ?= 1
ifeq ($(OPENAMP_ECHO_EXAMPLE),1)
KBUILD_CPPFLAGS += -DOPENAMP_ECHO_EXAMPLE
endif
endif #OPENAMP_ENABLE

ifeq ($(CHIP),best1000)
ifeq ($(DUAL_AUX_MIC),1)
KBUILD_CPPFLAGS += -D_DUAL_AUX_MIC_
ifeq ($(AUDIO_INPUT_MONO),1)
$(error Invalid talk mic configuration)
endif
endif
endif # best1000

ifeq ($(CAPTURE_ANC_DATA),1)
KBUILD_CPPFLAGS += -DCAPTURE_ANC_DATA
endif

ifeq ($(AUDIO_ANC_TT_HW),1)
KBUILD_CPPFLAGS += -DAUDIO_ANC_TT_HW
endif

ifeq ($(AUDIO_ANC_FB_MC_HW),1)
KBUILD_CPPFLAGS += -DAUDIO_ANC_FB_MC_HW
endif

ifeq ($(AUDIO_ANC_FB_MC1_HW),1)
KBUILD_CPPFLAGS += -DAUDIO_ANC_FB_MC1_HW
endif

ifeq ($(PSAP_IIR_LINEAR_SMOOTH_MODE),1)
KBUILD_CPPFLAGS += -DPSAP_IIR_LINEAR_SMOOTH_MODE
endif

ifeq ($(AUDIO_ANC_FB_MC),1)
ifeq ($(AUDIO_RESAMPLE),1)
$(error AUDIO_ANC_FB_MC conflicts with AUDIO_RESAMPLE)
endif
KBUILD_CPPFLAGS += -DAUDIO_ANC_FB_MC
ifeq ($(ANC_FB_MC_96KHZ),1)
KBUILD_CPPFLAGS += -DANC_FB_MC_96KHZ
endif
endif

ifeq ($(ANC_NOISE_TRACKER),1)
export ANC_NOISE_TRACKER
ifeq ($(IBRT),1)
KBUILD_CPPFLAGS += -DANC_NOISE_TRACKER_CHANNEL_NUM=1
else
KBUILD_CPPFLAGS += -DANC_NOISE_TRACKER_CHANNEL_NUM=2
endif
endif

ifneq ($(PC_CMD_UART_ID),)
KBUILD_CPPFLAGS += -DPC_CMD_UART_ID=$(PC_CMD_UART_ID)
KBUILD_CPPFLAGS += -DAUDIO_EQ_TUNING
ifeq ($(HAL_CMD_FOR_AWE),1)
export HAL_CMD_FOR_AWE
KBUILD_CPPFLAGS += -DHAL_CMD_FOR_AWE
endif
endif

ifeq ($(AUDIO_WAVER_ENABLE),1)
export AUDIO_WAVER_ENABLE
KBUILD_CPPFLAGS += -DAUDIO_WAVER_ENABLE
KBUILD_CPPFLAGS += -DARM_ALL_FFT_TABLES
endif

ifeq ($(AUDIO_WAVER_ENABLE),1)
core-y += thirdparty/AWECore/
endif

ifeq ($(TOTA_EQ_TUNING),1)
export TOTA_EQ_TUNING
endif

ifeq ($(SPP_EQ_TUNING),1)
export SPP_EQ_TUNING
KBUILD_CPPFLAGS += -DSPP_EQ_TUNING
KBUILD_CPPFLAGS += -DSPP_DEBUG_TOOL
KBUILD_CPPFLAGS += -DAUDIO_EQ_TUNING
endif

ifeq ($(VOICE_DETECTOR_EN),1)
KBUILD_CPPFLAGS += -DVOICE_DETECTOR_EN
endif

ifeq ($(VOICE_DETECTOR_SENS_EN),1)
KBUILD_CPPFLAGS += -DVOICE_DETECTOR_SENS_EN
endif

ifneq ($(CODEC_VAD_CFG_BUF_SIZE),)
KBUILD_CPPFLAGS += -DCODEC_VAD_CFG_BUF_SIZE=$(CODEC_VAD_CFG_BUF_SIZE)
endif

ifeq ($(VAD_USE_SAR_ADC),1)
KBUILD_CPPFLAGS += -DVAD_USE_SAR_ADC
endif

ifeq ($(VAD_USE_RC),1)
KBUILD_CPPFLAGS += -DVAD_USE_RC
endif

ifeq ($(VAD_USE_8K_SAMPLE_RATE),1)
KBUILD_CPPFLAGS += -DVAD_USE_8K_SAMPLE_RATE
endif

ifeq ($(USB_ANC_MC_EQ_TUNING),1)
KBUILD_CPPFLAGS += -DUSB_ANC_MC_EQ_TUNING -DANC_PROD_TEST
endif

ifeq ($(MAX_DAC_OUTPUT),-60db)
MAX_DAC_OUTPUT_FLAGS := -DMAX_DAC_OUTPUT_M60DB
else
ifeq ($(MAX_DAC_OUTPUT),3.75mw)
MAX_DAC_OUTPUT_FLAGS := -DMAX_DAC_OUTPUT_3P75MW
else
ifeq ($(MAX_DAC_OUTPUT),5mw)
MAX_DAC_OUTPUT_FLAGS := -DMAX_DAC_OUTPUT_5MW
else
ifeq ($(MAX_DAC_OUTPUT),10mw)
MAX_DAC_OUTPUT_FLAGS := -DMAX_DAC_OUTPUT_10MW
else
ifneq ($(MAX_DAC_OUTPUT),30mw)
ifneq ($(MAX_DAC_OUTPUT),)
$(error Invalid MAX_DAC_OUTPUT value: $(MAX_DAC_OUTPUT) (MUST be one of: -60db 3.75mw 5mw 10mw 30mw))
endif
endif
endif
endif
endif
endif
export MAX_DAC_OUTPUT_FLAGS

export HAS_BT_SYNC ?= 0
ifeq ($(HAS_BT_SYNC),1)
KBUILD_CPPFLAGS += -D__BT_SYNC__
endif

ifeq ($(SINGLE_WIRE_UART_PMU),1)
KBUILD_CPPFLAGS += -DSINGLE_WIRE_UART_PMU
ifeq ($(UARTCOM_DYNAMIC_IOMUX_INDEX),1)
KBUILD_CPPFLAGS += -DUARTCOM_DYNAMIC_IOMUX_INDEX
endif
endif

ifeq ($(INTERSYS_RX_DMA_SPEEDUP),1)
LDS_CPPFLAGS += -DINTERSYS_RX_DMA_SPEEDUP
endif

ifeq ($(REPORT_EVENT_TO_CUSTOMIZED_UX),1)
KBUILD_CPPFLAGS += -D__REPORT_EVENT_TO_CUSTOMIZED_UX__
endif

export LIST_NUM ?= 7
ifeq ($(AOB_MOBILE_ENABLED),1)
LIST_NUM := $(LIST_NUM)+1
endif

ifeq ($(BLE_WALKIE_TALKIE),1)
LIST_NUM := $(LIST_NUM)+2
endif

ifeq ($(MTEST_BUILTIN),1)
KBUILD_CPPFLAGS += -DMTEST_BUILTIN
endif

#capsensor
ifeq ($(CAPSENSOR_ENABLE),1)
KBUILD_CPPFLAGS += -DCAPSENSOR_ENABLE
#CHIP_CAPSENSOR_VER:0 =>1501/1501p/1502x
#CHIP_CAPSENSOR_VER:1 =>1805
#CHIP_CAPSENSOR_VER:2 =>1809
#CHIP_CAPSENSOR_VER:3 =>1306
#CHIP_CAPSENSOR_VER:4 =>1503
CHIP_CAPSENSOR_VER ?= 0
ifneq ($(CHIP_CAPSENSOR_VER),)
KBUILD_CPPFLAGS += -DCHIP_CAPSENSOR_VER=$(CHIP_CAPSENSOR_VER)
endif
ifeq ($(CAPSENSOR_SLIDE),1)
KBUILD_CFLAGS += -DCAPSENSOR_SLIDE
endif
ifeq ($(CAPSENSOR_SPP_SERVER), 1)
KBUILD_CPPFLAGS += -DCAPSENSOR_SPP_SERVER
endif
ifeq ($(CAP_CHNL_BONDING_WITH_GPIO),1)
KBUILD_CPPFLAGS += -DCAP_CHNL_BONDING_WITH_GPIO
endif
ifeq ($(CAPSENSOR_USE_RC),1)
KBUILD_CPPFLAGS += -DCAPSENSOR_USE_RC
endif
endif

ifeq ($(PRESSURE_ENABLE),1)
KBUILD_CPPFLAGS += -DPRESSURE_ENABLE
endif

ifeq ($(MTP_ENABLE),1)
export AOS_FS_ENABLE := 1
core-y += services/usb/usb_dev/mtp/
endif

ifeq ($(USB_MSD_ENABLE),1)
core-y += services/usb/usb_dev/msd/
endif

ifeq ($(USBHOST_MASS_ENABLE),1)
export AOS_FS_ENABLE := 1
core-y += services/usb/usb_host/msd/
endif

ifeq ($(AOS_FS_ENABLE),1)
KBUILD_CPPFLAGS += -DAOS_FS_ENABLE -Iservices/fs
core-y += services/fs/
endif

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# Put customized features above
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

# vvvvvvvvvvvvvvvvvvvvvvvvvvvvv
# Obsoleted features
# ^^^^^^^^^^^^^^^^^^^^^^^^^^^^^
OBSOLETED_FEATURE_LIST := EQ_PROCESS RB_CODEC AUDIO_EQ_PROCESS MEDIA_PLAYER_RBCODEC CORE_PD_SUBSYS_PU
USED_OBSOLETED_FEATURE := $(strip $(foreach f,$(OBSOLETED_FEATURE_LIST),$(if $(filter-out undefined,$(flavor $f)),$f)))
ifneq ($(USED_OBSOLETED_FEATURE),)
$(error Obsoleted features: $(USED_OBSOLETED_FEATURE))
endif

# -------------------------------------------
# Size and LDS macros
# -------------------------------------------

ifneq ($(ROM_SIZE),)
KBUILD_CPPFLAGS += -DROM_SIZE=$(ROM_SIZE)
endif

ifneq ($(RAM_SIZE),)
KBUILD_CPPFLAGS += -DRAM_SIZE=$(RAM_SIZE)
endif

ifneq ($(BT_RAMRUN_SIZE),)
KBUILD_CPPFLAGS += -DBT_RAMRUN_SIZE=$(BT_RAMRUN_SIZE)
endif

ifneq ($(BT_RAMRUN_BASE),)
KBUILD_CPPFLAGS += -DBT_RAMRUN_BASE=$(BT_RAMRUN_BASE)
endif

ifneq ($(RAMCP_SIZE),)
KBUILD_CPPFLAGS += -DRAMCP_SIZE=$(RAMCP_SIZE)
endif

ifneq ($(RAMCP_BASE),)
KBUILD_CPPFLAGS += -DRAMCP_BASE=$(RAMCP_BASE)
endif

ifneq ($(RAMCPX_SIZE),)
KBUILD_CPPFLAGS += -DRAMCPX_SIZE=$(RAMCPX_SIZE)
endif

ifneq ($(RAMCPX_BASE),)
KBUILD_CPPFLAGS += -DRAMCPX_BASE=$(RAMCPX_BASE)
endif

ifneq ($(SENS_RAMCP_TOP),)
KBUILD_CPPFLAGS += -DSENS_RAMCP_TOP=$(SENS_RAMCP_TOP)
endif

ifneq ($(DSP_RAM_SIZE),)
KBUILD_CPPFLAGS += -DDSP_RAM_SIZE=$(DSP_RAM_SIZE)
endif

export FLASH_SIZE ?= 0x100000
KBUILD_CPPFLAGS += -DFLASH_SIZE=$(FLASH_SIZE)

ifeq ($(FLASH_DUAL_CHIP),1)
FLASH_SECTOR_SIZE := 0x2000
else
FLASH_SECTOR_SIZE := 0x1000
endif

ifneq ($(filter 1,$(CHIP_HAS_PSRAM) $(CHIP_HAS_APSRAM)),)
export APSRAM_ENABLE ?= 0
export PSRAM_ENABLE ?= 0

ifeq ($(APSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DAPSRAM_ENABLE
BOOT_CODE_IN_RAM ?= 1
ifeq ($(APSRAM_SIZE),)
export APSRAM_USE_PSRAM_CFG := 1
endif
export APSRAM_SPEED ?= 400
export APSRAM_SIZE ?= 0x2000000
ifeq ($(APSRAM_USE_PSRAM_CFG),1)
KBUILD_CPPFLAGS += -DAPSRAM_USE_PSRAM_CFG
ifneq ($(PSRAM_DEBUG),)
export APSRAM_DEBUG ?= $(PSRAM_DEBUG)
endif
PSRAM_ENABLE := 1
export PSRAM_SPEED ?= $(APSRAM_SPEED)
export PSRAM_SIZE ?= $(APSRAM_SIZE)
else # !APSRAM_USE_PSRAM_CFG
KBUILD_CPPFLAGS += -DAPSRAM_SIZE=$(APSRAM_SIZE)
ifneq ($(APSRAM_REGION_OFFSET),)
LDS_CPPFLAGS += -DAPSRAM_REGION_OFFSET=$(APSRAM_REGION_OFFSET)
endif
ifneq ($(APSRAM_REGION_SIZE),)
LDS_CPPFLAGS += -DAPSRAM_REGION_SIZE=$(APSRAM_REGION_SIZE)
endif
endif # !APSRAM_USE_PSRAM_CFG
ifeq ($(AP_APSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DAP_APSRAM_ENABLE
endif
endif # APSRAM_ENABLE

ifeq ($(PSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DPSRAM_ENABLE
BOOT_CODE_IN_RAM ?= 1
export PSRAM_SPEED ?= 200
export PSRAM_SIZE ?= 0x400000
KBUILD_CPPFLAGS += -DPSRAM_SIZE=$(PSRAM_SIZE)
ifneq ($(PSRAM_REGION_OFFSET),)
LDS_CPPFLAGS += -DPSRAM_REGION_OFFSET=$(PSRAM_REGION_OFFSET)
endif
ifneq ($(PSRAM_REGION_SIZE),)
LDS_CPPFLAGS += -DPSRAM_REGION_SIZE=$(PSRAM_REGION_SIZE)
endif
endif # PSRAM_ENABLE
endif # CHIP_HAS_PSRAM || CHIP_HAS_APSRAM
ifeq ($(CHIP_HAS_PSRAMUHS),1)
export PSRAMUHS_ENABLE ?= 0
export PSRAMUHS_SPEED ?= 1000
#400:400M, 600:600M, 800:800M, 900:900M, 1000:1000M, 1066:1066M
ifeq ($(PSRAMUHS_DUAL_8BIT), 1)
export PSRAMUHS_SIZE ?= 0x1000000
ifeq ($(PSRAMUHS_DUAL_SWITCH), 1)
$(error PSRAMUHS_DUAL_8BIT conflicts with PSRAMUHS_DUAL_SWITCH)
endif
endif
export PSRAMUHS_SIZE ?= 0x800000
ifneq ($(PSRAMUHS_SIZE),)
KBUILD_CPPFLAGS += -DPSRAMUHS_SIZE=$(PSRAMUHS_SIZE)
endif
endif

ifeq ($(CHIP_HAS_DDR),1)
export DDRPLL_MHZ ?= 400
endif

# NOTE: This size cannot be changed so that audio section address is fixed.
#       This rule can be removed once audio tool can set audio section address dynamically.

FACTORY_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)

# NOTE: This size cannot be changed so that audio section address is fixed.
#       This rule can be removed once audio tool can set audio section address dynamically.
RESERVED_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
ifeq ($(CHIP), best1501simu)
ifeq ($(ASIC_SIMU),1)
RESERVED_SECTION_SIZE := 0x32000
endif
endif

ifeq ($(AOS_FS_ENABLE),1)
ifeq ($(FS_DEMO),1)
FLASH_FS_SECTION_SIZE ?= 0x2000
KBUILD_CPPFLAGS += -DNORFLASH_FS_SIZE=$(FLASH_FS_SECTION_SIZE)
KBUILD_CPPFLAGS += -DFS_DEMO
core-y += apps/fs/
else
FLASH_FS_SECTION_SIZE ?= 0
endif
endif

ifeq ($(AUDIO_SECTION_ENABLE),1)
KBUILD_CPPFLAGS += -DAUDIO_SECTION_ENABLE
# depend on length of (AUDIO + SPEECH) in aud_section.c
AUD_SECTION_SIZE ?= 0x8000
else
AUD_SECTION_SIZE ?= 0
endif

ifeq ($(ANC_CFG_FROM_BIN),1)
KBUILD_CPPFLAGS += -DANC_CFG_FROM_BIN
endif

ifeq ($(ANC_APP),1)
ANC_SECTION_SIZE ?= 0x10000
KBUILD_CPPFLAGS += -DANC_SECTION_SIZE=$(ANC_SECTION_SIZE)
else
ANC_SECTION_SIZE ?= 0
endif

AUD_SECTION_SIZE := $(shell printf "0x%X" $$(( $(AUD_SECTION_SIZE) + $(ANC_SECTION_SIZE) )))

USERDATA_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)

CUSTOM_PARAMETER_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)

ifeq ($(ENABLE_CALCU_CPU_FREQ_LOG),1)
export ENABLE_CALCU_CPU_FREQ_LOG
endif

ifeq ($(TOTA_CRASH_DUMP_TOOL_ENABLE),1)
export TOTA := 1
CRASH_DUMP_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
LOG_DUMP_SECTION_SIZE ?= 0x28000
#export DUMP_CRASH_LOG := 1
KBUILD_CPPFLAGS += -DTOTA_CRASH_DUMP_TOOL_ENABLE
endif

ifeq ($(DUMP_CRASH_LOG),1)
CRASH_DUMP_SECTION_SIZE ?= 0x4000
KBUILD_CPPFLAGS += -DDUMP_CRASH_LOG
else
CRASH_DUMP_SECTION_SIZE ?= 0
endif

export HEADFRAME_CHECK_BEFORE_TRIGGER ?= 0
ifeq ($(HEADFRAME_CHECK_BEFORE_TRIGGER),1)
KBUILD_CPPFLAGS += -DHEADFRAME_CHECK_BEFORE_TRIGGER
endif

ifeq ($(A2DP_LHDC_ON),1)
LHDC_LICENSE_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
else
LHDC_LICENSE_SECTION_SIZE ?= 0
endif

ifeq ($(A2DP_LHDCV5_ON),1)
LHDC_LICENSE_SECTION_SIZE := $(FLASH_SECTOR_SIZE)
endif

export DUMP_LOG_ENABLE ?= 0
ifeq ($(DUMP_LOG_ENABLE),1)
ifeq ($(FLASH_SIZE),0x40000) # 2M bits
LOG_DUMP_SECTION_SIZE ?= 0x4000
endif
ifeq ($(FLASH_SIZE),0x80000) # 4M bits
LOG_DUMP_SECTION_SIZE ?= 0x8000
endif
ifeq ($(FLASH_SIZE),0x100000) # 8M bits
LOG_DUMP_SECTION_SIZE ?= 0x10000
endif
ifeq ($(FLASH_SIZE),0x200000) # 16M bits
LOG_DUMP_SECTION_SIZE ?= 0x80000
endif
ifeq ($(FLASH_SIZE),0x400000) # 32M bits
LOG_DUMP_SECTION_SIZE ?= 0x200000
endif
ifeq ($(FLASH_SIZE),0x800000) # 64M bits
LOG_DUMP_SECTION_SIZE ?= 0x200000
endif
ifeq ($(FLASH_SIZE),0x1000000) # 128M bits
LOG_DUMP_SECTION_SIZE ?= 0x200000
endif
ifeq ($(FLASH_SIZE),0x2000000) # 256M bits
LOG_DUMP_SECTION_SIZE ?= 0x800000
endif
KBUILD_CPPFLAGS += -DDUMP_LOG_ENABLE
endif

LOG_DUMP_SECTION_SIZE ?= 0

ifeq ($(OTA_ENABLE),1)
OTA_UPGRADE_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
else
OTA_UPGRADE_SECTION_SIZE ?= 0
endif

export RAM_DUMP_TO_FLASH ?= 0

ifeq ($(RAM_DUMP_TO_FLASH),1)
RAM_DUMP_SECTION_SIZE ?= 0x100000
BT_CONTROLLER_RAM_DUMP_SECTION_SIZE ?= 0x18000
KBUILD_CPPFLAGS += -DRAM_DUMP_TO_FLASH
else
RAM_DUMP_SECTION_SIZE ?= 0
BT_CONTROLLER_RAM_DUMP_SECTION_SIZE ?= 0
endif

ifeq ($(CORE_DUMP_TO_FLASH),1)
CORE_DUMP_SECTION_SIZE ?= 0x100000
KBUILD_CPPFLAGS += -DCORE_DUMP_TO_FLASH
else
CORE_DUMP_SECTION_SIZE ?= 0
endif

ifeq ($(GSOUND_HOTWORD_ENABLE),1)
# used to store hotword model, currently 54KB * 3
# this value is used in link file
ifeq ($(MODEL_FILE_EMBEDED), 1)
HOTWORD_SECTION_SIZE ?= 0x0
else
HOTWORD_SECTION_SIZE ?= 0x27000
endif
else
HOTWORD_SECTION_SIZE ?= 0x0
endif
KBUILD_CPPFLAGS += -DHOTWORD_SECTION_SIZE=$(HOTWORD_SECTION_SIZE)

ifeq ($(PROMPT_IN_FLASH),1)
# 300K for prompt package
PROMPT_SECTION_SIZE ?= 0x4C000
else
PROMPT_SECTION_SIZE ?= 0x0
endif

ifeq ($(COMBO_CUSBIN_IN_FLASH),1)
export COMBO_CUSBIN_IN_FLASH
COMBO_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
else
COMBO_SECTION_SIZE ?= 0
endif

export LDS_SECTION_FLAGS := \
	-DCOMBO_SECTION_SIZE=$(COMBO_SECTION_SIZE) \
	-DPROMPT_SECTION_SIZE=$(PROMPT_SECTION_SIZE) \
	-DHOTWORD_SECTION_SIZE=$(HOTWORD_SECTION_SIZE) \
	-DCORE_DUMP_SECTION_SIZE=$(CORE_DUMP_SECTION_SIZE) \
	-DOTA_UPGRADE_SECTION_SIZE=$(OTA_UPGRADE_SECTION_SIZE) \
	-DLOG_DUMP_SECTION_SIZE=$(LOG_DUMP_SECTION_SIZE) \
	-DCRASH_DUMP_SECTION_SIZE=$(CRASH_DUMP_SECTION_SIZE) \
	-DCUSTOM_PARAMETER_SECTION_SIZE=$(CUSTOM_PARAMETER_SECTION_SIZE) \
	-DLHDC_LICENSE_SECTION_SIZE=$(LHDC_LICENSE_SECTION_SIZE) \
	-DUSERDATA_SECTION_SIZE=$(USERDATA_SECTION_SIZE) \
	-DAUD_SECTION_SIZE=$(AUD_SECTION_SIZE) \
	-DRESERVED_SECTION_SIZE=$(RESERVED_SECTION_SIZE) \
	-DFACTORY_SECTION_SIZE=$(FACTORY_SECTION_SIZE) \
	-DRAM_DUMP_SECTION_SIZE=$(RAM_DUMP_SECTION_SIZE) \
	-DBT_CONTROLLER_RAM_DUMP_SECTION_SIZE=$(BT_CONTROLLER_RAM_DUMP_SECTION_SIZE) \
	-DWIFI_USERDATA_SECTION_SIZE=$(WIFI_USERDATA_SECTION_SIZE) \
	-DFINDMY_INFO_SECTION_SIZE=$(FINDMY_INFO_SECTION_SIZE) \
	-DFLASH_FS_SECTION_SIZE=$(FLASH_FS_SECTION_SIZE)

ifeq ($(USE_MULTI_FLASH),1)
FLASH1_CALIB_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
endif

ifneq ($(FLASH1_CALIB_SECTION_SIZE),)
LDS_SECTION_FLAGS += -DFLASH1_CALIB_SECTION_SIZE=$(FLASH1_CALIB_SECTION_SIZE)
KBUILD_CPPFLAGS += -DFLASH1_CALIB_SECTION_SIZE=$(FLASH1_CALIB_SECTION_SIZE)
endif

ifneq ($(FILE_SYSTEM_SECTION_SIZE),)
LDS_SECTION_FLAGS += -DFILE_SYSTEM_SECTION_SIZE=$(FILE_SYSTEM_SECTION_SIZE)
endif

ifneq ($(PERSIST_DATA_SECTION_SIZE),)
LDS_SECTION_FLAGS += -DPERSIST_DATA_SECTION_SIZE=$(PERSIST_DATA_SECTION_SIZE)
endif

ifneq ($(OTA_BOOT_OFFSET),)
export OTA_BOOT_OFFSET
LDS_SECTION_FLAGS += -DOTA_BOOT_OFFSET=$(OTA_BOOT_OFFSET)
endif

ifneq ($(OTA_BOOT_SIZE),)
export OTA_BOOT_SIZE
LDS_SECTION_FLAGS += -DOTA_BOOT_SIZE=$(OTA_BOOT_SIZE)
endif

ifneq ($(OTA_BOOT_INFO_OFFSET),)
export OTA_BOOT_INFO_OFFSET
LDS_SECTION_FLAGS += -DOTA_BOOT_INFO_OFFSET=$(OTA_BOOT_INFO_OFFSET)
OTA_BOOT_INFO_SECTION_SIZE ?= $(FLASH_SECTOR_SIZE)
LDS_SECTION_FLAGS += -DOTA_BOOT_INFO_SECTION_SIZE=$(OTA_BOOT_INFO_SECTION_SIZE)
endif

ifneq ($(OTA_CODE_OFFSET),)
export OTA_CODE_OFFSET
LDS_SECTION_FLAGS += -DOTA_CODE_OFFSET=$(OTA_CODE_OFFSET)
endif

ifneq ($(OTA_REMAP_OFFSET),)
export OTA_REMAP_OFFSET
LDS_SECTION_FLAGS += -DOTA_REMAP_OFFSET=$(OTA_REMAP_OFFSET)
ifeq ($(OTA_CODE_OFFSET),)
$(error OTA_CODE_OFFSET should be set along with OTA_REMAP_OFFSET)
endif
endif

ifeq ($(FLASH_REMAP),1)
export FLASH_REMAP
ifneq ($(PROGRAMMER),1)
ifeq ($(OTA_REMAP_OFFSET),)
$(error OTA_REMAP_OFFSET should be set along with FLASH_REMAP)
endif
endif
endif

ifneq ($(FLASH_REGION_SIZE),)
LDS_SECTION_FLAGS += -DFLASH_REGION_SIZE=$(FLASH_REGION_SIZE)
endif

ifneq ($(FLASH1_REGION_SIZE),)
LDS_SECTION_FLAGS += -DFLASH1_REGION_SIZE=$(FLASH1_REGION_SIZE)
endif

ifneq ($(FLASH_IMAGE_SIZE),)
LDS_SECTION_FLAGS += -DFLASH_IMAGE_SIZE=$(FLASH_IMAGE_SIZE)
endif

LDS_CPPFLAGS += $(LDS_SECTION_FLAGS)

LDS_CPPFLAGS += \
	-DLINKER_SCRIPT \
	-Iplatform/hal

ifneq ($(HEAP_SECTION_SIZE),)
LDS_CPPFLAGS += -DHEAP_SECTION_SIZE=$(HEAP_SECTION_SIZE)
endif

ifneq ($(STACK_SECTION_SIZE),)
LDS_CPPFLAGS += -DSTACK_SECTION_SIZE=$(STACK_SECTION_SIZE)
endif

ifneq ($(CP_STACK_SECTION_SIZE),)
LDS_CPPFLAGS += -DCP_STACK_SECTION_SIZE=$(CP_STACK_SECTION_SIZE)
endif

ifneq ($(FAST_XRAM_SECTION_SIZE),)
LDS_CPPFLAGS += -DFAST_XRAM_SECTION_SIZE=$(FAST_XRAM_SECTION_SIZE)
endif

ifeq ($(PSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DPSRAM_ENABLE
BOOT_CODE_IN_RAM ?= 1
endif

ifeq ($(PSRAMUHS_ENABLE),1)
KBUILD_CPPFLAGS += -DPSRAMUHS_ENABLE
BOOT_CODE_IN_RAM ?= 1
endif

ifeq ($(NO_SUBSYS_RAM),1)
KBUILD_CPPFLAGS += -DNO_SUBSYS_RAM
endif

ifeq ($(BOOT_CODE_IN_RAM),1)
LDS_CPPFLAGS += -DBOOT_CODE_IN_RAM
endif
ifeq ($(TRACE_CODE_IN_RAM),1)
LDS_CPPFLAGS += -DTRACE_CODE_IN_RAM
endif

ifeq ($(GSOUND_HOTWORD_EXTERNAL),1)
LDS_CPPFLAGS += -DGSOUND_HOTWORD_EXTERNAL
endif

ifeq ($(MEM_POOL_IN_CP_RAM),1)
LDS_CPPFLAGS += -DMEM_POOL_IN_CP_RAM
endif

ifneq ($(MIN_BURN_BUFFER_SIZE),)
LDS_CPPFLAGS += -DMIN_BURN_BUFFER_SIZE=$(MIN_BURN_BUFFER_SIZE)
endif

ifeq ($(PROGRAMMER_LOAD_SIMU),1)
LDS_CPPFLAGS += -DPROGRAMMER_LOAD_SIMU
endif

ifeq ($(ROM_IN_FLASH),1)
LDS_CPPFLAGS += -DROM_IN_FLASH
endif

ifeq ($(RB_CODEC),1)
LDS_CPPFLAGS += -DRB_CODEC
endif

ifneq ($(SLAVE_BIN_FLASH_OFFSET),)
export SLAVE_BIN_FLASH_OFFSET
LDS_CPPFLAGS += -DSLAVE_BIN_FLASH_OFFSET=$(SLAVE_BIN_FLASH_OFFSET)
endif

ifneq ($(DATA_BUF_START),)
LDS_CPPFLAGS += -DDATA_BUF_START=$(DATA_BUF_START)
endif

ifeq ($(DEFAULT_CODE_IN_APSRAM),1)
LDS_CPPFLAGS += -DDEFAULT_CODE_IN_APSRAM
DEFAULT_DATA_IN_APSRAM ?= 1
export DEFAULT_BSS_IN_APSRAM ?= 1
endif

ifeq ($(DEFAULT_DATA_IN_APSRAM),1)
LDS_CPPFLAGS += -DDEFAULT_DATA_IN_APSRAM
endif

ifeq ($(DEFAULT_BSS_IN_APSRAM),1)
KBUILD_CPPFLAGS += -DDEFAULT_BSS_IN_APSRAM
endif

ifeq ($(APSRAM_HEAP_ONLY),1)
ifneq ($(filter 1,$(DEFAULT_CODE_IN_APSRAM) $(DEFAULT_DATA_IN_APSRAM) $(DEFAULT_BSS_IN_APSRAM)),)
$(error APSRAM_HEAP_ONLY conflicts with DEFAULT_CODE_IN_APSRAM/DEFAULT_DATA_IN_APSRAM/DEFAULT_BSS_IN_APSRAM)
endif
LDS_CPPFLAGS += -DAPSRAM_HEAP_ONLY
endif

ifeq ($(DEFAULT_CODE_IN_PSRAM),1)
LDS_CPPFLAGS += -DDEFAULT_CODE_IN_PSRAM
DEFAULT_DATA_IN_PSRAM ?= 1
export DEFAULT_BSS_IN_PSRAM ?= 1
endif

ifeq ($(DEFAULT_DATA_IN_PSRAM),1)
LDS_CPPFLAGS += -DDEFAULT_DATA_IN_PSRAM
endif

ifeq ($(DEFAULT_BSS_IN_PSRAM),1)
LDS_CPPFLAGS += -DDEFAULT_BSS_IN_PSRAM
endif

ifeq ($(PSRAM_HEAP_ONLY),1)
LDS_CPPFLAGS += -DPSRAM_HEAP_ONLY
endif

ifeq ($(SDIO_HOST_IN_RAM),1)
LDS_CPPFLAGS += -DSDIO_HOST_IN_RAM
endif

ifeq ($(OTA_BOOT_TO_DUAL_CHIP),1)
LDS_CPPFLAGS += -DOTA_BOOT_TO_DUAL_CHIP
endif

ifneq ($(CROSS_CORE_HEAP_SIZE),)
export CROSS_CORE_HEAP_SIZE
LDS_CPPFLAGS += -DCROSS_CORE_HEAP_SIZE=$(CROSS_CORE_HEAP_SIZE)
endif

ifeq ($(FINDMY_ENABLE),1)
core-y += utils/mbedtls/
endif

# -------------------------------------------
# General
# -------------------------------------------

ifeq ($(BECO),1)
KBUILD_CPPFLAGS += -DBECO
endif

ifeq ($(BECO_TEST),1)
export NN_LIB ?= 1
export DSP_LIB ?= 1
KBUILD_CPPFLAGS += -DBECO_TEST
endif

# bes nn folder
ifneq ($(filter 1 u55, $(BECO) $(NN_LIB) $(ETHOSU_ARCH)),)
export NN_ENABLE ?= 1
endif
CMSIS_NN_PATH := nn/cmsis-nn
CMSIS_DSP_PATH := platform/cmsis/DSP_Lib
BECO_PATH := nn/beco
export CMSIS_DSP_INCLUDE := -I$(CMSIS_DSP_PATH)/Include
export NN_INCLUDES := -I$(CMSIS_NN_PATH)/Include \
                      -I$(BECO_PATH)/Include \
                      $(CMSIS_DSP_INCLUDE)
export BECO_INCLUDES := -I$(BECO_PATH)/Include \
                       -I$(BECO_PATH)/Include/beco_dsp \
                       -I$(BECO_PATH)/Include/beco_nn

ifneq ($(NO_CONFIG),1)
core-y += config/
endif

# ifeq ($(SMF_ENABLE),1)
# core-y += multimedia/smf/
# endif

ifneq ($(NO_BOOT_STRUCT),1)
core-y += $(call add_if_exists,utils/boot_struct/)
endif

export DEFAULT_CFG_SRC ?= _default_cfg_src_

ifneq ($(wildcard $(srctree)/config/$(T)/tgt_hardware.h $(srctree)/config/$(T)/res/),)
KBUILD_CPPFLAGS += -Iconfig/$(T)
endif
KBUILD_CPPFLAGS += -Iconfig/$(DEFAULT_CFG_SRC)

KBUILD_CPPFLAGS += -Iinclude

CPU_EXT :=
ifeq ($(CPU_NO_DSP),1)
CPU_EXT := $(CPU_EXT)+nodsp
endif
ifneq ($(CHIP_HAS_FPU),1)
CPU_EXT := $(CPU_EXT)+nofp
endif

CPU_CFLAGS := -mthumb
ifeq ($(CPU),a7)
export A7_THUMB ?= 1
ifneq ($(A7_THUMB),1)
CPU_CFLAGS := -marm
endif
CPU_CFLAGS += -mcpu=cortex-a7
else ifeq ($(CPU),a55)
CPU_CFLAGS := -marm
CPU_CFLAGS += -mcpu=cortex-a55
else ifeq ($(CPU),m55)
ifeq ($(TOOLCHAIN),armclang)
KBUILD_CPPFLAGS += -D__ARM_ARCH_8M_MAIN__
# ARMCLANG will optimize more for -mcpu=cortex-m55 than for -march=armv8.1-m
CPU_CFLAGS += -mcpu=cortex-m55
else
# GAS can recognize armv8.1-m.main+mve but not cortex-m55
CPU_CFLAGS += -march=armv8.1-m.main+mve.fp+fp.dp
endif
else ifeq ($(CPU),m33)
CPU_CFLAGS += -mcpu=cortex-m33$(CPU_EXT)
else
CPU_CFLAGS += -mcpu=cortex-m4$(CPU_EXT)
endif

ifneq ($(filter m33 m55,$(CPU)),)
ifeq ($(ARM_CMSE),1)
export ARM_CMSE
CPU_CFLAGS += -mcmse
KBUILD_CPPFLAGS += -DARM_CMSE
endif
ifeq ($(ARM_CMNS),1)
export ARM_CMNS
export ARM_CMSE_TARGET ?= arm_cmse
KBUILD_CPPFLAGS += -DARM_CMNS
ifeq ($(LIBC_ROM),1)
$(error LIBC_ROM should be 0 when ARM_CMNS=1)
endif
export BOOT_LOADER_ENTRY_HOOK := 0
endif
endif

ifeq ($(CHIP_HAS_FPU),1)
ifeq ($(CPU),a7)
CPU_CFLAGS += -mfpu=neon-vfpv4
else ifeq ($(CPU),a55)
CPU_CFLAGS += -mfpu=auto
else ifeq ($(CPU),m33)
CPU_CFLAGS += -mfpu=fpv5-sp-d16
else ifeq ($(CPU),m55)
# For GCC version >= 9
ifneq ($(TOOLCHAIN),armclang)
CPU_CFLAGS += -mfpu=auto
endif
else
CPU_CFLAGS += -mfpu=fpv4-sp-d16
endif
ifeq ($(SOFT_FLOAT_ABI),1)
CPU_CFLAGS += -mfloat-abi=softfp
else
CPU_CFLAGS += -mfloat-abi=hard
endif
else # !CHIP_HAS_FPU
CPU_CFLAGS += -mfloat-abi=soft
endif # !CHIP_HAS_FPU

ifneq ($(CPU),a7)
ifneq ($(filter RTTHREAD RHINO,$(KERNEL)),)
CPU_CFLAGS += -Wa,-mimplicit-it=thumb
endif
endif

export UNALIGNED_ACCESS ?= 1
ifeq ($(UNALIGNED_ACCESS),1)
KBUILD_CPPFLAGS += -DUNALIGNED_ACCESS
else
CPU_CFLAGS += -mno-unaligned-access
endif

KBUILD_CPPFLAGS += $(CPU_CFLAGS) $(SPECS_CFLAGS)
LINK_CFLAGS += $(CPU_CFLAGS) $(SPECS_CFLAGS)
CFLAGS_IMAGE += $(CPU_CFLAGS) $(SPECS_CFLAGS)

ifneq ($(ALLOW_WARNING),1)
KBUILD_CPPFLAGS += -Werror
endif

ifeq ($(NO_STARTFILES), 1)
LIB_LDFLAGS += -nostartfiles
endif

ifeq ($(STACK_USAGE),1)
KBUILD_CPPFLAGS += -fstack-usage
endif

ifeq ($(PIE),1)
ifneq ($(NOSTD),1)
$(error PIE can only work when NOSTD=1)
endif
ifeq ($(LIBC_ROM),1)
$(error PIE can only work when LIBC_ROM=0)
endif
ifneq ($(TOOLCHAIN),armclang)
KBUILD_CPPFLAGS += -msingle-pic-base
endif
KBUILD_CPPFLAGS += -fPIE -fno-plt
# -pie option will generate .dynamic section
LDFLAGS += -pie
LDFLAGS += -z now
#LDFLAGS += -z relro
endif

ifeq ($(TOOLCHAIN),armclang)
ifeq ($(OMAX),1)
export LTO_CFLAGS := -Omax
export LTO_CPPFLAGS := -DLTO_OPTIMIZE
KBUILD_CFLAGS += $(LTO_CFLAGS)
KBUILD_CPPFLAGS += $(LTO_CPPFLAGS)
LDFLAGS += -Omax
else ifeq ($(LTO),1)
export LTO_CFLAGS := -flto
export LTO_CPPFLAGS := -DLTO_OPTIMIZE
KBUILD_CFLAGS += $(LTO_CFLAGS)
KBUILD_CPPFLAGS += $(LTO_CPPFLAGS)
LDFLAGS += --lto
endif
else # GCC
ifeq ($(LTO),1)
ifeq ($(NOSTD),1)
$(info )
$(info Note that libgcc will not be linked when both LTO=1 and NOSTD=1)
$(info )
endif
ifeq ($(NO_FAT_LTO_OBJ),1)
LTO_PLUGIN_PATH := $(shell arm-none-eabi-gcc --print-file-name=liblto_plugin.so)
AR := $(AR) --plugin=$(LTO_PLUGIN_PATH)
export LTO_CFLAGS := -flto --use-linker-plugin -fno-fat-lto-objects
else
export LTO_CFLAGS := -flto -ffat-lto-objects
endif
export LTO_CPPFLAGS := -DLTO_OPTIMIZE
KBUILD_CFLAGS += $(LTO_CFLAGS)
KBUILD_CPPFLAGS += $(LTO_CPPFLAGS)
CFLAGS_IMAGE += -flto --use-linker-plugin
endif
endif # GCC

ifeq ($(SAVE_TEMPS),1)
ifeq ($(TOOLCHAIN),armclang)
KBUILD_CFLAGS += -save-temps
else
KBUILD_CFLAGS += -save-temps=obj
CFLAGS_IMAGE += -save-temps=obj
endif
endif

# Save 100+ bytes by filling less alignment holes
# TODO: Array alignment?
#LDFLAGS += --sort-common --sort-section=alignment

ifeq ($(CTYPE_PTR_DEF),1)
ifeq ($(TOOLCHAIN),armclang)
$(error CTYPE_PTR_DEF is not supported in $(TOOLCHAIN))
else
LDFLAGS_IMAGE += --defsym __ctype_ptr__=0
endif
endif

# RC07 UX should USE_BASIC_THREADS = 0
export BT_SERVICE_ENABLE ?= 0
export USE_BASIC_THREADS ?= 0
ifeq ($(BT_SERVICE_ENABLE),0)
USE_BASIC_THREADS=0
else
ifeq ($(USE_BASIC_THREADS),1)
KBUILD_CPPFLAGS += -DUSE_BASIC_THREADS
endif
endif

export USE_OVERLAY_TXT_GAP ?= 0
ifeq ($(USE_OVERLAY_TXT_GAP), 1)
KBUILD_CPPFLAGS += -DUSE_OVERLAY_TXT_GAP
endif

export UNIFY_HEAP_ENABLED ?= 0
ifeq ($(UNIFY_HEAP_ENABLED),1)
KBUILD_CPPFLAGS += -DUNIFY_HEAP_ENABLED
endif

export BLE_WIFI ?= 0
ifeq ($(BLE_WIFI),1)
KBUILD_CPPFLAGS += -DBLE_WIFI
core-y += services/ble_wifi/
endif

export BLE_WIFI_SRV_ENABLED ?= 0
ifeq ($(BLE_WIFI_SRV_ENABLED),1)
KBUILD_CPPFLAGS += -DBLE_WIFI_SRV_ENABLED
endif

export MALINKER_SUPPORT ?= 0
ifeq ($(MALINKER_SUPPORT),1)
KBUILD_CPPFLAGS += -DMALINKER_SUPPORT
KBUILD_CPPFLAGS += -Inet/malinker/api
endif

export DUMP_LOG_TO_SPI_FLASH ?= 0
ifeq ($(DUMP_LOG_TO_SPI_FLASH),1)
KBUILD_CPPFLAGS += -DDUMP_LOG_TO_SPI_FLASH
endif

include config/lib.mk

include bthost/config.mk

#---------------------------------------------
# init-y
# core-y
#---------------------------------------------

init-y :=
# core-y :=

ifneq ($(NN_ENABLE),)
core-y += nn/
KBUILD_CPPFLAGS += -DNN_ENABLE
endif

ifeq ($(FIR_LMS_AEC_ENABLED),1)
KBUILD_CPPFLAGS += -DFIR_LMS_AEC_ENABLED
endif

#---------------------------------------------
# Do NOT add application specific macros here!
# Search above domains for:
# BLE / FULL_APP_PROJECT
#---------------------------------------------
