#!/usr/bin/env bash
# Run an Editor Python script headless against this project.
# Usage: scripts/run_py.sh Content/Python/make_greybox_map.py [-- extra editor args]
#
# Keep scripts idempotent: they may be re-run on the same project.

set -uo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

[[ $# -ge 1 ]] || die "Usage: scripts/run_py.sh <script.py> [extra editor args]"

SCRIPT_PATH="$1"
shift

[[ -f "$SCRIPT_PATH" ]] || die "Python script not found: $SCRIPT_PATH"
# Pass an absolute path to the editor so its working directory does not matter.
SCRIPT_ABS="$(cd "$(dirname "$SCRIPT_PATH")" && pwd)/$(basename "$SCRIPT_PATH")"

EDITOR_CMD="$(editor_cmd_bin)"
LOG="$LOG_DIR/python_$(basename "$SCRIPT_PATH" .py).log"

info "Running Python script: $SCRIPT_ABS"
info "Log: $LOG"

set +e
"$EDITOR_CMD" "$(project_file)" \
	-run=pythonscript \
	-script="$SCRIPT_ABS" \
	-unattended \
	-nosplash \
	-stdout \
	-FullStdOutLogOutput \
	-abslog="$LOG" \
	"$@" 2>&1 | tee "$LOG.stdout"
status=${PIPESTATUS[0]}
set -e

if [[ $status -ne 0 ]]; then
	echo "----- PYTHON RUN FAILED (exit $status) -----" >&2
	grep -nE 'Error|Traceback|Exception' "$LOG" | head -40 >&2 || true
	echo "Full log: $LOG" >&2
	exit "$status"
fi

if grep -qE 'Traceback|Python script exception' "$LOG" 2>/dev/null; then
	echo "----- PYTHON EXCEPTION IN LOG -----" >&2
	grep -nE -A5 'Traceback' "$LOG" | head -40 >&2 || true
	exit 1
fi

info "Python script finished."
