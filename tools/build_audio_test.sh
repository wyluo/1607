#!/bin/bash

help() {
    cat <<'EOF'
USAGE:
./tools/build_audio_test.sh <Chip> [clean] [release] ...

Supported chips (build family -> main core / available dsp cores):
    best1702 : m55c0 family (main=M55C0)   : m55c1 m55c2 m55c3 hifi
    best1607 : m55c0 family (main=M55C0)   : m55c1 m55c2        (no m55c3 / hifi core)
    best1605 : bth    family (main=BTH/M33): m55 hifi           (different main arch & build cmds)

e.g build   : ./tools/build_audio_test.sh best1702
              ./tools/build_audio_test.sh best1607 dspcore=m55c1
              ./tools/build_audio_test.sh best1605 dspcore=m55
e.g clean   : ./tools/build_audio_test.sh best1702 clean
e.g release : ./tools/build_audio_test.sh best1702 release
              ./tools/build_audio_test.sh best1702 release lib_alias=best1702/proj_x

clean     - Clean the history build files
release   - Release command. Turn on ALL features (mcpp/u55/psap/voice_assist):
            the dsp-side macros go to EVERY dsp core of the chip, the main side
            binds to dspcore= (default: the chip's primary dsp core). Clean
            lib/bes/<lib_alias> and rebuild libs (GEN_LIB=1) first, then build normally

dspcore=[m55c1|m55c2|m55c3|m55|hifi] - Select one dsp core (must exist on <Chip>)
mcpp_enable=1                    - Enable mcpp framework
u55_enable=[main|dsp]            - Enable u55 on ONE core only (main/dsp are family dependent;
                                   best1605 supports dsp on the m55 dsp core only)
psap_enable=1                    - Enable PSAP: app on main + algo on the dspcore (needs dspcore=)
psap_algo=[bes|thirdparty]       - PSAP algorithm (default thirdparty; hifi supports thirdparty only)
dma_cfg_idx=<n>                  - CHIP_DMA_CFG_IDX for the psap dma audio route
                                   (default: PSAP_DMA_CFG_IDX_<chip> from the capability table)
dma_cfg_idx_hifi=<n>             - CHIP_DMA_CFG_IDX of the hifi image; the hifi dma
                                   channel table is independent of dma_cfg_idx=
                                   (default: PSAP_DMA_CFG_IDX_HIFI_<chip>)
voice_assist_enable=1            - Enable voice_assist framework (apps/voice_assist + apps/anc_assist)
voice_assist_demo=[main|dsp]     - Enable voice_assist demo (main=on the main core, dsp=algo on the dspcore)
lib_alias=<path>                 - PROJECT_LIB_ALIAS_NAME: the <path> segment under
                                   BES_LIB_DIR=lib/bes/<path> passed to every
                                   build command (the path includes the chip
                                   dir, e.g. best1607/1607_12; default:
                                   LIB_ALIAS_<chip> from the capability table;
                                   an empty default = no BES_LIB_DIR)

Custom make macros (platform convention: the first letter decides):
    KEY=VALUE   - any UPPER-CASE-leading macro is passed through to the make
                  command(s) selected by the preceding extra= (default: all)
    extra=[main|dsp|all] - routing target of the upper-case macros; can appear
                  multiple times, each one re-targets the macros after it
                  (main = the ibrt main core, dsp = the selected dspcore,
                   all = every command; dsp needs dspcore=)
    BES_LIB_DIR is managed by the script (lib_alias=), passing it by hand fails
    Per-chip static macros can also be predefined in the capability table
    with EXTRA_MACROS_<chip> (always added to the main core)
e.g ./tools/build_audio_test.sh best1702 dspcore=m55c1 extra=main AUDIO_BUFFER_SIZE=90*1024
e.g ./tools/build_audio_test.sh best1605 dspcore=m55 extra=dsp MY_ALGO_CFG=1
e.g ./tools/build_audio_test.sh best1702 dspcore=m55c1 \
       extra=main AUDIO_BUFFER_SIZE=90*1024 extra=dsp MY_ALGO_CFG=1

EOF
}

clean() {
    echo "clean old build"
    rm -rf ./out ./hifi/out
}

################################### Chip capability table ###################################
# Per-chip differences. Add a new chip by appending one block here:
#   FAMILY_<chip>      : build family the chip belongs to
#                        ("m55c0": M55C0 main + cp_subsys* / hifi dsp cores
#                         "bth"  : BTH(M33) main + dsp_m55 / hifi dsp cores)
#   DSP_CORES_<chip>   : dsp cores available on the chip
#                        (m55->dsp_m55, m55c1->cp_subsys, m55c2->cp_subsys1,
#                         m55c3->cp_subsys2, hifi->hifi repo)
#   HIFI_TARGET_<chip> : make target inside the hifi/ repo (empty = the chip has no hifi core)
#   HIFI_OUT_DIR_<chip>: out/ sub dir and bin name for the hifi image
#   MEMCFG_<chip>      : mem cfg macros for the "M55 primary dsp test" memory layout
#                        (empty = the chip uses its default memory map)
#   U55_MACS_<chip>    : u55 (ethos-u55) macs/cycles config of the chip; it selects
#                        the matching tflite if test model (ethos-u55-<macs>/model_10k,
#                        nn/tflite-micro/interface/test/models/)
#   PSAP_DMA_CFG_IDX_<chip>: default CHIP_DMA_CFG_IDX for the psap audio route
#                        (overridable with dma_cfg_idx=)
#   PSAP_DMA_CFG_IDX_HIFI_<chip>: default CHIP_DMA_CFG_IDX of the hifi image.
#                        The hifi dma channel table is independent of the main
#                        route (overridable with dma_cfg_idx_hifi=; empty = the
#                        chip has no hifi core)
#   LIB_ALIAS_<chip>   : default PROJECT_LIB_ALIAS_NAME, the <path> segment under
#                        BES_LIB_DIR=lib/bes/<path>; the value includes the chip
#                        dir (e.g. "best1607/1607_12"; overridable with lib_alias=)
#                        and goes to every build command.
#                        Empty = NO BES_LIB_DIR is passed at all (the build
#                        system default lib path is used)
#   EXTRA_MACROS_<chip>: per-chip custom make macros, always added to the
#                        main core build command (chip specific flags that do
#                        not fit any of the feature sections above)
SUPPORTED_CHIPS="best1702 best1607 best1605"

FAMILY_best1702="m55c0"
DSP_CORES_best1702="m55c1 m55c2 m55c3 hifi"
HIFI_TARGET_best1702="best1702_dsp"
HIFI_OUT_DIR_best1702="hifi5s"
MEMCFG_best1702="M55_PRIMARY_DSP_TEST=1"   # config/best1702/mem_cfg.mk: M55_PRIMARY_DSP_TEST + TEST_DSP_CORE layout
U55_MACS_best1702="256"
PSAP_DMA_CFG_IDX_best1702="0"
PSAP_DMA_CFG_IDX_HIFI_best1702="3"
LIB_ALIAS_best1702="best1702/1702_14"

FAMILY_best1607="m55c0"
DSP_CORES_best1607="m55c1 m55c2"           # best1607 has no m55c3 and no hifi core
HIFI_TARGET_best1607=""
HIFI_OUT_DIR_best1607=""
MEMCFG_best1607="M55_PRIMARY_DSP_TEST=1"
U55_MACS_best1607="128"                    # best1607 u55 is the 128 macs config
PSAP_DMA_CFG_IDX_best1607="0"
LIB_ALIAS_best1607="best1607/1607_12"

FAMILY_best1605="bth"                      # best1605: BTH(M33) main core, dsp on dsp_m55 / hifi4
DSP_CORES_best1605="m55 hifi"
HIFI_TARGET_best1605="best1605_dsp"
HIFI_OUT_DIR_best1605="hifi4"
MEMCFG_best1605=""
U55_MACS_best1605="256"
PSAP_DMA_CFG_IDX_best1605="0"              # config/best1605/dma_aud_cfg.mk: CHIP_DMA_CFG_IDX=0
PSAP_DMA_CFG_IDX_HIFI_best1605="0"         # hifi image keeps its own dma channel table
LIB_ALIAS_best1605="best1605/1605_05"

EXTRA_MACROS_best1702=""
EXTRA_MACROS_best1607=""
EXTRA_MACROS_best1605=""

################################### Feature conflict table ###################################
# Feature combinations known broken on a chip/dspcore pair. Add or remove a
# restriction by adding/removing ONE line here - the check below does the rest:
#   "<chip> <dspcore> <feature> [<feature> ...]"
# <chip>: a chip id above or * (any chip); <dspcore>: a core name or * (any core).
# Features: mcpp / psap / va / u55 / u55_main / u55_dsp. The conflict fires when
# the chip/dspcore match and EVERY listed feature is on (a single feature line
# bans that feature on the core).
FEATURE_CONFLICTS=(
    "best1702 m55c3 psap mcpp"
    "best1702 m55c3 psap va"
    "best1702 hifi va"
)

chip_family() {
    local v="FAMILY_$1"
    echo "${!v}"
}

# chip_has_core <chip> <dspcore> : return 0 (true) if <chip> provides <dspcore>
chip_has_core() {
    local cores="DSP_CORES_$1"
    [ -n "${!cores}" ] && echo "${!cores}" | tr ' ' '\n' | grep -qx "$2"
}

# chip_dsp_cores : every dsp core of the chip (space separated, capability table)
chip_dsp_cores() {
    local cores="DSP_CORES_$CHIPID"
    echo "${!cores}"
}

# chip_primary_dsp_core : the chip's primary dsp core (first in DSP_CORES_<chip>);
# release defaults dspcore= to it
chip_primary_dsp_core() {
    local cores
    cores="$(chip_dsp_cores)"
    echo "${cores%% *}"
}

# dsp_core_memcfg <CORE> : emit "TEST_DSP_CORE=<CORE>" only on chips whose
# mem cfg honours it (the "M55 primary dsp test" layout, see MEMCFG_<chip>);
# other chips use their default memory map and must not get the macro
dsp_core_memcfg() {
    local m="MEMCFG_$CHIPID"
    [ -n "${!m}" ] && echo "TEST_DSP_CORE=$1"
}

################################### Argument parsing ###################################
POSITIONAL=()
for arg in "$@"; do
    case "$arg" in
        help)        help; exit 0 ;;
        clean)       clean; exit 0 ;;
        release)     RELEASE="release" ;;
        *=*)         ;; # key=value options are parsed in the loop below
        *)           POSITIONAL+=("$arg") ;;
    esac
done

CHIPID=${POSITIONAL[0]:-}
[ -z "$CHIPID" ] && { echo "The Chip is Null !!!"; help; exit 1; }

# validate the chip against the capability table
chip_supported=0
for chip in $SUPPORTED_CHIPS; do
    [ "$chip" == "$CHIPID" ] && chip_supported=1
done
[ "$chip_supported" == "1" ] || { echo "ERROR: chip '$CHIPID' is not supported (supported: $SUPPORTED_CHIPS)"; exit 1; }

FAMILY=$(chip_family "$CHIPID")
TARGET_LIST="${CHIPID}_ibrt"

# extra= re-targets the upper-case macros that follow it (default: all), so the
# main core and the dsp core can receive different macros in one invocation
CUR_MACRO_TARGET="all"

for arg in "$@"; do
    case "$arg" in
        dspcore=*)     DSP_CORE=${arg#dspcore=} ;;
        mcpp_enable=1) MCPP_CFG=1 ;;
        u55_enable=*)
            [ -n "$U55_CORE" ] && { echo "ERROR: u55_enable can only be set once"; exit 1; }
            U55_CORE=${arg#u55_enable=} ;;
        psap_enable=1) PSAP_CFG=1 ;;
        psap_algo=*)   PSAP_ALGO=${arg#psap_algo=} ;;
        dma_cfg_idx=*) PSAP_DMA_CFG_IDX=${arg#dma_cfg_idx=} ;;
        dma_cfg_idx_hifi=*) HIFI_DMA_CFG_IDX=${arg#dma_cfg_idx_hifi=} ;;
        voice_assist_enable=1) VA_CFG=1 ;;
        voice_assist_demo=*)   VA_DEMO_CORE=${arg#voice_assist_demo=} ;;
        lib_alias=*)   PROJECT_LIB_ALIAS_NAME=${arg#lib_alias=} ;;
        extra=*)       CUR_MACRO_TARGET=${arg#extra=}
                       # validate at parse time: a typo in a middle extra= (e.g.
                       # extra=mian) must not silently drop the macros after it
                       case "$CUR_MACRO_TARGET" in
                           main|all) ;;
                           dsp)      EXTRA_DSP_USED=1 ;;
                           *)        echo "ERROR: extra=$CUR_MACRO_TARGET is not supported (main|dsp|all)"; exit 1 ;;
                       esac ;;
        BES_LIB_DIR=*) echo "ERROR: BES_LIB_DIR is managed by the script (use lib_alias=)"; exit 1 ;;
        [A-Z]*=*)      # upper-case-leading macro: pass through to make, routed
                       # to the target selected by the preceding extra=
                       case "$CUR_MACRO_TARGET" in
                           main) MAIN_USER_MACROS="${MAIN_USER_MACROS:+$MAIN_USER_MACROS }$arg" ;;
                           dsp)  DSP_USER_MACROS="${DSP_USER_MACROS:+$DSP_USER_MACROS }$arg" ;;
                           all)  MAIN_USER_MACROS="${MAIN_USER_MACROS:+$MAIN_USER_MACROS }$arg"
                                 DSP_USER_MACROS="${DSP_USER_MACROS:+$DSP_USER_MACROS }$arg" ;;
                       esac ;;
    esac
done

################################### release: full feature set ###################################
# release implies the complete feature set: every feature is turned on, no matter
# what was (not) passed on the command line. The dsp-side feature macros are spread
# over ALL dsp cores of the chip (the libs are shared per arch: M33 / M55 / HIFI),
# while the main-core side binds to the selected (or defaulted) dsp core. Explicit
# sub-options keep their values (dspcore=, psap_algo=, u55_enable=,
# voice_assist_demo=).
if [[ "$RELEASE" == "release" ]]; then
    RELEASE_ALL_CORES=1
    # feature sections need a dsp core; default to the chip's primary dsp core
    [ -z "$DSP_CORE" ] && DSP_CORE="$(chip_primary_dsp_core)"
    MCPP_CFG=1
    PSAP_CFG=1
    VA_CFG=1
    [ -z "$U55_CORE" ] && U55_CORE="dsp"
    [ -z "$VA_DEMO_CORE" ] && VA_DEMO_CORE="dsp"
    echo "release: full feature set (mcpp/u55/psap/voice_assist) on all dsp cores of $CHIPID (main binds $DSP_CORE)"
fi

# validate dspcore early: an unknown value silently skips every per-core
# case below and produces a broken build
if [ -n "$DSP_CORE" ]; then
    case "$DSP_CORE" in
        m55|m55c1|m55c2|m55c3|hifi) ;;
        *) echo "ERROR: dspcore=$DSP_CORE is not supported (m55|m55c1|m55c2|m55c3|hifi)"; exit 1 ;;
    esac
    # the core must also exist on the selected chip
    if ! chip_has_core "$CHIPID" "$DSP_CORE"; then
        avail="DSP_CORES_$CHIPID"
        echo "ERROR: $CHIPID has no $DSP_CORE core (available: ${!avail})"
        exit 1
    fi
fi

# validate the custom macro routing: every explicit extra=dsp needs the
# selected dsp core (each extra= value was validated at parse time; macros
# routed to all are simply unused on the dsp side when no dsp core is selected)
[ "$EXTRA_DSP_USED" == "1" ] && [ -z "$DSP_CORE" ] && { echo "ERROR: extra=dsp needs dspcore="; exit 1; }

################################### Feature conflict check ###################################
# fire when every feature of a matched FEATURE_CONFLICTS rule is on (the feature
# flags and the dspcore selection are final here)
check_feature_conflicts() {
    local rule r_chip r_core feats f on supported
    for rule in "${FEATURE_CONFLICTS[@]}"; do
        read -r r_chip r_core feats <<< "$rule"
        # rule sanity: a typo must not silently disable the restriction
        supported=0
        [ "$r_chip" == "*" ] && supported=1
        for f in $SUPPORTED_CHIPS; do [ "$f" == "$r_chip" ] && supported=1; done
        [ "$supported" == 1 ] || { echo "ERROR: FEATURE_CONFLICTS: unknown chip '$r_chip'"; exit 1; }
        case "$r_core" in
            \*|m55|m55c1|m55c2|m55c3|hifi) ;;
            *) echo "ERROR: FEATURE_CONFLICTS: unknown dspcore '$r_core'"; exit 1 ;;
        esac
        for f in $feats; do
            case "$f" in
                mcpp|psap|va|u55|u55_main|u55_dsp) ;;
                *) echo "ERROR: FEATURE_CONFLICTS: unknown feature '$f'"; exit 1 ;;
            esac
        done
        # chip/dspcore match (an empty dspcore only matches *)
        [ "$r_chip" == "*" ] || [ "$r_chip" == "$CHIPID" ] || continue
        [ "$r_core" == "*" ] || [ "$r_core" == "$DSP_CORE" ] || continue
        on=1
        for f in $feats; do
            case "$f" in
                mcpp)     [ "$MCPP_CFG" == 1 ]     || on=0 ;;
                psap)     [ "$PSAP_CFG" == 1 ]     || on=0 ;;
                va)       [ "$VA_CFG" == 1 ]        || on=0 ;;
                u55)      [ -n "$U55_CORE" ]        || on=0 ;;
                u55_main) [ "$U55_CORE" == "main" ] || on=0 ;;
                u55_dsp)  [ "$U55_CORE" == "dsp" ]  || on=0 ;;
            esac
        done
        [ "$on" == 1 ] && { echo "ERROR: cannot enable $feats together on $CHIPID dspcore=${DSP_CORE:-none} (FEATURE_CONFLICTS)"; exit 1; }
    done
}
check_feature_conflicts

################################### lib alias (BES_LIB_DIR) ###################################
# BES_LIB_DIR=lib/bes/<path> goes to EVERY build command (bootloader, all
# dsp cores, main): the libs are shared per arch, the path must be identical on
# every core. <path> = PROJECT_LIB_ALIAS_NAME and it includes the chip dir
# segment (e.g. best1607/1607_12): lib_alias= wins, then the per-chip default
# from the capability table. An EMPTY path (e.g. the table entry set to "")
# passes NO BES_LIB_DIR at all: the builds then use the build system's own
# default lib path
lib_alias="LIB_ALIAS_$CHIPID"
PROJECT_LIB_ALIAS_NAME="${PROJECT_LIB_ALIAS_NAME:-${!lib_alias}}"
BES_LIB_DIR_CFG=""
if [ -n "$PROJECT_LIB_ALIAS_NAME" ]; then
    case "$PROJECT_LIB_ALIAS_NAME" in
        *[!A-Za-z0-9._/-]*)
            echo "ERROR: lib_alias='$PROJECT_LIB_ALIAS_NAME' must match [A-Za-z0-9._/-]+"
            exit 1 ;;
        /*|*/|*//*)
            echo "ERROR: lib_alias='$PROJECT_LIB_ALIAS_NAME' must not start/end with '/' or contain '//'"
            exit 1 ;;
        ..|../*|*/..|*/../*)
            echo "ERROR: lib_alias='$PROJECT_LIB_ALIAS_NAME' must not contain '..' path segments (it stays under lib/bes/)"
            exit 1 ;;
    esac
    BES_LIB_DIR_CFG="BES_LIB_DIR=lib/bes/$PROJECT_LIB_ALIAS_NAME"
fi

################################### Shared config macros ###################################
# Basic OTA config
OTA_COPY_OFFSET_CFG="OTA_CODE_OFFSET=0x20000 OTA_BOOT_SIZE=0x18000 OTA_BOOT_INFO_OFFSET=0x18000 BES_OTA=1"

# Basic system / customer config (shared by both families)
BTH_SYS_CFG="HOST_GEN_ECDH_KEY=1"
BTH_CUSTOMER_CFG="IGNORE_POWER_ON_KEY_DURING_BOOT_UP=1 IS_AUTOPOWEROFF_ENABLED=0 \
POWER_ON_ENTER_TWS_PAIRING_ENABLED=1 NO_WDT=1 CROSS_CORE_HEAP_SIZE=0x12000 APP_TRACE_RX_ENABLE=1 \
AUDIO_DEBUG_CMD=1 BECO=1 NN_LIB=1 OTA_OVER_TOTA_ENABLED=1 BES_OTA=1 \
OTA_CODE_OFFSET=0x20000 OTA_BOOT_INFO_OFFSET=0x18000"

# U55 (NPU) configs. The ethos-u55 macs config differs per chip, so the if
# test model (nn/tflite-micro/interface/test/models/ethos-u55-<macs>/model_10k)
# is derived from U55_MACS_<chip> in the capability table
chip_u55_macs="U55_MACS_$CHIPID"
U55_TEST_MODEL="ethos-u55-${!chip_u55_macs}/model_10k"

U55_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 \
TFLITE_IF_TEST_MODEL=$U55_TEST_MODEL NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"
# dsp variant of U55_CFG: NN_DATA_RAM_LOC is NOT set here - it is per core
# (see u55_dsp_cfg_for): the m55c1/m55c2 dsp cores place the nn data in
# RAM_EXTRA0, while m55c3 (no TCM, all-SRAM layout) empties it
U55_DSP_CFG="ETHOSU_ARCH=u55 ETHOSU_TEST=1 TFLITE_IF_TEST=1 \
TFLITE_IF_TEST_MODEL=$U55_TEST_MODEL FLASH_SIZE=0x400000 CONFIG_HAVE_CXX=1"
U55_HIFI_CFG="NN_ENABLE=1 NN_MODEL_RAM_LOC=RAM_EXTRA0_DATA_LOC ETHOSU_ARCH=u55 FLASH_SIZE=0x400000 \
ETHOSU_LOG_SEVERITY=ETHOSU_LOG_DEBUG TFLITE_MICRO_ENABLE=1 TFLITE_IF_TEST=1 \
TFLITE_IF_TEST_MODEL=$U55_TEST_MODEL"
U55_M55_CFG="ETHOSU_ARCH=u55 U55_TEST=1 U55_FRAMEWORK_TEST=1 TFLITE_IF_TEST=1 \
TFLITE_IF_TEST_MODEL=$U55_TEST_MODEL NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC"   # bth family (dsp_m55)

PSAP_SW_CFG="PSAP_SW_APP=1"

# ---- hifi config buffer: dsp_append hifi lands here and hifi_build folds it
# into the hifi command at build time (dsp_append writes the other dsp core
# commands directly, so they need no buffer) ----
HIFI_CUSTOMER_CFG=""

# ---- extra config collected for the main core by the feature sections below ----
MAIN_EXTRA_CFG=""

################################### Build family setup ###################################
# A build family owns the main core architecture, the dsp core build commands and
# the mapping of features (mcpp/u55/psap/voice_assist) onto those cores. The
# feature sections below stay family neutral through these hooks:
#   main_dsp_cfg <dspcore>      : main-core flags binding the selected dspcore
#   dsp_append   <dspcore> <cfg>: append <cfg> to the build cmd of <dspcore>
#   dsp_core_cmd <dspcore>      : print the build cmd of <dspcore>
#   build_dsp_cores [extra]     : build every dsp core of the chip (release path)
chip_memcfg="MEMCFG_$CHIPID"
chip_hifi_target="HIFI_TARGET_$CHIPID"
chip_hifi_outdir="HIFI_OUT_DIR_$CHIPID"

case "$FAMILY" in
################################ m55c0 family (best1702 / best1607) ################################
m55c0)
    MAIN_ARCH="M55C0"
    MAIN_DSP_NAME="M55"   # MCX/MCPP node name of the main core
    MAIN_CORE_CFG="CHIP_SUBSYS_M55C0=1 M55C0_AS_MAIN_MCU=1 NO_CP=1 ${!chip_memcfg}"
    MAIN_SYS_CFG="BLE=1 BLE_AUDIO_ENABLED=1 BLE_AUDIO_IS_USE_24_BIT_DEPTH=1 \
${BTH_SYS_CFG} OS_TASKCNT=40 OS_DYNAMIC_MEM_SIZE=0xc000"

    main_dsp_cfg() {
        case "$1" in
            m55c1) echo "$(dsp_core_memcfg M55C1) MCX_M55_CP_SUBSYS=1 CP_SUBSYS_TRC_TO_MCU=1 CP_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS=1 APP_DSP_M55=1 NO_CP=0" ;;
            m55c2) echo "$(dsp_core_memcfg M55C2) MCX_M55_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 CP1_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS1=1" ;;
            m55c3) echo "$(dsp_core_memcfg M55C3) MCX_M55_CP_SUBSYS2=1 CP_SUBSYS2_TRC_TO_MCU=1 CP2_AS_SUBSYS=1 CROSS_CORE_CP_SUBSYS2=1 M55C3_MAIN_RAM_USE_SYS_RAM=1" ;;
            hifi)  echo "$(dsp_core_memcfg HIFI) MCX_M55_HIFI=1 DSP_HIFI4=1 DSP_COMBINE_BIN=1 DSP_HIFI4_TRC_TO_MCU=1" ;;
        esac
    }

    dsp_append() {
        case "$1" in
            m55c1) cp_subsys_cmd="${cp_subsys_cmd} $2" ;;
            m55c2) cp_subsys1_cmd="${cp_subsys1_cmd} $2" ;;
            m55c3) cp_subsys2_cmd="${cp_subsys2_cmd} $2" ;;
            hifi)  HIFI_CUSTOMER_CFG="${HIFI_CUSTOMER_CFG} $2" ;;
        esac
    }

    dsp_core_cmd() {
        case "$1" in
            m55c1) echo "$cp_subsys_cmd" ;;
            m55c2) echo "$cp_subsys1_cmd" ;;
            m55c3) echo "$cp_subsys2_cmd" ;;
            hifi)  echo "$hifi_cmd" ;;
        esac
    }

    build_dsp_cores() {
        local extra="$*"
        make $cp_subsys_cmd $extra
        make $cp_subsys1_cmd $extra
        # m55c3 (cp_subsys2) only exists on chips that provide the core
        [ -n "$cp_subsys2_cmd" ] && make $cp_subsys2_cmd $extra
        chip_has_core "$CHIPID" hifi && hifi_build "$extra"
        return 0
    }

    # build only the selected dsp core (normal build path)
    build_dsp_core() {
        case "$1" in
            m55c1) make $cp_subsys_cmd ;;
            m55c2) make $cp_subsys1_cmd ;;
            m55c3) make $cp_subsys2_cmd ;;
            hifi)  hifi_build ;;
        esac
    }

    hifi_build() {
        local extra="$1"
        local target="${!chip_hifi_target}"
        local outdir="${!chip_hifi_outdir}"
        # a failed cd would run make in the repo root and the closing cd "../"
        # would escape the repo - fail here instead
        cd "hifi" || { echo "ERROR: hifi/ not found (the hifi dsp core needs the hifi repo)"; exit 1; }
        hifi_cmd="T=$target RMT_TRACE=1 M55C0_AS_MAIN_MCU=1 -j8 MCX_ENABLE=1 ${!chip_memcfg} ${HIFI_DMA_CFG} \
$(dsp_core_memcfg HIFI) ${HIFI_CUSTOMER_CFG} ${BES_LIB_DIR_CFG} $extra"
        make $hifi_cmd
        mkdir -p ../out/$outdir/
        cp out/$target/$target.bin ../out/$outdir/$outdir.bin
        cd "../"
    }

    # NOTE: the mem cfg macros (MEMCFG_<chip> + TEST_DSP_CORE) are chip dependent:
    # e.g. best1702 uses the "M55 primary dsp test" layout while best1607 keeps
    # its default memory map (see the capability table and dsp_core_memcfg).
    # BECO=1 / NN_LIB=1 are part of every non-hifi core build (the main core
    # command and these m55 dsp core commands); the hifi image is built without them.
    cp_subsys_cmd="T=cp_subsys CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 USE_MEM_CFG=1 M55C0_AS_MAIN_MCU=1 ${!chip_memcfg} \
$(dsp_core_memcfg M55C1) CHIP_SUBSYS_M55C1=1 MCX_ENABLE=1 BECO=1 NN_LIB=1 CROSS_CORE_CP_SUBSYS=1 CP_SUBSYS_TRC_TO_MCU=1 \
${BES_LIB_DIR_CFG}"
    cp_subsys1_cmd="T=cp_subsys1 CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 USE_MEM_CFG=1 M55C0_AS_MAIN_MCU=1 ${!chip_memcfg} \
$(dsp_core_memcfg M55C2) CHIP_SUBSYS_M55C2=1 MCX_ENABLE=1 BECO=1 NN_LIB=1 CROSS_CORE_CP_SUBSYS1=1 CP_SUBSYS1_TRC_TO_MCU=1 \
${BES_LIB_DIR_CFG}"
    chip_has_core "$CHIPID" m55c3 && \
    cp_subsys2_cmd="T=cp_subsys2 CHIP=$CHIPID NOAPP=0 NOSTD=0 -j8 USE_MEM_CFG=1 M55C0_AS_MAIN_MCU=1 ${!chip_memcfg} \
$(dsp_core_memcfg M55C3) CHIP_SUBSYS_M55C3=1 MCX_ENABLE=1 BECO=1 NN_LIB=1 CROSS_CORE_CP_SUBSYS2=1 CP_SUBSYS2_TRC_TO_MCU=1 M55C3_MAIN_RAM_USE_SYS_RAM=1 \
${BES_LIB_DIR_CFG}"
    ;;

################################ bth family (best1605) ################################
bth)
    # BTH(M33) runs the BT stack and owns the codec/peripherals; the M55 dsp core
    # is built as T=dsp_m55 and hifi4 lives in the hifi/ repo (M55C1 as its controller)
    MAIN_ARCH="BTH(M33)"
    MAIN_DSP_NAME="BTH"   # MCX/MCPP node name of the main core
    MAIN_CORE_CFG="BTH_AS_MAIN_MCU=1 BTH_USE_SYS_PERIPH=1"
    MAIN_SYS_CFG="${BTH_SYS_CFG} DSP_M55_TRC_TO_MCU=1 BT_RF_PREFER=2M A2DP_AAC_ON=1 \
OS_TASKCNT=27 OS_DYNAMIC_MEM_SIZE=0xC000 TRACE_BUF_SIZE=20*1024"

    main_dsp_cfg() {
        case "$1" in
            m55)  echo "DSP_M55=1" ;;
            hifi) echo "DSP_HIFI4=1" ;;
        esac
    }

    dsp_append() {
        case "$1" in
            m55)  m55_cmd="${m55_cmd} $2" ;;
            hifi) HIFI_CUSTOMER_CFG="${HIFI_CUSTOMER_CFG} $2" ;;
        esac
    }

    dsp_core_cmd() {
        case "$1" in
            m55)  echo "$m55_cmd" ;;
            hifi) echo "$hifi_cmd" ;;
        esac
    }

    build_dsp_cores() {
        local extra="$*"
        make $m55_cmd $extra
        chip_has_core "$CHIPID" hifi && hifi_build "$extra"
        return 0
    }

    # build only the selected dsp core (normal build path)
    build_dsp_core() {
        case "$1" in
            m55)  make $m55_cmd ;;
            hifi) hifi_build ;;
        esac
    }

    hifi_build() {
        local extra="$1"
        local target="${!chip_hifi_target}"
        local outdir="${!chip_hifi_outdir}"
        # a failed cd would run make in the repo root and the closing cd "../"
        # would escape the repo - fail here instead
        cd "hifi" || { echo "ERROR: hifi/ not found (the hifi dsp core needs the hifi repo)"; exit 1; }
        hifi_cmd="T=$target RMT_TRACE=1 M55C1_AS_MAIN_MCU=1 CHIP_SUBSYS_M55C1=1 ${HIFI_DMA_CFG} -j8 \
MM_ENABLED=1 MM_PLATFORM=hifi4 SPEECH_ALGO=1 SPEECH_LIB=1 BTH_AS_MAIN_MCU=1 DSP_HIFI4_TRC_TO_MCU=1 \
${HIFI_CUSTOMER_CFG} ${BES_LIB_DIR_CFG} $extra"
        make $hifi_cmd
        mkdir -p ../out/$outdir/
        cp out/$target/$target.bin ../out/$outdir/$outdir.bin
        cd "../"
    }

    # bth family: the m55 dsp core build command (T=dsp_m55); feature
    # sections append onto m55_cmd through dsp_append before it is built.
    # BECO=1 / NN_LIB=1 are part of every non-hifi core build (the main core
    # command and this one); the hifi image is built without them
    m55_cmd="T=dsp_m55 CHIP=$CHIPID NOSTD=0 -j8 USE_MEM_CFG=1 BTH_AS_MAIN_MCU=1 BECO=1 NN_LIB=1 DSP_M55_TRC_TO_MCU=1 RMT_TRC_IN_MSG_CHAN=1 ${BES_LIB_DIR_CFG}"
    ;;

esac
# Bootloader
bootloader_build="T=prod_test/ota_copy DEBUG=1 -j8 CHIP=$CHIPID ${OTA_COPY_OFFSET_CFG} ${BES_LIB_DIR_CFG}"

################################### HIFI dma cfg idx ###################################
# The hifi image has its own dma channel table (CHIP_DMA_CFG_IDX): it is
# independent of the main/m55 route idx (e.g. best1702: main route idx 0 while
# hifi uses idx 3), so the idx is part of the hifi build base command instead
# of the psap section.
# Resolution: dma_cfg_idx_hifi= > PSAP_DMA_CFG_IDX_HIFI_<chip> from the
# capability table (a chip without a hifi core has no entry and stays empty).
if [ -n "$HIFI_DMA_CFG_IDX" ] && ! chip_has_core "$CHIPID" hifi; then
    avail="DSP_CORES_$CHIPID"
    echo "ERROR: dma_cfg_idx_hifi= needs a hifi core, $CHIPID has none (available: ${!avail:-none})"
    exit 1
fi
if [ -z "$HIFI_DMA_CFG_IDX" ]; then
    hifi_dma_idx="PSAP_DMA_CFG_IDX_HIFI_$CHIPID"
    HIFI_DMA_CFG_IDX="${!hifi_dma_idx}"
fi
if chip_has_core "$CHIPID" hifi; then
    [ -z "$HIFI_DMA_CFG_IDX" ] && { echo "ERROR: $CHIPID has a hifi core but no PSAP_DMA_CFG_IDX_HIFI_$CHIPID default in the capability table"; exit 1; }
    case "$HIFI_DMA_CFG_IDX" in
        0|1|2|3) ;;
        *) echo "ERROR: dma_cfg_idx_hifi=$HIFI_DMA_CFG_IDX is not supported (0|1|2|3)"; exit 1 ;;
    esac
    HIFI_DMA_CFG="CHIP_DMA_CFG_IDX=$HIFI_DMA_CFG_IDX"
fi

################################### MCPP ###################################
# the dsp core name as seen by the MCX/MCPP node tables (apps/voice_assist
# Makefile and config/common.mk MCX_LINKS use these names)
mcx_node_name() {
    case "$1" in
        m55)   echo M55 ;;
        m55c1) echo CP_SUBSYS ;;
        m55c2) echo CP_SUBSYS1 ;;
        m55c3) echo CP_SUBSYS2 ;;
        hifi)  echo HIFI ;;
    esac
}

if [[ "$MCPP_CFG" == "1" ]]; then
    if [ -z "$DSP_CORE" ]; then
        echo "ERROR: mcpp_enable=1 needs dspcore= (the mcpp service runs on the dsp core)"
        exit 1
    fi
    if ! chip_has_core "$CHIPID" "$DSP_CORE"; then
        avail="DSP_CORES_$CHIPID"
        echo "ERROR: $CHIPID has no $DSP_CORE core (available: ${!avail:-none})"
        exit 1
    fi
    if [[ "$RELEASE_ALL_CORES" == "1" ]]; then
        # service side on EVERY dsp core (each with its own node name); the main
        # side links to every dsp core so whichever core the final image binds works
        for core in $(chip_dsp_cores); do
            dsp_append "$core" "APP_MCPP_SRV=1 APP_MCPP_CLI=$(mcx_node_name "$core")"
        done
        mcpp_links=""
        for core in $(chip_dsp_cores); do
            mcpp_links="$mcpp_links APP_MCPP_${MAIN_DSP_NAME}_$(mcx_node_name "$core")=1"
        done
        MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} APP_MCPP_CLI=${MAIN_DSP_NAME} APP_MCPP_SRV=1${mcpp_links}"
        echo "mcpp on: service @ all dsp cores ($(chip_dsp_cores))"
    else
        # service side on the dsp core. The dsp-core targets self-configure from
        # APP_MCPP_CLI=<CORE in caps> (m55c0 family) or SPEECH_ALGO_DSP=<CORE>
        # (bth family, config/common.mk AUDIO_DSP_ACCEL section).
        # client side on the main core: APP_MCPP_CLI=<MAIN_DSP_NAME> binds the
        # main core identity; common.mk derives the MCX link config (MCX_ENABLE
        # / MCX_TARGET_NODE) from the APP_MCPP_<CLIENT>_<SERVER> links
        MCPP_NODE=$(mcx_node_name "$DSP_CORE")
        dsp_append "$DSP_CORE" "APP_MCPP_SRV=1 APP_MCPP_CLI=$MCPP_NODE"
        MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} APP_MCPP_CLI=${MAIN_DSP_NAME} APP_MCPP_SRV=1 APP_MCPP_${MAIN_DSP_NAME}_${MCPP_NODE}=1"
        echo "mcpp on: service @ $DSP_CORE"
    fi
fi

################################### U55 ###################################
# u55_dsp_cfg_for <dspcore> : the u55 cfg variant of <dspcore> (u55_enable=dsp
# hosts the u55 on the dsp core; the cfg follows the core type)
u55_dsp_cfg_for() {
    case "$1" in
        hifi)  echo "${U55_HIFI_CFG} U55_AXI_HOST=DSP" ;;
        m55)   echo "${U55_M55_CFG} U55_AXI_HOST=DSP" ;;
        # m55c3 has no TCM (all-SRAM layout): the nn data uses its default
        # location instead of RAM_EXTRA0
        m55c3) echo "${U55_DSP_CFG} NN_DATA_RAM_LOC= U55_AXI_HOST=DSP" ;;
        *)     echo "${U55_DSP_CFG} NN_DATA_RAM_LOC=RAM_EXTRA0_DATA_LOC U55_AXI_HOST=DSP" ;;
    esac
}

if [ -n "$U55_CORE" ]; then
    case "$U55_CORE" in
        main)
            # the u55 sits next to the main core: m55c0 family (M55C0) only;
            # the bth main core (M33) has no u55
            if [[ "$FAMILY" != "m55c0" ]]; then
                echo "ERROR: u55_enable=main is not supported on $CHIPID (main core has no u55)"
                exit 1
            fi
            MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} ${U55_CFG} U55_AXI_HOST=MAIN"
            # the AXI RAM pool belongs to the main core now: the built dsp
            # cores carry the same U55_AXI_HOST fact (mem_cfg.mk derives every
            # core's layout from it; the pool is not theirs either)
            if [[ "$RELEASE_ALL_CORES" == "1" ]]; then
                for core in $(chip_dsp_cores); do
                    dsp_append "$core" "U55_AXI_HOST=MAIN"
                done
            elif [ -n "$DSP_CORE" ]; then
                dsp_append "$DSP_CORE" "U55_AXI_HOST=MAIN"
            fi
            ;;
        dsp)
            [ -z "$DSP_CORE" ] && { echo "ERROR: u55_enable=dsp needs dspcore="; exit 1; }
            if ! chip_has_core "$CHIPID" "$DSP_CORE"; then
                avail="DSP_CORES_$CHIPID"
                echo "ERROR: $CHIPID has no $DSP_CORE core (available: ${!avail:-none})"
                exit 1
            fi
            if [ -z "$(eval echo \${U55_MACS_$CHIPID})" ]; then
                echo "ERROR: u55 is not supported on $CHIPID"
                exit 1
            fi
            if [[ "$FAMILY" == "bth" ]] && [[ "$DSP_CORE" == "hifi" ]]; then
                # best1605: the u55 sits next to the m55 dsp core only (see the
                # help: "best1605 supports dsp on the m55 dsp core only"); its
                # hifi4 core has no u55
                echo "ERROR: u55_enable=dsp on $CHIPID supports the m55 dsp core only (the hifi core has no u55)"
                exit 1
            fi
            # the AXI RAM pool belongs to the dsp side: the main core carries
            # the same U55_AXI_HOST fact (mem_cfg.mk derives every core's
            # layout from it; the pool is not the main core's RAM_EXTRA0)
            MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} U55_AXI_HOST=DSP"
            if [[ "$RELEASE_ALL_CORES" == "1" ]]; then
                # u55 on EVERY dsp core, each with the cfg variant of its core
                for core in $(chip_dsp_cores); do
                    # bth family: the hifi4 core has no u55 next to it - skip it
                    # in the release spread (the m55 dsp core carries the u55)
                    [[ "$FAMILY" == "bth" && "$core" == "hifi" ]] && continue
                    dsp_append "$core" "$(u55_dsp_cfg_for "$core")"
                done
            else
                dsp_append "$DSP_CORE" "$(u55_dsp_cfg_for "$DSP_CORE")"
            fi
            ;;
        *) echo "ERROR: u55_enable=$U55_CORE is not supported (main/dsp)"; exit 1 ;;
    esac
    echo "u55 on: $U55_CORE"
fi

################################### PSAP ###################################
if [ -n "$PSAP_ALGO" ] && [ "$PSAP_CFG" != "1" ]; then
    echo "ERROR: psap_algo= needs psap_enable=1"
    exit 1
fi
if [[ "$PSAP_CFG" == "1" ]]; then
    # default algo is thirdparty; override with psap_algo=bes on the m55
    # dsp cores (hifi only ships the thirdparty algo)
    [ -z "$PSAP_ALGO" ] && PSAP_ALGO="thirdparty"
    case "$PSAP_ALGO" in
        bes|thirdparty) ;;
        *) echo "ERROR: psap_algo=$PSAP_ALGO is not supported (bes|thirdparty)"; exit 1 ;;
    esac
    # PSAP_SW_ALGO must also reach the main core: apps/psap_sw needs it
    # to define PSAP_SW_THIRDPARTY (psap_sw_bth_send_cmd_to_dsp path)
    PSAP_SW_CFG="${PSAP_SW_CFG} PSAP_SW_ALGO=${PSAP_ALGO}"
    if [ -z "$DSP_CORE" ]; then
        echo "ERROR: psap_enable=1 needs dspcore= (the psap algo runs on the dsp core)"
        exit 1
    fi
    if [[ "$DSP_CORE" == "hifi" ]] && [ "$PSAP_ALGO" != "thirdparty" ]; then
        echo "ERROR: hifi only supports psap_algo=thirdparty"
        exit 1
    fi
    # CHIP_DMA_CFG_IDX selects the dma channel table for the psap audio
    # route; the per-chip default lives in the capability table and can be
    # overridden with dma_cfg_idx= (the three chips default to idx 0).
    # The hifi image does NOT take this idx: its dma channel table is
    # independent (see the "HIFI dma cfg idx" section above and dma_cfg_idx_hifi=)
    if [ -z "$PSAP_DMA_CFG_IDX" ]; then
        chip_dma_idx="PSAP_DMA_CFG_IDX_$CHIPID"
        PSAP_DMA_CFG_IDX="${!chip_dma_idx}"
    fi
    case "$PSAP_DMA_CFG_IDX" in
        0|1|2|3) ;;
        *) echo "ERROR: dma_cfg_idx=$PSAP_DMA_CFG_IDX is not supported (0|1|2|3)"; exit 1 ;;
    esac
    PSAP_DMA_CFG="CHIP_DMA_CFG_IDX=$PSAP_DMA_CFG_IDX"
    # the rpc server core name is family dependent; the algo side just
    # gets PSAP_SW_APP + PSAP_SW_ALGO (+ the dma cfg) through dsp_append
    case "$FAMILY:$DSP_CORE" in
        m55c0:m55c1) PSAP_MAIN_CFG="$PSAP_SW_CFG DMA_RPC_SVR_CORE=CP" ;;
        m55c0:m55c2) PSAP_MAIN_CFG="$PSAP_SW_CFG DMA_RPC_SVR_CORE=CP1" ;;
        m55c0:m55c3) PSAP_MAIN_CFG="$PSAP_SW_CFG DMA_RPC_SVR_CORE=CP2" ;;
        m55c0:hifi)  PSAP_MAIN_CFG="$PSAP_SW_CFG DMA_RPC_SVR_CORE=HIFI4" ;;
        bth:m55)     PSAP_MAIN_CFG="$PSAP_SW_CFG DMA_RPC_SVR_CORE=M55" ;;
        bth:hifi)    PSAP_MAIN_CFG="$PSAP_SW_CFG DMA_RPC_SVR_CORE=HIFI4" ;;
    esac
    if [[ "$RELEASE_ALL_CORES" == "1" ]]; then
        # algo side on EVERY dsp core; hifi only ships the thirdparty algo, the
        # m55 cores keep the selected algo (the main side still routes to dspcore=).
        # The hifi side takes no common dma cfg: its idx is part of the hifi
        # build base command (dma_cfg_idx_hifi= / PSAP_DMA_CFG_IDX_HIFI_<chip>)
        for core in $(chip_dsp_cores); do
            psap_algo_of_core="$PSAP_ALGO"
            [ "$core" == "hifi" ] && psap_algo_of_core="thirdparty"
            if [ "$core" == "hifi" ]; then
                dsp_append "$core" "PSAP_SW_APP=1 PSAP_SW_ALGO=$psap_algo_of_core"
            else
                dsp_append "$core" "PSAP_SW_APP=1 PSAP_SW_ALGO=$psap_algo_of_core $PSAP_DMA_CFG"
            fi
        done
    elif [[ "$DSP_CORE" == "hifi" ]]; then
        # same as above: the hifi idx comes from the hifi base command
        dsp_append "$DSP_CORE" "$PSAP_SW_CFG"
    else
        dsp_append "$DSP_CORE" "$PSAP_SW_CFG $PSAP_DMA_CFG"
    fi
    MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} ${PSAP_MAIN_CFG} ${PSAP_DMA_CFG}"
    psap_scope="$DSP_CORE"
    [[ "$RELEASE_ALL_CORES" == "1" ]] && psap_scope="all dsp cores"
    hifi_dma_idx_info=""
    chip_has_core "$CHIPID" hifi && hifi_dma_idx_info=", hifi dma cfg idx -> $HIFI_DMA_CFG_IDX"
    echo "psap on: algo @ $psap_scope (algo -> ${PSAP_ALGO}, rpc -> ${PSAP_MAIN_CFG#*DMA_RPC_SVR_CORE=}, dma cfg idx -> $PSAP_DMA_CFG_IDX${hifi_dma_idx_info})"
fi

################################### Voice assist ###################################
if [ -n "$VA_DEMO_CORE" ] && [ "$VA_CFG" != "1" ]; then
    echo "ERROR: voice_assist_demo= needs voice_assist_enable=1"
    exit 1
fi
if [ -n "$VA_DEMO_CORE" ]; then
    case "$VA_DEMO_CORE" in
        main|dsp) ;;
        *) echo "ERROR: voice_assist_demo=$VA_DEMO_CORE is not supported (main|dsp)"; exit 1 ;;
    esac
fi
if [[ "$VA_CFG" == "1" ]]; then
    if [[ "$VA_DEMO_CORE" == "dsp" ]] && [ -z "$DSP_CORE" ]; then
        echo "ERROR: voice_assist_demo=dsp needs dspcore="
        exit 1
    fi
    if [[ "$VA_DEMO_CORE" == "dsp" ]] && ! chip_has_core "$CHIPID" "$DSP_CORE"; then
        avail="DSP_CORES_$CHIPID"
        echo "ERROR: $CHIPID has no $DSP_CORE core (available: ${!avail:-none})"
        exit 1
    fi
    # framework: apps/voice_assist + apps/anc_assist are built in by ANC_ASSIST_ENABLED=1
    # (apps/Makefile); ANC_ASSIST_MAIN_CORE follows the family main core
    # (config/<chip>/anc_assist_common.mk derives it from BTH_AS_MAIN_MCU)
    VA_MAIN_CFG="ANC_ASSIST_ENABLED=1"
    VA_DSP_CORE_NAME=""
    if [ -n "$VA_DEMO_CORE" ]; then
        # demo user registration: DEMO_SRV_CORE points to the core serving the demo
        # (apps/voice_assist/Makefile maps BTH/M55/CP_SUBSYS/CP_SUBSYS1/CP_SUBSYS2/HIFI)
        if [[ "$VA_DEMO_CORE" == "dsp" ]]; then
            VA_DSP_CORE_NAME=$(mcx_node_name "$DSP_CORE")
        else
            VA_DSP_CORE_NAME="$MAIN_DSP_NAME"
        fi
        VA_MAIN_CFG="${VA_MAIN_CFG} VOICE_ASSIST_DEMO=${VA_DSP_CORE_NAME}"
    fi
    MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} ${VA_MAIN_CFG}"

    # demo algo side on the dsp core: config/<T>/anc_assist.mk maps VOICE_ASSIST_DEMO
    # -> -DVOICE_ASSIST_DEMO_DSP_ENABLED + ANC_ASSIST_DSP=1 (module built into the dsp core).
    # Release spreads the demo module over EVERY dsp core (each with its own node
    # name, like the mcpp/u55/psap spread) while the main side above still binds
    # the demo to the selected dsp core
    if [[ "$VA_DEMO_CORE" == "dsp" ]]; then
        if [[ "$RELEASE_ALL_CORES" == "1" ]]; then
            for core in $(chip_dsp_cores); do
                dsp_append "$core" "VOICE_ASSIST_DEMO=$(mcx_node_name "$core")"
            done
        else
            dsp_append "$DSP_CORE" "VOICE_ASSIST_DEMO=${VA_DSP_CORE_NAME}"
        fi
    fi
    echo "voice_assist: framework on, demo @ ${VA_DEMO_CORE:-none}"
fi

################################### Build command assembly ###################################
# Main core build command: MAIN_CORE_CFG carries the family main-core
# architecture, MAIN_EXTRA_CFG the feature flags staged by the sections
# above (mcpp/u55/psap/voice_assist), main_dsp_cfg binds the dsp core
# custom macros: EXTRA_MACROS_<chip> from the capability table always go to
# the main core; the upper-case KEY=VALUE args follow the extra= target that
# preceded them (main -> the main core only, dsp -> the selected dsp core
# only, all -> both). BECO=1 / NN_LIB=1 are part of every non-hifi core build
# (the main core via BTH_CUSTOMER_CFG and the m55 dsp core commands of the
# family sections; the hifi image is built without them)
chip_extra="EXTRA_MACROS_$CHIPID"

# the mcx link macros on the main core follow the dsp binding: mcx routes
# main<->dsp, so without a dsp core the main core runs without mcx
if [ -n "$DSP_CORE" ]; then
    MAIN_EXTRA_CFG="${MAIN_EXTRA_CFG} MCX_ENABLE=1 MCX_TARGET_NODE=M55"
fi

ibrt_cmd="T=$TARGET_LIST CHIP=$CHIPID \
${MAIN_CORE_CFG} \
${MAIN_SYS_CFG} \
${BTH_CUSTOMER_CFG} \
${BES_LIB_DIR_CFG} \
${!chip_extra} \
${MAIN_USER_MACROS} \
${MAIN_EXTRA_CFG} \
$(main_dsp_cfg "$DSP_CORE") \
-j8"

################################### Build execution ###################################
# the user macros routed to dsp go on the selected dsp core; appended here
# (before the release GEN_LIB pass) so the generated dsp libs carry them too.
# They stay on the SELECTED dsp core in release mode as well: the "spread over
# every dsp core" release semantic covers the FEATURE macros (the libs are
# shared per arch), while extra=dsp is the user's explicit routing to the
# selected dspcore - the other dsp cores keep their plain GEN_LIB builds
if [ -n "$DSP_USER_MACROS" ]; then
    dsp_append "$DSP_CORE" "$DSP_USER_MACROS"
fi

if [[ "$RELEASE" == "release" ]]; then
    if [ -n "$BES_LIB_DIR_CFG" ]; then
        echo "release mode: remove old lib ($BES_LIB_DIR_CFG)"
        LIB_DIR="lib/bes/$PROJECT_LIB_ALIAS_NAME"
        rm -rf "$LIB_DIR"
    else
        echo "release mode: empty LIB_ALIAS_$CHIPID, no BES_LIB_DIR - keep the default lib dir untouched"
    fi

    echo "build lib (GEN_LIB=1) for all cores of $CHIPID"
    make $bootloader_build GEN_LIB=1
    build_dsp_cores GEN_LIB=1
    make $ibrt_cmd GEN_LIB=1
fi

make $bootloader_build
if [ -n "$DSP_CORE" ]; then
    # build only the selected dsp core (single dsp core test mode)
    build_dsp_core "$DSP_CORE"
fi
make $ibrt_cmd

echo ""
echo "=== Build commands ($CHIPID, family=$FAMILY) ==="
echo "lib dir    : ${BES_LIB_DIR_CFG:-none (empty LIB_ALIAS_$CHIPID, no BES_LIB_DIR)}"
echo "bootloader : make $bootloader_build"
echo ""
echo "ibrt       : make $ibrt_cmd"
echo ""
if [ -n "$DSP_CORE" ]; then
    echo "dspcore    : make $(dsp_core_cmd "$DSP_CORE")"
fi
echo ""
echo "Build Done."

################################### release script ###################################
if [[ "$RELEASE" == "release" ]]; then
    # git clean -d -fx
    DATE=`date +%F | sed 's/-//g'`
    commitid=`git rev-parse --short HEAD`
    . "$(dirname "$0")/relsw_ibrt_common.sh"
fi
################################### end of release script ###################################
