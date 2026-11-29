#!/usr/bin/env bash
# Package a native Mac (Apple Silicon) build: build, cook, stage, pak, archive.
# Usage: scripts/cook_package.sh [Development|Shipping] [archive dir]
#
# Output defaults to <project>/Build/Mac.

set -uo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

CONFIG="${1:-Development}"
ARCHIVE_DIR="${2:-$PROJECT_ROOT/Build/Mac}"

require_ue_root
RUNUAT="$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh"
[[ -x "$RUNUAT" ]] || die "RunUAT.sh not found or not executable at '$RUNUAT'."

mkdir -p "$ARCHIVE_DIR"
LOG="$LOG_DIR/package_$CONFIG.log"

info "Packaging $CONFIG Mac build into $ARCHIVE_DIR"
info "Log: $LOG"

set +e
"$RUNUAT" BuildCookRun \
	-project="$(project_file)" \
	-platform=Mac \
	-clientconfig="$CONFIG" \
	-build \
	-cook \
	-stage \
	-pak \
	-archive \
	-archivedirectory="$ARCHIVE_DIR" \
	-nop4 \
	-utf8output \
	-prereqs \
	2>&1 | tee "$LOG"
status=${PIPESTATUS[0]}
set -e

if [[ $status -ne 0 ]]; then
	echo "----- PACKAGING FAILED (exit $status) -----" >&2
	grep -nE 'error:|Error |AutomationTool exiting' "$LOG" | head -40 >&2 || true
	echo "Full log: $LOG" >&2
	exit "$status"
fi

info "Packaging OK. App bundle(s) in: $ARCHIVE_DIR"
