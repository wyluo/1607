
add_if_exists = $(foreach d,$(1),$(if $(wildcard $(srctree)/$(d)),$(d) ,))

# -------------------------------------------
# CHIP selection
# -------------------------------------------

export CHIP

ifneq (,)
else ifeq ($(CHIP),best1501simu)
KBUILD_CPPFLAGS += -DCHIP_BEST1501SIMU

export CHIP_SPI_VER := 6
export CHIP_GPIO_VER := 2
export PSC_GPIO_IRQ_CTRL := 1

CPU ?= hifi4
KBUILD_CPPFLAGS += -DCHIP_SUBSYS_DSP

else ifeq ($(CHIP),best1600)
KBUILD_CPPFLAGS += -DCHIP_BEST1600
ifeq ($(BTH_AS_MAIN_MCU),1)
KBUILD_CPPFLAGS += -DBTH_AS_MAIN_MCU
ifeq ($(BTH_USE_SYS_FLASH),1)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_FLASH
ifneq ($(FORCE_FLASH1_SLEEP),1)
BTH_USE_SYS_PERIPH := 1
endif
endif
else # !BTH_AS_MAIN_MCU
ifeq ($(SYS_USE_BTH_FLASH),1)
KBUILD_CPPFLAGS += -DSYS_USE_BTH_FLASH
endif
endif # !BTH_AS_MAIN_MCU
ifneq ($(filter 1 2 3,$(BTH_USE_SYS_GPIO)),)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_GPIO=$(BTH_USE_SYS_GPIO)
BTH_USE_SYS_PERIPH := 1
endif
ifeq ($(BTH_USE_SYS_PERIPH),1)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_PERIPH
endif

export CHIP_SPI_VER := 6
export CHIP_GPIO_VER := 2
export PSC_GPIO_IRQ_CTRL := 1

CPU := hifi4
KBUILD_CPPFLAGS += -DCHIP_SUBSYS_DSP

else ifeq ($(CHIP),best1605)
KBUILD_CPPFLAGS += -DCHIP_BEST1605
ifeq ($(BTH_AS_MAIN_MCU),1)
KBUILD_CPPFLAGS += -DBTH_AS_MAIN_MCU
ifeq ($(BTH_USE_SYS_FLASH),1)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_FLASH
ifneq ($(FORCE_FLASH1_SLEEP),1)
BTH_USE_SYS_PERIPH := 1
endif
endif
else # !BTH_AS_MAIN_MCU
ifeq ($(SYS_USE_BTH_FLASH),1)
KBUILD_CPPFLAGS += -DSYS_USE_BTH_FLASH
endif
endif # !BTH_AS_MAIN_MCU
ifeq ($(BTH_USE_SYS_PERIPH),1)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_PERIPH
endif

ifeq ($(APSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DAPSRAM_ENABLE
endif

export CHIP_SPI_VER := 7
export CHIP_GPIO_VER := 2
export PSC_GPIO_IRQ_CTRL := 1

CPU := hifi4
KBUILD_CPPFLAGS += -DCHIP_SUBSYS_DSP

else ifeq ($(CHIP),best1700)
KBUILD_CPPFLAGS += -DCHIP_BEST1700
ifeq ($(BTH_AS_MAIN_MCU),1)
KBUILD_CPPFLAGS += -DBTH_AS_MAIN_MCU
ifeq ($(BTH_USE_SYS_FLASH),1)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_FLASH
ifneq ($(FORCE_FLASH1_SLEEP),1)
BTH_USE_SYS_PERIPH := 1
endif
endif
else # !BTH_AS_MAIN_MCU
ifeq ($(SYS_USE_BTH_FLASH),1)
KBUILD_CPPFLAGS += -DSYS_USE_BTH_FLASH
endif
endif # !BTH_AS_MAIN_MCU
ifeq ($(BTH_USE_SYS_PERIPH),1)
KBUILD_CPPFLAGS += -DBTH_USE_SYS_PERIPH
endif

export CHIP_SPI_VER := 7
export CHIP_GPIO_VER := 2
export PSC_GPIO_IRQ_CTRL := 1

CPU := hifi4
KBUILD_CPPFLAGS += -DCHIP_SUBSYS_DSP

ifneq ($(filter 1 2,$(CHIP_DMA_CFG_IDX)),)
ifneq ($(BTH_USE_SYS_PERIPH),1)
$(error BTH_USE_SYS_PERIPH must be 1 when CHIP_DMA_CFG_IDX=1 or 2)
endif
endif

else ifeq ($(CHIP),best1702)
KBUILD_CPPFLAGS += -DCHIP_BEST1702
ifeq ($(M55C1_AS_MAIN_MCU),1)
KBUILD_CPPFLAGS += -DM55C1_AS_MAIN_MCU
endif

export CHIP_SPI_VER := 7
export CHIP_GPIO_VER := 2
export PSC_GPIO_IRQ_CTRL := 1

CPU := hifi5s
KBUILD_CPPFLAGS += -DCHIP_SUBSYS_DSP

else
$(error Invalid CHIP: $(CHIP))
endif

ifeq ($(CPU), hifi4)
WINDOW_VECTORS_OFFSET := 0
LEVEL2_INTERRUPT_VECTOR_OFFSET := 0x180
LEVEL3_INTERRUPT_VECTOR_OFFSET := 0x1C0
LEVEL4_INTERRUPT_VECTOR_OFFSET := 0x200
LEVEL5_INTERRUPT_VECTOR_OFFSET := 0x240
DEBUG_EXCEPTION_VECTOR_OFFSET := 0x240
NMI_EXCEPTION_VECTOR_OFFSET := 0x2C0
KERNEL_EXCEPTION_VECTOR_OFFSET := 0x300
USER_EXCEPTION_VECTOR_OFFSET := 0x340
DOUBLE_EXCEPTION_VECTOR_OFFSET := 0x380
else ifeq ($(CPU), hifi5s)
WINDOW_VECTORS_OFFSET := 0
LEVEL2_INTERRUPT_VECTOR_OFFSET := 0x17C
LEVEL3_INTERRUPT_VECTOR_OFFSET := 0x19C
LEVEL4_INTERRUPT_VECTOR_OFFSET := 0x1BC
DEBUG_EXCEPTION_VECTOR_OFFSET := 0x1BC
NMI_EXCEPTION_VECTOR_OFFSET := 0x1E0
KERNEL_EXCEPTION_VECTOR_OFFSET := 0x21C
USER_EXCEPTION_VECTOR_OFFSET := 0x23C
DOUBLE_EXCEPTION_VECTOR_OFFSET := 0x25C
endif

LDS_CPPFLAGS += -DWINDOW_VECTORS_OFFSET=$(WINDOW_VECTORS_OFFSET)
LDS_CPPFLAGS += -DLEVEL2_INTERRUPT_VECTOR_OFFSET=$(LEVEL2_INTERRUPT_VECTOR_OFFSET)
LDS_CPPFLAGS += -DLEVEL3_INTERRUPT_VECTOR_OFFSET=$(LEVEL3_INTERRUPT_VECTOR_OFFSET)
LDS_CPPFLAGS += -DLEVEL4_INTERRUPT_VECTOR_OFFSET=$(LEVEL4_INTERRUPT_VECTOR_OFFSET)
LDS_CPPFLAGS += -DDEBUG_EXCEPTION_VECTOR_OFFSET=$(DEBUG_EXCEPTION_VECTOR_OFFSET)
LDS_CPPFLAGS += -DNMI_EXCEPTION_VECTOR_OFFSET=$(NMI_EXCEPTION_VECTOR_OFFSET)
LDS_CPPFLAGS += -DKERNEL_EXCEPTION_VECTOR_OFFSET=$(KERNEL_EXCEPTION_VECTOR_OFFSET)
LDS_CPPFLAGS += -DUSER_EXCEPTION_VECTOR_OFFSET=$(USER_EXCEPTION_VECTOR_OFFSET)
LDS_CPPFLAGS += -DDOUBLE_EXCEPTION_VECTOR_OFFSET=$(DOUBLE_EXCEPTION_VECTOR_OFFSET)

ifneq ($(XTENSA_CORE),)
KBUILD_CFLAGS += -DXTENSA_CORE=$(XTENSA_CORE)
endif

ifeq ($(findstring _call0_abi,$(XTENSA_CORE)),_call0_abi)
KBUILD_CFLAGS += -mabi=call0
$(warning Using call0 abi may reduce performance)
endif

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

export SUPPORTED_XTENSA_CPUS := xtensa hifi4 hifi5s
export CPU

export NO_PWRKEY := 1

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

# -------------------------------------------
# Standard C library
# -------------------------------------------
export NUTTX_BUILD ?= 0

export NOSTD
export LIBC_ROM

ifeq ($(NOSTD),1)

ifeq ($(MBED),1)
$(error Invalid configuration: MBED needs standard C library support)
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

# SPECS_CFLAGS :=

LIB_LDFLAGS := $(filter-out -lstdc++ -lsupc++ -lm -lc -lgcc -lnosys -lperfmon,$(LIB_LDFLAGS))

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
$(info toolchain $(TOOLCHAIN))
endif

KBUILD_CPPFLAGS += -DNOSTD

else # NOSTD != 1

# ifneq ($(filter 1,$(LIBC_ROM) $(LIBC_OVERRIDE)),)
# core-y += utils/libc/
# endif

ifeq ($(TOOLCHAIN),armclang)
LIB_LDFLAGS := $(filter-out -lsupc++,$(LIB_LDFLAGS))
else
# SPECS_CFLAGS := --specs=nano.specs
LIB_LDFLAGS += -lperfmon
endif

endif # NOSTD != 1
KBUILD_CPPFLAGS += -Iinclude/

# -------------------------------------------
# RTOS library
# -------------------------------------------


export RTOS

ifeq ($(RTOS),1)

ifeq ($(CPU),m4)
KERNEL ?= RTX
else ifneq ($(filter $(CPU),$(SUPPORTED_XTENSA_CPUS)),)
KERNEL ?= FREERTOS
else
KERNEL ?= RTX5
ifeq ($(KERNEL),RTX)
$(error RTX doesn't support $(CPU))
endif
endif

export KERNEL

VALID_KERNEL_LIST := RTX RTX5 FREERTOS NUTTX RTTHREAD LITEOS_M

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


export CODEC_MORE ?= 0
ifeq ($(CODEC_MORE),1)
KBUILD_CPPFLAGS += -DCODEC_MORE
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

KBUILD_CPPFLAGS += -D__NO_STARTFILES__ -D__STARTUP_CLEAR_BSS
LIB_LDFLAGS += -nostartfiles
else #!rtx
ifeq ($(KERNEL),FREERTOS)
KBUILD_CPPFLAGS += \
    -Iinclude/rtos/freertos/ -Irtos/freertos/Source/portable/XCC/Xtensa -DFREERTOS
export OSTICK_USE_FAST_TIMER ?= 1
ifeq ($(CPU),m33)
KBUILD_CPPFLAGS += -Iinclude/rtos/freertos/ARM_CM33/
else ifneq ($(filter $(CPU),$(SUPPORTED_XTENSA_CPUS)),)
KBUILD_CPPFLAGS += -Iinclude/rtos/freertos/xtensa/ \
	-Irtos/freertos/Source/portable/XCC/Xtensa/
else
KBUILD_CPPFLAGS += -Iinclude/rtos/freertos/ARM_CM4F/
endif

endif #freertos
ifeq ($(KERNEL),LITEOS_M)
	export OSTICK_USE_FAST_TIMER ?= 1
    KBUILD_CPPFLAGS += -DCMSIS_OS_VER=2
    RTOS_NAME = $(shell echo $(KERNEL) | tr A-Z a-z)
    RTOS_INC_DIR += kal/cmsis kernel/include utils ./
    KBUILD_CPPFLAGS += $(addprefix -Irtos/liteos/$(RTOS_NAME)/,${RTOS_INC_DIR}) \
                        -Irtos/liteos/liteos_m/kal/cmsis
endif #LITEOS
endif #rtx

ifeq ($(TWS),1)
OS_TASKCNT ?= 12
OS_SCHEDULERSTKSIZE ?= 768
OS_IDLESTKSIZE ?= 512
else
OS_TASKCNT ?= 20
OS_SCHEDULERSTKSIZE ?= 512
OS_IDLESTKSIZE ?= 256
endif

ifeq ($(CPU),m33)
OS_CLOCK_NOMINAL ?= 16000
else
OS_CLOCK_NOMINAL ?= 32000
endif
OS_FIFOSZ ?= 24

export OS_TASKCNT
export OS_SCHEDULERSTKSIZE
export OS_IDLESTKSIZE
export OS_CLOCK_NOMINAL
export OS_FIFOSZ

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

endif # RTOS

# -------------------------------------------
# MBED library
# -------------------------------------------

# -------------------------------------------
# DEBUG functions
# -------------------------------------------

export DEBUG

ifneq ($(OPT_LEVEL),)
KBUILD_CFLAGS	+= -O$(OPT_LEVEL)
else
KBUILD_CFLAGS	+= -O2
endif

ifeq ($(DEBUG),1)

KBUILD_CPPFLAGS	+= -DDEBUG

export DEBUG_PORT ?= 1

# ifneq ($(NO_BUF_OVERFLOW_CHECK),1)
# KBUILD_CFLAGS  	+= -fstack-protector-strong
# endif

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


# -------------------------------------------
# PROGRAMMER functions
# -------------------------------------------


# -------------------------------------------
# ROM_UTILS functions
# -------------------------------------------


# -------------------------------------------
# NANDFLASH_BUILD functions
# -------------------------------------------


# -------------------------------------------
# Predefined common features
# -------------------------------------------

ifeq ($(OSC_26M_X4_AUD2BB),1)
export OSC_26M_X4_AUD2BB
export ANA_26M_X4_ENABLE ?= 1
export FLASH_LOW_SPEED ?= 0
endif

ifneq ($(FLASH_IMAGE_SIZE),)
KBUILD_CPPFLAGS += -DFLASH_IMAGE_SIZE=$(FLASH_IMAGE_SIZE)
endif

export FAULT_DUMP ?= 1

# -------------------------------------------
# BT features
# -------------------------------------------


# -------------------------------------------
# Multimedia features
# -------------------------------------------

export BES_MULTIMEDIA_INCLUDES = \
    -Imultimedia/inc \
    -Imultimedia/inc/smf \
    -Imultimedia/inc/smf/include

# -------------------------------------------
# MCPP features
# -------------------------------------------

ifneq ($(APP_MCPP_CLI),)
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI_$(APP_MCPP_CLI)
# export APP_RPC_ENABLE := 1

ifneq ($(APP_MCPP_SRV),)
KBUILD_CPPFLAGS += -DAPP_MCPP_SRV
endif

ifeq ($(MCPP_DSP_CORE),1)
KBUILD_CPPFLAGS += -DMCPP_DSP_CORE
endif

ifeq ($(APP_MCPP_BTH_HIFI),1)
KBUILD_CPPFLAGS += -DAPP_MCPP_BTH_HIFI
ifeq ($(APP_MCPP_BTH_HIFI_NO_RTOS),1)
KBUILD_CPPFLAGS += -DAPP_MCPP_BTH_HIFI_NO_RTOS
else
export APP_RPC_BTH_DSP_EN := 1
endif
endif

ifeq ($(APP_MCPP_M55_HIFI),1)
KBUILD_CPPFLAGS += -DAPP_MCPP_M55_HIFI
endif

MCPP_CLI_CORE_LIST = \
    BTH \
    M55

MCPP_SRV_CORE_LIST = \
    HIFI

MCPP_SRV_CO_CORE_LIST =

MCPP_CORE_MACRO = APP_MCPP_$(1)_$(2)
MCPP_CORE_MACRO_LIST := $(foreach core1,$(MCPP_CLI_CORE_LIST),\
    $(foreach core2,$(filter-out $(core1),$(MCPP_SRV_CORE_LIST)),\
        $(call MCPP_CORE_MACRO,$(core1),$(core2))))

export MCPP_CLI_SIMPLE_COMPILATION := 1
$(foreach core_marco, $(MCPP_CORE_MACRO_LIST),\
    $(if $(filter 1,$($(core_marco))), \
        $(eval export MCPP_CLI_SIMPLE_COMPILATION := 0)))

MCPP_CO_CORE_MACRO_LIST := $(foreach core1,$(MCPP_CLI_CORE_LIST),\
    $(foreach core2,$(filter-out $(core1),$(MCPP_SRV_CO_CORE_LIST)),\
        $(call MCPP_CORE_MACRO,$(core1),$(core2))))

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

ifeq ($(USE_TRACE_ID),1)
export USE_TRACE_ID
KBUILD_CPPFLAGS += -DUSE_TRACE_ID
TRACE_STR_SECTION ?= 1
ifeq ($(TRACE_STR_SECTION),1)
KBUILD_CPPFLAGS += -DTRACE_STR_SECTION
ifeq ($(RODATA_STR_IN_TRACE_STR_SECTION),1)
KBUILD_CPPFLAGS += -DRODATA_STR_IN_TRACE_STR_SECTION
endif
endif
endif

ifneq ($(filter 1, $(DUMP_LOG_ENABLE) $(DUMP_CRASH_LOG) $(RESUME_MUSIC_AFTER_CRASH_REBOOT) \
	$(RAM_DUMP_TO_FLASH) $(DUMP_FW_LOG_TO_DRIVER) $(ADB_ENABLE) $(SPP_TRACE)),)
export TRACE_TO_APP := 1
ifneq ($(filter 1, $(DUMP_LOG_ENABLE) $(DUMP_FW_LOG_TO_DRIVER) $(ADB_ENABLE) $(SPP_TRACE)),)
export TRACE_TO_APP_INIT_ON ?= 1
endif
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

export FLASH_SIZE ?= 0xFF000
KBUILD_CPPFLAGS += -DFLASH_SIZE=$(FLASH_SIZE)

ifneq ($(PSRAM_SIZE),)
KBUILD_CPPFLAGS += -DPSRAM_SIZE=$(PSRAM_SIZE)
endif

# -------------------------------------------
# Speech
# -------------------------------------------

ifeq ($(SPEECH_LIB),1)
export AEC_OUT_BUF_CHAN_NUM ?= 1
KBUILD_CPPFLAGS += -DAEC_OUT_BUF_CHAN_NUM=$(AEC_OUT_BUF_CHAN_NUM)
export NN_ENABLE ?= 1
export SPEECH_NS_HIFI ?= 1
KBUILD_CPPFLAGS += -DSPEECH_NS_HIFI
export USE_HIFI_NN_WAKEUP ?= 1
export WATCH_ALGO ?= 1
endif

ifeq ($(VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED
KBUILD_CPPFLAGS += -DVPU_WSD_STANDALONE_HIFI_DSP
export NN_VAD ?= 1
endif

ifeq ($(NN_VAD),1)
KBUILD_CPPFLAGS += -DNN_VAD -DUSE_HIFI
endif

# -------------------------------------------
# General
# -------------------------------------------

# ifneq ($(NO_CONFIG),1)
# core-y += config/
# endif

ifeq ($(NN_ENABLE),1)
ifeq ($(HIFI_DSP_LIB),1)
$(error NN_ENABLE and HIFI_DSP_LIB can not be defined simultaneously!)
endif # HIFI_DSP_LIB
KBUILD_CPPFLAGS += -DNN_ENABLE
service-y += nn/
ifeq ($(CPU), hifi4)
HIFI_LIB_DIR := hifi4
else
HIFI_LIB_DIR := hifi5
endif # CPU
export HIFI_LIB_PATH := nn/$(HIFI_LIB_DIR)
export HIFI_DSP_INCLUDE := -Inn/$(HIFI_LIB_DIR)/hifi-dsp/library/include \
                           -Inn/$(HIFI_LIB_DIR)/hifi-dsp/library/include_private
export HIFI_NN_INCLUDE := -Inn/$(HIFI_LIB_DIR)/hifi-nn/include \
                          -Inn/$(HIFI_LIB_DIR)/hifi-nn/include/nnlib \
                          -Inn/$(HIFI_LIB_DIR)/hifi-nn/algo/common/include \
                          -Inn/$(HIFI_LIB_DIR)/hifi-nn/algo/ndsp/$(HIFI_LIB_DIR)/include
endif # NN_ENABLE

ifneq ($(NO_BOOT_STRUCT),1)
core-y += $(call add_if_exists,utils/boot_struct/)
endif

export DEFAULT_CFG_SRC ?= _default_cfg_src_

ifneq ($(wildcard $(srctree)/config/$(T)/tgt_hardware.h $(srctree)/config/$(T)/res/),)
KBUILD_CPPFLAGS += -Iconfig/$(T)
endif

KBUILD_CPPFLAGS += -Iconfig/$(DEFAULT_CFG_SRC)

ifneq ($(ALLOW_WARNING),1)
KBUILD_CPPFLAGS += -Werror
endif

ifeq ($(STACK_USAGE),1)
KBUILD_CPPFLAGS += -fstack-usage
endif

ifeq ($(NO_ISPI),1)
KBUILD_CPPFLAGS += -DNO_ISPI
endif

ASSERT_SHOW_FILE_FUNC ?= 1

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

ifeq ($(OPENAMP_ENABLE),1)
KBUILD_CPPFLAGS += -DOPENAMP_ENABLE
KBUILD_CPPFLAGS += -Iinclude/open-amp/

# RPTUN ENABLE as default config
export OPENAMP_RPTUN ?= 1

-include $(srctree)/config/$(CHIP)/openamp_cfg.mk

core-y += services/openamp/
endif #OPENAMP_ENABLE

KBUILD_CPPFLAGS += $(CPU_CFLAGS)
LINK_CFLAGS += $(CPU_CFLAGS)
LINK_CFLAGS += -mlsp=../../scripts/lsp/hifi4_bes_asic

CFLAGS_IMAGE += $(CPU_CFLAGS)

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
    -Imultimedia/algorithms/inc/audio/process/audio_ramp \
    -Imultimedia/algorithms/inc/audio/process/sbcplc/include \
    -Imultimedia/algorithms/inc/audio/process/reverberator/include \
    -Imultimedia/algorithms/inc/audio/process/adp/include \
    -Imultimedia/algorithms/inc/audio/process/reverb/include \
    -Imultimedia/algorithms/inc/audio/process/floatlimiter/include \
    -Imultimedia/algorithms/inc/audio/process/dynamic_eq/include \
    -Imultimedia/algorithms/inc/audio/process/dynamic_boost/include \
    -Imultimedia/algorithms/inc/audio/process/common/include \
    -Imultimedia/algorithms/inc/audio/process/resample/coef/include \
    -Imultimedia/algorithms/inc/audio/process/bes_fir_filter/inc \
    -Imultimedia/algorithms/inc/audio/process/audio_down_mixer \
    -Imultimedia/algorithms/inc/audio/process/fir2iir/include \
    -Imultimedia/algorithms/inc/audio/process/adaptive_volume/inc \
    -Imultimedia/algorithms/inc/audio/process/virtual_surround_process/include \
    -Imultimedia/algorithms/inc/fm/inc \
    -Imultimedia/algorithms/inc/speech/inc