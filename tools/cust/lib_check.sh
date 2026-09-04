##################################### common prebuilt-libs pre-check #####################################
# Sourced by chip build scripts under tools/cust/ (build_*_cmd*.sh).
#
# Usage (insert right before the first real "make" of the script):
#   source "$(dirname "$0")/lib_check.sh"
#   bes_lib_check "bootloader"  "${bootloader_build}"
#   bes_lib_check "cp_subsys"   "${cp_subsys_build}"
#   ...
#   bes_lib_check_finish
#
# Each stage is dry-run probed with "make COMPILE_ONLY=1 -n -k -j <stage args>":
# link/genbin recipes degrade to no-ops and nothing executes, so the probe has no side
# effects. Unmakeable targets are collected from the "No rule" errors of scripts/build.mk
# / make itself and reported in two buckets, so the build fails fast with a clear list:
#   - *.a  : missing prebuilt libs (lib package incomplete / config mismatch)
#   - other: missing sources (partial source-code delivery, e.g. an obj-y file whose
#            .c was never delivered)
# Known limit: a *wildcard-discovered* source list that is partially delivered compiles
# fine but fails later at link with undefined references -- that is invisible to any
# dependency-graph dry-run and out of scope here.
#
# The probes are read-only, so all stages run in the background concurrently and
# bes_lib_check_finish() waits for them: wall time = slowest stage, not the sum.
#
# A stage is skipped automatically (with a one-line notice) when its command string
#   - contains GEN_LIB=1   (release mode: libs are generated from source), or
#   - has a clean/allclean goal (clean-only invocation), or
#   - is empty.
# so release/clean runs need no per-script condition and the skip stays visible.

BES_LIB_CHECK_FAILED=0
BES_LIB_CHECK_STARTED=
BES_LIB_CHECK_DIRS=
BES_LIB_CHECK_STAGES=()
BES_LIB_CHECK_LOGS=()
BES_LIB_CHECK_CMDS=()
BES_LIB_CHECK_PIDS=
BES_LIB_CHECK_T0=

bes_lib_check() {
    local stage="$1" build_cmd="$2"
    local probe_args="" tok log

    [ -z "${build_cmd// }" ] && return 0

    # release stage: libs are generated from source, nothing to pre-check
    case "${build_cmd}" in
        *"GEN_LIB=1"*)
            echo "[lib-check] ${stage}: skipped (GEN_LIB=1: release generates libs from source)"
            return 0 ;;
    esac

    # strip make goals (clean/allclean/all/lst): the probe evaluates the default build
    for tok in ${build_cmd}; do
        case "${tok}" in
            clean|allclean|all|lst) ;;
            *) probe_args="${probe_args} ${tok}" ;;
        esac
    done

    # clean-only invocation: no build will happen, nothing to pre-check
    case " ${build_cmd} " in
        *" clean "*|*" allclean "*)
            echo "[lib-check] ${stage}: skipped (clean-only invocation)"
            return 0 ;;
    esac

    if [ -z "${BES_LIB_CHECK_STARTED}" ]; then
        BES_LIB_CHECK_STARTED=1
        BES_LIB_CHECK_T0=$SECONDS
        echo "========================================"
        echo "[lib-check] dry-run pre-check of prebuilt libs"
        echo "========================================"
    fi

    # Pre-create out/<T>: under -n the Makefile "mkdir -p" is only printed, yet the
    # recursive "make -C out/<T>" DOES run and dies with "No such file or directory"
    # when the dir is missing (e.g. after a clean) -> probe silently reports OK.
    # The real build creates this dir anyway, so pre-creating it is side-effect free.
    local t_val
    t_val=$(printf '%s\n' ${probe_args} | sed -n 's/^T=//p')
    [ -n "${t_val}" ] && mkdir -p "out/${t_val}"

    log=$(mktemp /tmp/bes_lib_check.XXXXXX)
    BES_LIB_CHECK_STAGES+=("${stage}")
    BES_LIB_CHECK_LOGS+=("${log}")
    BES_LIB_CHECK_CMDS+=("${build_cmd}")
    # read-only dry-run: launch in background so stages probe concurrently
    ( make COMPILE_ONLY=1 -n -k -j16 ${probe_args} > "${log}" 2>&1 ) &
    BES_LIB_CHECK_PIDS="${BES_LIB_CHECK_PIDS} $!"
}

bes_lib_check_finish() {
    [ -z "${BES_LIB_CHECK_STARTED}" ] && return 0

    local i stage log miss_a miss_src lib_dir
    for i in ${BES_LIB_CHECK_PIDS}; do
        wait "${i}" 2>/dev/null
    done

    for i in "${!BES_LIB_CHECK_STAGES[@]}"; do
        stage="${BES_LIB_CHECK_STAGES[$i]}"
        log="${BES_LIB_CHECK_LOGS[$i]}"

        # Extract the TARGET of each "No rule" line, then bucket it by suffix:
        #   form 1: "*** Error: No rule is defined for target: <path>"
        #   form 2: "No rule to make target '<path>', needed by '<other>'"
        # Target-position extraction matters: form-2 lines also mention the *needing*
        # object, which must not be reported as missing.
        miss_a=$(grep -E "No rule (is defined for|to make) target" "${log}" \
            | sed -E -e 's/.*target: //' -e "s/.*target '//" -e "s/'.*//" \
            | sed 's:^\(\.\./\)*::' | grep -E '\.a$' | sort -u)
        # miss_src excludes out/: those are inter-stage artifacts (e.g. bth needs
        # out/cp_subsys/cp_subsys.bin) that earlier stages of the same run produce;
        # a parallel dry-run probe can never satisfy them, so they are not delivery gaps.
        miss_src=$(grep -E "No rule (is defined for|to make) target" "${log}" \
            | sed -E -e 's/.*target: //' -e "s/.*target '//" -e "s/'.*//" \
            | sed 's:^\(\.\./\)*::' | grep -vE '\.a$' | grep -v '^out/' | sort -u)

        # guard: a probe that died on a missing output dir must not pass as OK
        if [ -z "${miss_a}${miss_src}" ] && grep -q "No such file or directory" "${log}"; then
            echo "[lib-check] ${stage}: PROBE ERROR (make could not enter its output dir):"
            grep "No such file or directory" "${log}" | head -3 | sed 's/^/    ! /'
            BES_LIB_CHECK_FAILED=1
            rm -f "${log}"
            continue
        fi

        if [ -n "${miss_a}" ] || [ -n "${miss_src}" ]; then
            if [ -n "${miss_a}" ]; then
                echo "[lib-check] ${stage}: MISSING prebuilt libs:"
                echo "${miss_a}" | sed 's/^/    - /'
                lib_dir=$(printf '%s\n' ${BES_LIB_CHECK_CMDS[$i]} | tr ' ' '\n' | sed -n 's/^BES_LIB_DIR=//p')
                case " ${BES_LIB_CHECK_DIRS} " in
                    *" ${lib_dir} "*) ;;
                    *) BES_LIB_CHECK_DIRS="${BES_LIB_CHECK_DIRS} ${lib_dir}" ;;
                esac
            fi
            if [ -n "${miss_src}" ]; then
                echo "[lib-check] ${stage}: MISSING sources (source delivery incomplete):"
                echo "${miss_src}" | sed 's/^/    - /'
            fi
            BES_LIB_CHECK_FAILED=1
        else
            echo "[lib-check] ${stage}: OK"
        fi
        rm -f "${log}"
    done
    echo "[lib-check] probe finished in $((SECONDS-BES_LIB_CHECK_T0))s"

    if [ "${BES_LIB_CHECK_FAILED}" -eq 0 ]; then
        echo ""
        return 0
    fi
    echo ""
    echo "========================================================================"
    echo "Error: missing targets listed above, build aborted."
    for d in ${BES_LIB_CHECK_DIRS}; do
        [ -n "$d" ] && echo "Lib dir: ${d}"
    done
    echo "Hint: *.a   -> fetch the lib package matching this build config;"
    echo "             options like stereo_open/anc/enc/lea/decoder change lib names."
    echo "      other -> source-code delivery is incomplete, restore the listed files."
    echo "========================================================================"
    exit 1
}
