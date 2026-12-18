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
#   --state <file>    state file (default: <root>/.git/gerrit_pick_state when <root>/.git is a
#                     directory, otherwise <root>/.gerrit_pick_state; a legacy
#                     <root>/.gerrit_pick_state is migrated automatically)
#   --map <proj=dir>  manual gerrit project -> local repo dir mapping (highest priority, repeatable)
#
# Change url forms:
#   https://<gerrit>/c/<project>/+/<change>         -> pick the latest patchset
#   https://<gerrit>/c/<project>/+/<change>/<ps>    -> pick the given patchset
#
# Repo dir location (supports both repo multi-repo and plain git single-repo layouts):
#   1) explicit --map mapping wins;
#   2) manifest: check <root>/manifest.xml, .repo/manifests/default.xml, .repo/manifest.xml in order,
#      locate by the path= attribute of <project name="..."> (name may be the full
#      "group/project" or the bare project basename; path="." means the root dir,
#      missing path= means <name>);
#   3) neither: if the origin URL of <root>/.git ends with the project (or its last segment), use the root dir.
#
# pick flow (per url):
#   parse project/change number(optional patchset) -> locate repo -> ls-remote for the
#   wanted/latest patchset -> git fetch origin refs/changes/<ll>/<num>/<ps> -> git cherry-pick;
#   successful entries are recorded into the state file; if a leftover state file exists at pick start
#   (previous abnormal interruption) it is reverted first, and a revert failure aborts the pick
#   (never pick on top of a half-reverted tree).
#   Changes reverted earlier in the same run are picked again even though their old commits are
#   still in history.
# Already-merged check (after fetch, before cherry-pick, to avoid re-picking merged changes causing conflicts/empty commits):
#   1) the commit is already an ancestor of HEAD (the branch sync already brought the merged commit in);
#   2) patch-id equivalent (rebased when merged, sha changed but patch content identical);
#   3) same Change-Id trailer already in HEAD history (line-anchored trailer match, quoted text in commit
#      bodies does not count; commits reverted afterwards no longer count as applied).
#   Any hit skips that change (not recorded into the state file, no revert needed);
#   an empty cherry-pick commit (now empty) is likewise treated as "already merged" and skipped, not a failure.
# Conflict handling (on pick failure the script leaves no conflict site: auto abort + revert picked items + skip build):
#   - pre-check: a cherry-pick/merge already in progress blocks the pick;
#   - pre-check: staged uncommitted content blocks the pick (cherry-pick requires a clean index);
#   - pre-check: patch files overlap local uncommitted modifications or untracked files -> error early and list the files;
#     commit/stash/remove those first, then rerun;
#   - real conflict: print the conflict files and resolution commands:
#       cd <repo> && git cherry-pick <sha>
#       # after editing <<<<<<< ======= >>>>>>>: git add <files> && git cherry-pick --continue
#     Keep the Change-Id in the commit message when resolving, so later auto picks detect it as already applied and skip;
#     to undo a manually resolved pick: git revert <that commit>.
#
# State file format (one pick per line, written only after a successful cherry-pick):
#   <repo dir>|<local pick commit sha>|<HEAD before pick>|<remote change commit sha>
#   Legacy 3-field lines <repo dir>|<sha>|<HEAD before pick> are still understood.
#
# revert flow: in reverse order git revert <pick>; when the pick was the only commit on top of its
#   recorded pre-pick HEAD and the revert restores that exact tree, HEAD is reset --soft back to the
#   pre-pick HEAD (no trace left, clean tree); if later commits exist on top (or the revert result
#   differs), a revert commit is kept instead so later work is never dropped.
#   Uncommitted working tree changes are not touched; the state file is deleted only when all succeed,
#   failed entries are kept for retry; stale entries (pick no longer present in HEAD,
#   e.g. the tree was reset manually after an interrupted run) are dropped as already reverted.
#   Per-entry pre-check before git revert: a cherry-pick/merge in progress, staged uncommitted content,
#   or revert files that overlap local uncommitted modifications or untracked files -> report and keep
#   the entry for retry (never aborts an in-progress cherry-pick of the user).
#   Failed entries keep their original state-file order, so a retry reverts in the right sequence.
#   Legacy state entries (3 fields, remote sha recorded by the old implementation) revert the local
#   cherry-pick commit located by Change-Id / patch-id (or by the orig position when the remote object
#   was pruned); a pick already reverted by an interrupted run (including old-style revert commits that
#   reference the remote sha) is detected by patch-id and dropped instead of being reverted twice;
#   malformed lines or unavailable repo dirs are reported and kept for manual fix.
#
# Concurrency: pick/revert take an exclusive lock (<state file>.lock); a stale lock whose owner
#   process is gone is taken over automatically.
#
# Environment:
#   GERRIT_PICK_KNOWN_HOSTS  ssh host fingerprint file (default ~/.ssh/known_hosts.gerrit_pick,
#                            auto-accepts the gerrit server fingerprint on first use, verifies every time after)
############################ gerrit_pick.sh ############################

MODE=""
PROJ_ROOT=""
STATE_FILE=""
STATE_FILE_GIVEN=""
URLS=()
MAPS=()
PICK_PROJ=""
PICK_NUM=""
PICK_PS=""
LOCK_DIR=""
REVERTED_SHAS=""
REVERTED_CIDS=""

log() { echo "[gerrit-pick] $*"; }
err() { echo "[gerrit-pick] ERROR: $*" >&2; }

usage() {
    echo "Usage:"
    echo "  $0 pick   <change-url> [<change-url> ...] [--root DIR] [--state FILE] [--map PROJ=DIR]..."
    echo "  $0 revert [--root DIR] [--state FILE]"
    echo "  $0 status [--root DIR] [--state FILE]"
    echo "  url: https://<gerrit>/c/<project>/+/<change>[/<patchset>] (no patchset -> latest)"
    echo "See header comment of this file for details."
}

find_root() {   # search upward from cwd for the project root (covers both repo multi-repo and plain git repo)
    local d="$PWD"
    while :; do
        if [ -d "$d/.repo" ] || [ -f "$d/manifest.xml" ] || [ -e "$d/.git" ]; then
            printf '%s\n' "$d"
            return 0
        fi
        [ "$d" = "/" ] && return 1
        d=$(dirname "$d")
    done
}

default_state_file() {   # keep the state out of the git working tree whenever possible (worktree/submodule safe)
    local gd
    gd=$(git -C "$PROJ_ROOT" rev-parse --absolute-git-dir 2>/dev/null)
    if [ -n "$gd" ]; then
        printf '%s\n' "$gd/gerrit_pick_state"
    else
        printf '%s\n' "$PROJ_ROOT/.gerrit_pick_state"
    fi
}

migrate_legacy_state() {   # legacy <root>/.gerrit_pick_state -> new default path (.git/), content kept as-is
    local legacy="$PROJ_ROOT/.gerrit_pick_state"
    [ -f "$legacy" ] || return 0
    [ "$legacy" != "$STATE_FILE" ] || return 0
    if [ -f "$STATE_FILE" ]; then
        log "WARNING: both legacy state file ($legacy) and current state file ($STATE_FILE) exist; using $STATE_FILE, legacy file left untouched"
        return 0
    fi
    mv "$legacy" "$STATE_FILE" 2>/dev/null && log "migrated legacy state file: $legacy -> $STATE_FILE"
}

acquire_lock() {
    local pid i stale
    LOCK_DIR="${STATE_FILE}.lock"
    if mkdir "$LOCK_DIR" 2>/dev/null; then
        printf '%s\n' "$$" > "$LOCK_DIR/pid"
        return 0
    fi
    # the creator may not have written its pid file yet: retry briefly before treating the lock as stale
    pid=""
    i=0
    while [ $i -lt 10 ]; do
        pid=$(cat "$LOCK_DIR/pid" 2>/dev/null)
        [ -n "$pid" ] && break
        [ -d "$LOCK_DIR" ] || break
        sleep 0.2 2>/dev/null || sleep 1
        i=$((i + 1))
    done
    if [ -n "$pid" ] && kill -0 "$pid" 2>/dev/null; then
        err "another gerrit_pick.sh is running (pid $pid, lock: $LOCK_DIR)"
        return 1
    fi
    log "stale lock found (pid ${pid:-unknown} is gone), taking over: $LOCK_DIR"
    # atomic takeover: rename the stale lock dir away first, only one process wins the rename
    stale="${LOCK_DIR}.stale.$$"
    rm -rf "$stale"
    if mv "$LOCK_DIR" "$stale" 2>/dev/null; then
        rm -rf "$stale"
    fi
    if mkdir "$LOCK_DIR" 2>/dev/null; then
        printf '%s\n' "$$" > "$LOCK_DIR/pid"
        return 0
    fi
    err "cannot acquire lock: $LOCK_DIR"
    return 1
}

release_lock() {
    local pid
    if [ -n "$LOCK_DIR" ]; then
        pid=$(cat "$LOCK_DIR/pid" 2>/dev/null)
        # only remove the lock we own (it may have been taken over by another process)
        if [ -z "$pid" ] || [ "$pid" = "$$" ]; then
            rm -rf "$LOCK_DIR"
        fi
    fi
    LOCK_DIR=""
}

list_has() {   # $1=word $2=space separated list
    case " $2 " in
        *" $1 "*) return 0 ;;
    esac
    return 1
}

parse_url() {   # $1=change url -> PICK_PROJ / PICK_NUM / PICK_PS (optional patchset)
    local url="$1" path tail num ps
    PICK_PROJ=""; PICK_NUM=""; PICK_PS=""
    # suffix after the last "/+/": "<num>" or "<num>/<ps>[/...]"
    tail="${url##*/+/}"
    [ "$tail" = "$url" ] && return 1
    num="${tail%%[!0-9]*}"
    [ -z "$num" ] && return 1
    ps=""
    case "$tail" in
        "${num}/"*)
            tail="${tail#"$num"/}"
            ps="${tail%%[!0-9]*}"
            ;;
    esac
    # drop scheme://authority first (keep the leading /), then take everything after the FIRST /c/ so a
    # project path containing a "/c/" segment (e.g. group/c/name) is not truncated
    path=$(printf '%s\n' "$url" | sed 's|^[a-zA-Z][a-zA-Z0-9+.-]*://[^/]*||')
    case "$path" in
        *"/c/"*) PICK_PROJ="${path#*/c/}" ;;
        *) PICK_PROJ="" ;;
    esac
    if [ -n "$PICK_PROJ" ]; then
        # keep only the part before "/+/<num>"
        case "$PICK_PROJ" in
            *"/+/${num}"*) PICK_PROJ="${PICK_PROJ%%/+/${num}*}" ;;
            *) PICK_PROJ="" ;;
        esac
    fi
    PICK_NUM="$num"
    PICK_PS="$ps"
    [ -n "$PICK_PROJ" ] && [ -n "$PICK_NUM" ]
}

resolve_repo() {    # $1=gerrit project -> stdout: local repo dir
    local proj="$1" name cand dir line path mf
    # 1) explicit --map mapping wins
    for cand in "${MAPS[@]}"; do
        if [ "${cand%%=*}" = "$proj" ]; then
            dir="${cand#*=}"
            if ! git -C "$dir" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
                err "--map target '$dir' is not a git repo"
                return 1
            fi
            dir=$(cd "$dir" && pwd)
            printf '%s\n' "$dir"
            return 0
        fi
    done
    name="${proj##*/}"
    # 2) manifest mapping (repo multi-repo layout): project name may be "group/name" or bare "name"
    for mf in "$PROJ_ROOT/manifest.xml" "$PROJ_ROOT/.repo/manifests/default.xml" "$PROJ_ROOT/.repo/manifest.xml"; do
        [ -f "$mf" ] || continue
        line=$(awk -v proj="$proj" -v name="$name" '
            /<project[[:space:]]/ {
                if (match($0, /name="[^"]*"/)) {
                    v = substr($0, RSTART + 6, RLENGTH - 7)
                    if (v == proj || v == name || substr(v, length(v) - length(name)) == "/" name) {
                        print
                        exit
                    }
                }
            }' "$mf")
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
    if git -C "$PROJ_ROOT" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        dir=$(git -C "$PROJ_ROOT" config --get remote.origin.url 2>/dev/null)
        case "$dir" in
            */"$proj"|*/"$proj".git)
                printf '%s\n' "$PROJ_ROOT"
                return 0
                ;;
            */"$name"|*/"$name".git)
                log "WARNING: origin ($dir) matches project '$proj' only by repository basename '$name'; use --map $proj=<dir> if this is the wrong repo"
                printf '%s\n' "$PROJ_ROOT"
                return 0
                ;;
        esac
    fi
    err "cannot resolve local repo dir for gerrit project '$proj' (use --map proj=dir)"
    return 1
}

fetch_change() {    # $1=repo dir $2=change num $3=wanted patchset (optional) -> FETCHED_SHA
    local repo="$1" num="$2" ps_req="${3:-}" ll refs best ps
    ll=$(printf '%02d' "$((10#$num % 100))")
    if [ -n "$ps_req" ]; then
        ps="$ps_req"
        refs=$(git -C "$repo" ls-remote origin "refs/changes/${ll}/${num}/${ps}") || return 1
        if [ -z "$refs" ]; then
            err "patchset $ps not found for change $num (refs/changes/${ll}/${num}/${ps})"
            return 1
        fi
        log "change $num: fetch patchset $ps requested by url"
    else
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
    fi
    git -C "$repo" fetch origin "refs/changes/${ll}/${num}/${ps}" || return 1
    FETCHED_SHA=$(git -C "$repo" rev-parse FETCH_HEAD) || return 1
    log "change $num: fetched commit $FETCHED_SHA"
}

change_id_of() {   # $1=repo $2=commit -> stdout: Change-Id value (trailer line only) or empty
    git -C "$1" log -1 --format=%B "$2" 2>/dev/null \
        | sed -n 's/^Change-Id: \(I[0-9a-fA-F][0-9a-fA-F]*\).*/\1/p' | head -n 1
}

change_reverted() {   # $1=repo $2=commit whose change is tested $3=only scan commits after this sha (""=whole HEAD history); rc 0=reverted afterwards
    local repo="$1" sha="$2" from="$3" range rev pid_sha pid_rev
    if [ -n "$from" ]; then
        range="${from}..HEAD"
    else
        range="HEAD"
    fi
    pid_sha=$(git -C "$repo" show "$sha" 2>/dev/null | git -C "$repo" patch-id --stable 2>/dev/null | awk '{print $1}')
    for rev in $(git -C "$repo" log "$range" --format=%B 2>/dev/null \
        | sed -n 's/^This reverts commit \([0-9a-fA-F][0-9a-fA-F]*\)\.\{0,1\}$/\1/p' | head -n 50); do
        [ "$rev" = "$sha" ] && return 0
        if [ -n "$pid_sha" ]; then
            pid_rev=$(git -C "$repo" show "$rev" 2>/dev/null | git -C "$repo" patch-id --stable 2>/dev/null | awk '{print $1}')
            if [ -n "$pid_rev" ] && [ "$pid_rev" = "$pid_sha" ]; then
                return 0
            fi
        fi
    done
    return 1
}

change_already_applied() {   # $1=repo $2=fetched commit; rc: 0=already merged (skip) 1=not merged (continue pick)
    local repo="$1" sha="$2" cid x
    # 1) the commit itself is already in HEAD history (branch sync brought it in);
    #    a commit that was reverted afterwards does not count as applied
    if git -C "$repo" merge-base --is-ancestor "$sha" HEAD 2>/dev/null; then
        if change_reverted "$repo" "$sha" "$sha"; then
            log "merge check: commit $sha is an ancestor of HEAD but reverted afterwards -> not applied"
            return 1
        fi
        log "merge check: commit $sha is already an ancestor of HEAD"
        return 0
    fi
    # 2) same Change-Id trailer already in HEAD history (merged with conflict adjustments, content not fully identical)
    #    line-anchored trailer match (quoted Change-Ids in commit bodies do not count);
    #    a matching commit that was reverted afterwards does not count as applied.
    #    Checked BEFORE the patch-id check: a reverted pick commit still has the same patch-id in history,
    #    so the patch-id check alone would wrongly skip a re-pick after a kept revert commit.
    #    change_reverted matches both "This reverts commit <local pick>" and legacy revert commits
    #    that reference the remote sha instead of the local cherry-pick commit.
    cid=$(change_id_of "$repo" "$sha")
    if [ -n "$cid" ]; then
        x=$(git -C "$repo" log HEAD --format=%H --extended-regexp --grep="^Change-Id: ${cid}\$" -n 1 2>/dev/null)
        if [ -n "$x" ]; then
            if change_reverted "$repo" "$x" "$x" || change_reverted "$repo" "$sha" "$x"; then
                log "merge check: Change-Id trailer $cid was applied at $x but reverted afterwards -> not applied"
                return 1
            fi
            log "merge check: Change-Id trailer $cid already in HEAD history ($x)"
            return 0
        fi
    fi
    # 3) patch-id equivalent (commit was rebased, sha changed, but the patch content is identical);
    #    no Change-Id trailer found, so also check whether the equivalent patch was reverted afterwards
    if git -C "$repo" cherry HEAD "$sha" 2>/dev/null | grep -Eq "^-[[:space:]]*${sha}\$"; then
        if change_reverted "$repo" "$sha" ""; then
            log "merge check: equivalent patch of $sha was in HEAD history but reverted afterwards -> not applied"
            return 1
        fi
        log "merge check: equivalent patch of $sha already in HEAD history"
        return 0
    fi
    return 1
}

find_legacy_pick_commit() {   # $1=repo $2=remote commit sha $3=orig(pre-pick HEAD); stdout=local pick commit sha or empty
    local repo="$1" sha="$2" orig="$3" cid x range cand pid_sha pid_rev
    # 1) same Change-Id trailer: newest matching commit in HEAD is the local cherry-pick of this change
    cid=$(change_id_of "$repo" "$sha")
    if [ -n "$cid" ]; then
        x=$(git -C "$repo" log HEAD --format=%H --extended-regexp --grep="^Change-Id: ${cid}\$" -n 1 2>/dev/null)
        if [ -n "$x" ]; then
            printf '%s\n' "$x"
            return 0
        fi
    fi
    # 2) patch-id equivalent (local cherry-pick was edited during conflict resolution or Change-Id was dropped):
    #    search newest-first in orig..HEAD when possible, otherwise the recent HEAD history
    pid_sha=$(git -C "$repo" show "$sha" 2>/dev/null | git -C "$repo" patch-id --stable 2>/dev/null | awk '{print $1}')
    [ -z "$pid_sha" ] && return 1
    if [ -n "$orig" ] && git -C "$repo" merge-base --is-ancestor "$orig" HEAD 2>/dev/null; then
        range="${orig}..HEAD"
    else
        range="HEAD"
    fi
    for cand in $(git -C "$repo" rev-list "$range" 2>/dev/null | head -n 200); do
        pid_rev=$(git -C "$repo" show "$cand" 2>/dev/null | git -C "$repo" patch-id --stable 2>/dev/null | awk '{print $1}')
        if [ -n "$pid_rev" ] && [ "$pid_rev" = "$pid_sha" ]; then
            printf '%s\n' "$cand"
            return 0
        fi
    done
    return 1
}

check_local_overlap() {  # $1=repo $2=fetched commit; rc: 0=would block cherry-pick (report early) 1=can continue
    local repo="$1" sha="$2" pick_files local_mods untracked overlap
    # -1) another cherry-pick / merge in progress: never stack states
    if git -C "$repo" rev-parse -q --verify CHERRY_PICK_HEAD >/dev/null 2>&1; then
        err "a cherry-pick is already in progress in $repo, finish or abort it first (git cherry-pick --abort)"
        return 0
    fi
    if git -C "$repo" rev-parse -q --verify MERGE_HEAD >/dev/null 2>&1; then
        err "a merge is in progress in $repo, finish or abort it first (git merge --abort)"
        return 0
    fi
    # 0) staged uncommitted content: cherry-pick needs a clean index (regardless of whether it relates to the patch)
    if ! git -C "$repo" diff --quiet --cached HEAD 2>/dev/null; then
        err "repo has staged uncommitted changes, cherry-pick requires a clean index:"
        git -C "$repo" diff --name-only --cached HEAD 2>/dev/null | head -n 20 | sed 's/^/[gerrit-pick]     /' >&2
        err "commit them or unstage (git reset) first, then rerun"
        return 0
    fi
    pick_files=$(git -C "$repo" diff --name-only "${sha}^" "$sha" 2>/dev/null) || return 1
    [ -z "$pick_files" ] && return 1
    # 1) patch files overlap local uncommitted modifications
    local_mods=$( (git -C "$repo" diff --name-only HEAD; git -C "$repo" diff --name-only --cached HEAD) 2>/dev/null | sort -u)
    if [ -n "$local_mods" ]; then
        overlap=$(comm -12 <(printf '%s\n' "$pick_files" | sort -u) <(printf '%s\n' "$local_mods" | sort -u))
        if [ -n "$overlap" ]; then
            err "patch of this change touches files with local uncommitted modifications, cherry-pick would fail:"
            printf '%s\n' "$overlap" | sed 's/^/[gerrit-pick]     /' >&2
            err "resolve first: commit/stash those local modifications, then rerun"
            return 0
        fi
    fi
    # 2) patch files overlap untracked files in the working tree (would be overwritten)
    untracked=$(git -C "$repo" ls-files --others --exclude-standard 2>/dev/null | sort -u)
    if [ -n "$untracked" ]; then
        overlap=$(comm -12 <(printf '%s\n' "$pick_files" | sort -u) <(printf '%s\n' "$untracked"))
        if [ -n "$overlap" ]; then
            err "patch of this change touches files that already exist as untracked files, cherry-pick would fail:"
            printf '%s\n' "$overlap" | sed 's/^/[gerrit-pick]     /' >&2
            err "remove/rename those untracked files (or git add them) first, then rerun"
            return 0
        fi
    fi
    return 1
}

check_revert_blocked() {  # $1=repo $2=commit to revert; rc: 0=would block revert (report early) 1=can continue
    local repo="$1" sha="$2" rev_files local_mods untracked overlap
    # -1) another cherry-pick / merge in progress: never touch the user's conflict site
    if git -C "$repo" rev-parse -q --verify CHERRY_PICK_HEAD >/dev/null 2>&1; then
        err "a cherry-pick is in progress in $repo, finish or abort it first (git cherry-pick --abort), then rerun"
        return 0
    fi
    if git -C "$repo" rev-parse -q --verify MERGE_HEAD >/dev/null 2>&1; then
        err "a merge is in progress in $repo, finish or abort it first (git merge --abort), then rerun"
        return 0
    fi
    # 0) staged uncommitted content: revert needs a clean index (regardless of whether it relates to the commit)
    if ! git -C "$repo" diff --quiet --cached HEAD 2>/dev/null; then
        err "repo has staged uncommitted changes, revert requires a clean index:"
        git -C "$repo" diff --name-only --cached HEAD 2>/dev/null | head -n 20 | sed 's/^/[gerrit-pick]     /' >&2
        err "commit them or unstage (git reset) first, then rerun"
        return 0
    fi
    rev_files=$(git -C "$repo" diff --name-only "${sha}^" "$sha" 2>/dev/null) || return 1
    [ -z "$rev_files" ] && return 1
    # 1) revert files overlap local uncommitted modifications
    local_mods=$( (git -C "$repo" diff --name-only HEAD; git -C "$repo" diff --name-only --cached HEAD) 2>/dev/null | sort -u)
    if [ -n "$local_mods" ]; then
        overlap=$(comm -12 <(printf '%s\n' "$rev_files" | sort -u) <(printf '%s\n' "$local_mods" | sort -u))
        if [ -n "$overlap" ]; then
            err "revert of $sha touches files with local uncommitted modifications, revert would fail:"
            printf '%s\n' "$overlap" | sed 's/^/[gerrit-pick]     /' >&2
            err "resolve first: commit/stash those local modifications, then rerun"
            return 0
        fi
    fi
    # 2) revert files overlap untracked files in the working tree (would be overwritten)
    untracked=$(git -C "$repo" ls-files --others --exclude-standard 2>/dev/null | sort -u)
    if [ -n "$untracked" ]; then
        overlap=$(comm -12 <(printf '%s\n' "$rev_files" | sort -u) <(printf '%s\n' "$untracked"))
        if [ -n "$overlap" ]; then
            err "revert of $sha touches files that already exist as untracked files, revert would fail:"
            printf '%s\n' "$overlap" | sed 's/^/[gerrit-pick]     /' >&2
            err "remove/rename those untracked files (or git add them) first, then rerun"
            return 0
        fi
    fi
    return 1
}

apply_pick() {  # $1=repo $2=remote commit sha $3=label; rc: 0=picked 1=failed 2=empty commit (treated as already merged, skip)
    local repo="$1" sha="$2" label="$3" orig out conflicts local_sha
    orig=$(git -C "$repo" rev-parse HEAD) || return 1
    log "$label: cherry-pick $sha onto $(git -C "$repo" rev-parse --abbrev-ref HEAD) @ $orig"
    if ! out=$(LC_ALL=C git -C "$repo" cherry-pick "$sha" 2>&1); then
        conflicts=$(git -C "$repo" status --porcelain 2>/dev/null | grep -E "^(UU|AA|DD|AU|UA|DU|UD)" | head -n 20)
        if [ -z "$conflicts" ] && printf '%s\n' "$out" | grep -q "now empty"; then
            git -C "$repo" cherry-pick --abort 2>/dev/null
            git -C "$repo" rev-parse -q --verify CHERRY_PICK_HEAD >/dev/null 2>&1 && git -C "$repo" cherry-pick --quit 2>/dev/null
            log "$label: cherry-pick is empty -> patch already in HEAD, skip"
            return 2
        fi
        err "cherry-pick $label failed in $repo"
        printf '%s\n' "$out" | head -n 10 >&2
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
    local_sha=$(git -C "$repo" rev-parse HEAD) || return 1
    if ! printf '%s|%s|%s|%s\n' "$repo" "$local_sha" "$orig" "$sha" >> "$STATE_FILE"; then
        err "cannot write state file: $STATE_FILE (rolling back the just-made pick)"
        git -C "$repo" reset --keep "$orig" || err "manual cleanup needed: $repo is at $local_sha, pre-pick HEAD was $orig"
        return 1
    fi
    log "$label: picked as local commit $local_sha (pre-pick HEAD $orig)"
}

do_revert() {   # revert in reverse order per the state file; delete the state file only when all succeed, keep failed entries for retry
    local rc=0 failed="" line repo rest1 rest2 sha orig remote_sha is_legacy fields reversed pre new cid target
    if [ ! -f "$STATE_FILE" ]; then
        log "nothing to revert (no state file: $STATE_FILE)"
        return 0
    fi
    reversed=$(awk '{a[NR]=$0} END {for (i=NR;i>=1;i--) print a[i]}' "$STATE_FILE")
    if [ ! -r "$STATE_FILE" ] || { [ -s "$STATE_FILE" ] && [ -z "$reversed" ]; }; then
        err "cannot read state file (kept untouched): $STATE_FILE"
        return 1
    fi
    while IFS= read -r line; do
        [ -z "$line" ] && continue
        fields=$(printf '%s' "$line" | awk -F'|' '{print NF}')
        repo="${line%%|*}"
        rest1="${line#*|}"
        sha="${rest1%%|*}"
        rest2="${rest1#*|}"
        orig="${rest2%%|*}"
        is_legacy=0
        if [ "$fields" -ge 3 ] && [ "$rest2" = "$orig" ]; then
            # legacy 3-field line: repo|remote sha|pre-pick HEAD
            is_legacy=1
            remote_sha="$sha"
        else
            # new 4-field line: repo|local pick sha|pre-pick HEAD|remote sha
            remote_sha="${rest2#*|}"
        fi
        # malformed / unresolvable entry: report and keep it for manual fix instead of silently dropping state
        if [ "$fields" -lt 3 ] || [ -z "$repo" ] || [ -z "$sha" ] || [ -z "$orig" ]; then
            err "malformed state entry kept for manual fix: $line"
            failed="$line"$'\n'"$failed"
            rc=1
            continue
        fi
        if ! git -C "$repo" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
            err "repo dir from state entry is not available (kept for retry): $repo"
            failed="$line"$'\n'"$failed"
            rc=1
            continue
        fi
        target="$sha"
        if [ "$is_legacy" = "1" ]; then
            if git -C "$repo" cat-file -e "${sha}^{commit}" 2>/dev/null; then
                # legacy state sha is the remote commit: not an ancestor can still be applied (rebased); use full check
                if ! change_already_applied "$repo" "$sha"; then
                    log "stale entry: pick $sha not present in $(basename "$repo"), drop it"
                    continue
                fi
                # revert the local cherry-pick commit (the remote object may be pruned,
                # or the local pick may differ after conflict resolution)
                if target=$(find_legacy_pick_commit "$repo" "$sha" "$orig"); then
                    :
                else
                    target="$sha"
                fi
            else
                # remote object was pruned: fall back to the recorded position (the pick is the first commit after orig)
                if git -C "$repo" merge-base --is-ancestor "$orig" HEAD 2>/dev/null \
                   && [ "$(git -C "$repo" rev-list --count "$orig..HEAD" 2>/dev/null)" -ge 1 ]; then
                    target=$(git -C "$repo" rev-list --reverse "$orig..HEAD" 2>/dev/null | head -n 1)
                    log "legacy state: remote commit $sha is not in the local object db, using local pick commit $target after $orig"
                else
                    log "stale entry: pick $sha not present in $(basename "$repo"), drop it"
                    continue
                fi
            fi
        else
            # new state sha is the local pick commit: if it is not an ancestor of HEAD it was dropped manually
            if ! git -C "$repo" merge-base --is-ancestor "$sha" HEAD 2>/dev/null; then
                log "stale entry: pick $sha not present in $(basename "$repo"), drop it"
                continue
            fi
        fi
        # already reverted afterwards (an interrupted run may have left the revert commit but not updated the state;
        # legacy revert commits may reference the remote sha instead of the local pick commit): drop, never revert twice
        if change_reverted "$repo" "$target" "$target" \
           || { [ "$target" != "$sha" ] && change_reverted "$repo" "$sha" "$target"; }; then
            log "stale entry: pick $target in $(basename "$repo") was already reverted, drop it"
            continue
        fi
        log "revert $(basename "$repo"): $target (pre-pick HEAD $orig)"
        if check_revert_blocked "$repo" "$target"; then
            # keep the entry untouched: never clear the user's in-progress cherry-pick/merge
            failed="$line"$'\n'"$failed"
            rc=1
            continue
        fi
        pre=$(git -C "$repo" rev-parse HEAD 2>/dev/null)
        if git -C "$repo" revert --no-edit "$target"; then
            new=$(git -C "$repo" rev-parse HEAD 2>/dev/null)
            REVERTED_SHAS="$REVERTED_SHAS $target $sha $remote_sha"
            cid=$(change_id_of "$repo" "$target")
            [ -n "$cid" ] && REVERTED_CIDS="$REVERTED_CIDS $cid"
            if git -C "$repo" merge-base --is-ancestor "$orig" "$pre" 2>/dev/null \
               && [ "$(git -C "$repo" rev-list --count "$orig..$pre" 2>/dev/null)" = "1" ] \
               && git -C "$repo" diff --quiet "$orig" "$new" 2>/dev/null; then
                log "restore branch to pre-pick HEAD $orig (pick was the only commit on top)"
                git -C "$repo" reset --soft "$orig" || { err "reset --soft $orig failed in $repo"; failed="$line"$'\n'"$failed"; rc=1; }
            else
                log "later commits exist on top of $orig (or revert result differs): kept revert commit $new"
            fi
        else
            git -C "$repo" revert --abort 2>/dev/null
            err "revert failed in $repo, kept entry in state file; fix manually:"
            err "  cd $repo && git status && git revert --abort"
            failed="$line"$'\n'"$failed"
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

rollback_picks() {   # roll back everything picked so far; never hide a failed rollback
    if ! do_revert; then
        err "rollback of picked changes failed; state file kept for manual retry: $STATE_FILE"
        return 1
    fi
    return 0
}

do_pick() {
    if [ ${#URLS[@]} -eq 0 ]; then
        err "pick needs at least one change url"
        return 1
    fi
    # revert leftover picks from a previous interrupted run first (do_revert is an idempotent no-op when no state file exists);
    # a failed leftover revert must abort the pick: never pick on top of a half-reverted tree
    if [ -f "$STATE_FILE" ]; then
        log "WARNING: leftover pick state from an interrupted run, reverting it first ..."
        if ! do_revert; then
            err "failed to revert leftover picks; fix them manually (state file: $STATE_FILE) and rerun"
            return 1
        fi
    fi
    local url repo _reverted _cid
    for url in "${URLS[@]}"; do
        log "===== $url ====="
        if ! parse_url "$url"; then
            err "cannot parse change url: $url"
            rollback_picks
            return 1
        fi
        if ! repo=$(resolve_repo "$PICK_PROJ"); then
            rollback_picks
            return 1
        fi
        log "$PICK_PROJ -> $repo"
        if ! fetch_change "$repo" "$PICK_NUM" "$PICK_PS"; then
            err "fetch change $PICK_NUM ($PICK_PROJ) failed"
            rollback_picks
            return 1
        fi
        _reverted=0
        if list_has "$FETCHED_SHA" "$REVERTED_SHAS"; then
            _reverted=1
        else
            _cid=$(change_id_of "$repo" "$FETCHED_SHA")
            [ -n "$_cid" ] && list_has "$_cid" "$REVERTED_CIDS" && _reverted=1
        fi
        if [ "$_reverted" = "1" ]; then
            log "$PICK_PROJ#$PICK_NUM: reverted earlier in this run -> pick again"
        elif change_already_applied "$repo" "$FETCHED_SHA"; then
            log "$PICK_PROJ#$PICK_NUM: skip pick (already merged in local repo)"
            continue
        fi
        if check_local_overlap "$repo" "$FETCHED_SHA"; then
            rollback_picks
            return 1
        fi
        apply_pick "$repo" "$FETCHED_SHA" "$PICK_PROJ#$PICK_NUM"
        case $? in
            0) ;;
            1) rollback_picks; return 1 ;;
            2) log "$PICK_PROJ#$PICK_NUM: skip pick (empty pick -> already applied)" ;;
            *) err "unexpected pick result for $PICK_PROJ#$PICK_NUM"; rollback_picks; return 1 ;;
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
        [ $# -ge 2 ] || { err "--root needs a value"; exit 1; }
        PROJ_ROOT="$2"
        shift 2
        ;;
        --state)
        [ $# -ge 2 ] || { err "--state needs a value"; exit 1; }
        STATE_FILE="$2"
        STATE_FILE_GIVEN=1
        shift 2
        ;;
        --map)
        [ $# -ge 2 ] || { err "--map needs a value (proj=dir)"; exit 1; }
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

# root and state file are resolved independently: --state alone still auto-detects the root
if [ -z "$PROJ_ROOT" ]; then
    PROJ_ROOT=$(find_root) || { err "cannot locate project root from $PWD (use --root)"; exit 1; }
fi
# canonicalize to an absolute path (state entries must stay valid from any cwd)
PROJ_ROOT=$(cd "$PROJ_ROOT" 2>/dev/null && pwd) || { err "project root not found"; exit 1; }
if [ -z "$STATE_FILE" ]; then
    STATE_FILE=$(default_state_file)
fi
if [ -z "$STATE_FILE_GIVEN" ]; then
    migrate_legacy_state
fi

# gerrit-vdi HTTPS needs auth, so fetch goes through the repo's own origin (ssh);
# the host fingerprint is recorded separately (auto-accepted on first use, verified
# every time after), and does not touch the user's own known_hosts.
# (only set up for pick/revert; status is a pure read-only query)
case "$MODE" in
    pick|revert)
    GERRIT_PICK_KNOWN_HOSTS="${GERRIT_PICK_KNOWN_HOSTS:-$HOME/.ssh/known_hosts.gerrit_pick}"
    mkdir -p "$(dirname "$GERRIT_PICK_KNOWN_HOSTS")"
    export GIT_SSH_COMMAND="${GIT_SSH_COMMAND:-ssh -o UserKnownHostsFile=$GERRIT_PICK_KNOWN_HOSTS -o StrictHostKeyChecking=accept-new}"
    acquire_lock || exit 1
    trap 'release_lock' EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
    ;;
esac

case "$MODE" in
    pick)   do_pick ;;
    revert) do_revert ;;
    status) do_status ;;
esac
exit $?
