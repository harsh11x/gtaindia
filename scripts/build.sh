#!/usr/bin/env bash
# Build the GTAIndiaEditor target for Mac (arm64).
# Prints only errors on failure; full log is kept in Saved/Logs/build.log
# Usage: scripts/build.sh [extra UBT args...]

set -uo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

require_ue_root

BUILD="$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh"
[[ -x "$BUILD" ]] || die "Build.sh not found or not executable at '$BUILD'."

LOG="$LOG_DIR/build.log"

info "Building GTAIndiaEditor Mac Development (arm64)..."
info "Log: $LOG"

set +e
"$BUILD" GTAIndiaEditor Mac Development -project="$(project_file)" "$@" 2>&1 | tee "$LOG"
status=${PIPESTATUS[0]}
set -e

if [[ $status -ne 0 ]]; then
	echo "----- BUILD FAILED (exit $status) -----" >&2
	grep -nE 'error:|fatal error|Undefined symbols|ld: ' "$LOG" | head -60 >&2 || true
	echo "Full log: $LOG" >&2
	exit "$status"
fi

warnings=$(grep -cE 'warning:' "$LOG" || true)
info "BUILD OK (warnings: ${warnings:-0}). Full log: $LOG"
