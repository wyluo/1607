#!/bin/bash
############################ gerrit_pick.sh ############################
# Generic gerrit change pick (cherry-pick)/revert tool, decoupled from any
# specific build flow, reusable by any project script.
#
# Usage:
#   gerrit_pick.sh pick   <change-url> [<change-url> ...] [options]   # pick and cherry-pick (any failure reverts all, exit 1)
#   gerrit_pick.sh revert [options]                                   # revert all picks per the state file (idempotent, direct success with no state)
#   gerrit_pick.sh status [options]                                   # show the current pick state
#
# Options:
#   --root <dir>      project root (default: search upward from cwd for .repo/ or manifest.xml or .git/)
#   --state <file>    state file (default: <root>/.gerrit_pick_state)
#   --map <proj=dir>  manual gerrit project -> local repo dir mapping (highest priority, repeatable)
#
# Repo dir location (supports both repo multi-repo and plain git single-repo layouts):
#   1) explicit --map mapping wins;
#   2) manifest: check <root>/manifest.xml, .repo/manifests/default.xml, .repo/manifest.xml in order,
#      locate by the path= attribute of <project name="..."> (path="." means the root dir, missing path= means <name>);
#   3) neither: if the origin URL of <root>/.git ends with the project (or its last segment), use the root dir.
#
# pick flow (per url):
#   parse project/change number -> locate repo -> ls-remote for the latest patchset ->
#   git fetch origin refs/changes/<ll>/<num>/<ps> -> git cherry-pick;
#   successful entries are recorded into the state file; if a leftover state file exists at pick start
#   (previous abnormal interruption), revert it automatically first.
# Already-merged check (after fetch, before cherry-pick, to avoid re-picking merged changes causing conflicts/empty commits):
#   1) the commit is already an ancestor of HEAD (the branch sync already brought the merged commit in);
#   2) patch-id equivalent (rebased when merged, sha changed but patch content identical);
#   3) same Change-Id already in HEAD history (merged with conflict adjustments, content not fully identical).
#   Any hit skips that change (not recorded into the state file, no revert needed);
#   an empty cherry-pick commit (now empty) is likewise treated as "already merged" and skipped, not a failure.
# Conflict handling (on pick failure the script leaves no conflict site: auto abort + revert picked items + skip build):
#   - pre-check: patch files overlap local uncommitted modifications -> error early and list the files;
#     commit/stash those local modifications first, then rerun;
#   - real conflict: print the conflict files and resolution commands:
#       cd <repo> && git cherry-pick <sha>
#       # after editing <<<<<<< ======= >>>>>>>: git add <files> && git cherry-pick --continue
#     Keep the Change-Id in the commit message when resolving, so later auto picks detect it as already applied and skip;
#     to undo a manually resolved pick: git revert <that commit>.
# revert flow: in reverse order git revert <pick> + git reset --soft back to the pre-pick HEAD,
#   does not touch other uncommitted working tree changes; the state file is deleted only when all succeed,
#   failed entries are kept for retry; stale entries (pick no longer present in HEAD,
#   e.g. the tree was reset manually after an interrupted run) are dropped as already reverted.
#
# Environment:
#   GERRIT_PICK_KNOWN_HOSTS  ssh host fingerprint file (default ~/.ssh/known_hosts.gerrit_pick,
#                            auto-accepts the gerrit server fingerprint on first use, verifies every time after)
############################ gerrit_pick.sh ############################

MODE=""
PROJ_ROOT=""
STATE_FILE=""
URLS=()
MAPS=()

log() { echo "[gerrit-pick] $*"; }
err() { echo "[gerrit-pick] ERROR: $*" >&2; }

usage() {
    echo "Usage:"
    echo "  $0 pick   <change-url> [<change-url> ...] [--root DIR] [--state FILE] [--map PROJ=DIR]..."
    echo "  $0 revert [--root DIR] [--state FILE]"
    echo "  $0 status [--root DIR] [--state FILE]"
    echo "See header comment of this file for details."
}

find_root() {   # search upward from cwd for the project root (covers both repo multi-repo and plain git repo)
    local d="$PWD"
    while :; do
        if [ -d "$d/.repo" ] || [ -f "$d/manifest.xml" ] || [ -d "$d/.git" ]; then
            printf '%s\n' "$d"
            return 0
        fi
        [ "$d" = "/" ] && return 1
        d=$(dirname "$d")
    done
}

parse_url() {   # $1=change url -> PICK_PROJ / PICK_NUM
    PICK_PROJ=$(printf '%s\n' "$1" | sed -n -e 's|.*[/.]c/||' -e 's|/[+]/[0-9][0-9]*.*$||p')
    PICK_NUM=$(printf '%s\n' "$1" | sed -n 's|.*/[+]/\([0-9][0-9]*\).*|\1|p')
    [ -n "$PICK_PROJ" ] && [ -n "$PICK_NUM" ]
}

resolve_repo() {    # $1=gerrit project -> stdout: local repo dir
    local proj="$1" name cand dir line path mf
    # 1) explicit --map mapping wins
    for cand in "${MAPS[@]}"; do
        if [ "${cand%%=*}" = "$proj" ]; then
            dir="${cand#*=}"
            if [ ! -d "$dir/.git" ]; then
                err "--map target '$dir' is not a git repo"
                return 1
            fi
            printf '%s\n' "$dir"
            return 0
        fi
    done
    name="${proj##*/}"
    # 2) manifest mapping (repo multi-repo layout)
    for mf in "$PROJ_ROOT/manifest.xml" "$PROJ_ROOT/.repo/manifests/default.xml" "$PROJ_ROOT/.repo/manifest.xml"; do
        [ -f "$mf" ] || continue
        line=$(grep -E "<project[[:space:]][^>]*name=\"${name}\"" "$mf" | head -n 1)
        [ -z "$line" ] && continue
        path=$(printf '%s\n' "$line" | sed -n 's|.*[[:space:]]path="\([^"]*\)".*|\1|p')
        [ -z "$path" ] && path="$name"
        case "$path" in
            ".") printf '%s\n' "$PROJ_ROOT" ;;
            /*)  printf '%s\n' "$path" ;;
            *)   printf '%s\n' "$PROJ_ROOT/$path" ;;
        esac
        return 0
    done
    # 3) plain git single-repo layout: the root origin URL matches the gerrit project
    if [ -d "$PROJ_ROOT/.git" ]; then
        dir=$(git -C "$PROJ_ROOT" config --get remote.origin.url 2>/dev/null)
        case "$dir" in
            */"$proj"|*/"$proj".git|*/"$name"|*/"$name".git)
                printf '%s\n' "$PROJ_ROOT"
                return 0
                ;;
        esac
    fi
    err "cannot resolve local repo dir for gerrit project '$proj' (use --map proj=dir)"
    return 1
}

fetch_change() {    # $1=repo dir $2=change num -> FETCHED_SHA
    local repo="$1" num="$2" ll="${2: -2}" refs best ps
    refs=$(git -C "$repo" ls-remote origin "refs/changes/${ll}/${num}/*") || return 1
    best=$(printf '%s\n' "$refs" | awk -F'\t' '
        { n = split($2, a, "/"); ps = a[n];
          if (ps != "meta" && ps != "" && ps+0 > max) { max = ps+0; sha = $1 } }
        END { if (max > 0) print max, sha }')
    if [ -z "$best" ]; then
        err "no patchset ref found for change $num"
        return 1
    fi
    ps=${best%% *}
    log "change $num: fetch latest patchset $ps from origin"
    git -C "$repo" fetch origin "refs/changes/${ll}/${num}/${ps}" || return 1
    FETCHED_SHA=$(git -C "$repo" rev-parse FETCH_HEAD) || return 1
    log "change $num: fetched commit $FETCHED_SHA"
}

change_already_applied() {   # $1=repo $2=fetched commit; rc: 0=already merged (skip) 1=not merged (continue pick)
    local repo="$1" sha="$2" cid found
    # 1) the commit itself is already in HEAD history (branch sync brought it in)
    if git -C "$repo" merge-base --is-ancestor "$sha" HEAD 2>/dev/null; then
        log "merge check: commit $sha is already an ancestor of HEAD"
        return 0
    fi
    # 2) patch-id equivalent (commit was rebased, sha changed, but the patch content is identical)
    if git -C "$repo" cherry HEAD "$sha" 2>/dev/null | grep -Eq "^-[[:space:]]*${sha}\$"; then
        log "merge check: equivalent patch of $sha already in HEAD history"
        return 0
    fi
    # 3) same Change-Id already in HEAD history (merged with conflict adjustments, content not fully identical)
    cid=$(git -C "$repo" log -1 --format=%B "$sha" 2>/dev/null | grep -oE "Change-Id: I[0-9a-fA-F]+" | head -n 1)
    if [ -n "$cid" ]; then
        found=$(git -C "$repo" log -F --grep="$cid" -n 1 --format=%H HEAD 2>/dev/null)
        if [ -n "$found" ]; then
            log "merge check: Change-Id $cid already in HEAD history ($found)"
            return 0
        fi
    fi
    return 1
}

check_local_overlap() {  # $1=repo $2=fetched commit; rc: 0=would block cherry-pick (report early) 1=can continue
    local repo="$1" sha="$2" pick_files local_mods overlap
    # 0) staged uncommitted content: cherry-pick needs a clean index (regardless of whether it relates to the patch)
    if ! git -C "$repo" diff --quiet --cached HEAD 2>/dev/null; then
        err "repo has staged uncommitted changes, cherry-pick requires a clean index:"
        git -C "$repo" diff --name-only --cached HEAD 2>/dev/null | head -n 20 | sed 's/^/[gerrit-pick]     /' >&2
        err "commit them or unstage (git reset) first, then rerun"
        return 0
    fi
    pick_files=$(git -C "$repo" diff --name-only "${sha}^" "$sha" 2>/dev/null) || return 1
    [ -z "$pick_files" ] && return 1
    local_mods=$( (git -C "$repo" diff --name-only HEAD; git -C "$repo" diff --name-only --cached HEAD) 2>/dev/null | sort -u)
    [ -z "$local_mods" ] && return 1
    overlap=$(comm -12 <(printf '%s\n' "$pick_files" | sort -u) <(printf '%s\n' "$local_mods" | sort -u))
    if [ -n "$overlap" ]; then
        err "patch of this change touches files with local uncommitted modifications, cherry-pick would fail:"
        printf '%s\n' "$overlap" | sed 's/^/[gerrit-pick]     /' >&2
        err "resolve first: commit/stash those local modifications, then rerun"
        return 0
    fi
    return 1
}

apply_pick() {  # $1=repo $2=commit $3=label; rc: 0=picked 1=failed 2=empty commit (treated as already merged, skip)
    local repo="$1" sha="$2" label="$3" orig out conflicts
    orig=$(git -C "$repo" rev-parse HEAD) || return 1
    log "$label: cherry-pick $sha onto $(git -C "$repo" rev-parse --abbrev-ref HEAD) @ $orig"
    if ! out=$(git -C "$repo" cherry-pick "$sha" 2>&1); then
        if printf '%s\n' "$out" | grep -q "now empty"; then
            git -C "$repo" cherry-pick --abort 2>/dev/null
            log "$label: cherry-pick is empty -> patch already in HEAD, skip"
            return 2
        fi
        err "cherry-pick $label failed in $repo"
        printf '%s\n' "$out" | head -n 10 >&2
        conflicts=$(git -C "$repo" status --porcelain 2>/dev/null | grep -E "^(UU|AA|DD|AU|UA|DU|UD)" | head -n 20)
        if [ -n "$conflicts" ]; then
            echo "[gerrit-pick] conflict files:" >&2
            printf '%s\n' "$conflicts" >&2
            echo "[gerrit-pick] resolve manually (script has cleaned the conflict state), then rebuild:" >&2
            echo "[gerrit-pick]   cd $repo" >&2
            echo "[gerrit-pick]   git cherry-pick $sha" >&2
            echo "[gerrit-pick]   # edit <<<<<<< ======= >>>>>>> blocks, then:" >&2
            echo "[gerrit-pick]   git add <files> && git cherry-pick --continue" >&2
            echo "[gerrit-pick] note: keep the Change-Id line in the commit message," >&2
            echo "[gerrit-pick]       so future auto-picks detect it as already applied and skip; to undo: git revert <commit>" >&2
        else
            echo "[gerrit-pick] git status (first 20 lines):" >&2
            git -C "$repo" status --porcelain | head -n 20 >&2
        fi
        git -C "$repo" cherry-pick --abort 2>/dev/null
        return 1
    fi
    printf '%s|%s|%s\n' "$repo" "$sha" "$orig" >> "$STATE_FILE"
}

do_revert() {   # revert in reverse order per the state file; delete the state file only when all succeed, keep failed entries for retry
    local rc=0 failed="" line repo sha orig reversed
    if [ ! -f "$STATE_FILE" ]; then
        log "nothing to revert (no state file: $STATE_FILE)"
        return 0
    fi
    reversed=$(awk '{a[NR]=$0} END {for (i=NR;i>=1;i--) print a[i]}' "$STATE_FILE")
    while IFS= read -r line; do
        repo="${line%%|*}"
        rest="${line#*|}"
        sha="${rest%%|*}"
        orig="${rest#*|}"
        [ -z "$repo" ] && continue
        # stale entry: the pick is no longer present in HEAD (tree reset manually,
        # or a previous revert already removed it) -> nothing to undo, drop the entry
        if ! change_already_applied "$repo" "$sha"; then
            log "stale entry: pick $sha not present in $(basename "$repo"), drop it"
            continue
        fi
        log "revert $(basename "$repo"): $sha (restore HEAD=$orig)"
        git -C "$repo" cherry-pick --abort 2>/dev/null
        if git -C "$repo" revert --no-edit "$sha"; then
            git -C "$repo" reset --soft "$orig" || rc=1
        else
            git -C "$repo" revert --abort 2>/dev/null
            err "revert failed in $repo, kept entry in state file; fix manually:"
            err "  cd $repo && git status && git revert --abort"
            failed+="$line"$'\n'
            rc=1
        fi
    done <<< "$reversed"
    if [ -n "$failed" ]; then
        printf '%s' "$failed" > "$STATE_FILE"
    else
        rm -f "$STATE_FILE"
    fi
    return $rc
}

do_pick() {
    if [ ${#URLS[@]} -eq 0 ]; then
        err "pick needs at least one change url"
        return 1
    fi
    # revert leftover picks from a previous interrupted run first (do_revert is an idempotent no-op when no state file exists)
    if [ -f "$STATE_FILE" ]; then
        log "WARNING: leftover pick state from an interrupted run, reverting it first ..."
        do_revert || err "leftover revert had failures, continuing with fresh pick"
    fi
    local url repo
    for url in "${URLS[@]}"; do
        log "===== $url ====="
        if ! parse_url "$url"; then
            err "cannot parse change url: $url"
            do_revert
            return 1
        fi
        if ! repo=$(resolve_repo "$PICK_PROJ"); then
            do_revert
            return 1
        fi
        log "$PICK_PROJ -> $repo"
        if ! fetch_change "$repo" "$PICK_NUM"; then
            err "fetch change $PICK_NUM ($PICK_PROJ) failed"
            do_revert
            return 1
        fi
        if change_already_applied "$repo" "$FETCHED_SHA"; then
            log "$PICK_PROJ#$PICK_NUM: skip pick (already merged in local repo)"
            continue
        fi
        if check_local_overlap "$repo" "$FETCHED_SHA"; then
            do_revert
            return 1
        fi
        apply_pick "$repo" "$FETCHED_SHA" "$PICK_PROJ#$PICK_NUM"
        case $? in
            0) ;;
            1) do_revert; return 1 ;;
            2) log "$PICK_PROJ#$PICK_NUM: skip pick (empty pick -> already applied)" ;;
        esac
    done
    log "all changes picked ok"
    return 0
}

do_status() {
    if [ -f "$STATE_FILE" ]; then
        log "state file: $STATE_FILE"
        cat "$STATE_FILE"
    else
        log "no state file: $STATE_FILE"
    fi
}

############################ main ############################
while [ $# -gt 0 ]; do
    case "$1" in
        pick|revert|status)
        MODE="$1"
        shift
        ;;
        --root)
        PROJ_ROOT="$2"
        shift 2
        ;;
        --state)
        STATE_FILE="$2"
        shift 2
        ;;
        --map)
        MAPS+=("$2")
        shift 2
        ;;
        -h|--help)
        usage
        exit 0
        ;;
        http://*|https://*)
        URLS+=("$1")
        shift
        ;;
        *)
        err "unknown argument: $1"
        usage
        exit 1
        ;;
    esac
done

if [ -z "$MODE" ]; then
    usage
    exit 1
fi

if [ -z "$STATE_FILE" ]; then
    if [ -z "$PROJ_ROOT" ]; then
        PROJ_ROOT=$(find_root) || { err "cannot locate project root from $PWD (use --root)"; exit 1; }
    fi
    STATE_FILE="$PROJ_ROOT/.gerrit_pick_state"
fi

# gerrit-vdi HTTPS needs auth, so fetch goes through the repo's own origin (ssh);
# the host fingerprint is recorded separately (auto-accepted on first use, verified
# every time after), and does not touch the user's own known_hosts.
GERRIT_PICK_KNOWN_HOSTS="${GERRIT_PICK_KNOWN_HOSTS:-$HOME/.ssh/known_hosts.gerrit_pick}"
mkdir -p "$(dirname "$GERRIT_PICK_KNOWN_HOSTS")"
export GIT_SSH_COMMAND="${GIT_SSH_COMMAND:-ssh -o UserKnownHostsFile=$GERRIT_PICK_KNOWN_HOSTS -o StrictHostKeyChecking=accept-new}"

case "$MODE" in
    pick)   do_pick ;;
    revert) do_revert ;;
    status) do_status ;;
esac
exit $?
