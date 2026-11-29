#!/usr/bin/env bash
# Run the GTAIndia automation test suite headless.
# Usage: scripts/test.sh [TestFilter]   (default filter: GTAIndia)

set -uo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

FILTER="${1:-GTAIndia}"
EDITOR_CMD="$(editor_cmd_bin)"
LOG="$LOG_DIR/tests.log"
REPORT_DIR="$PROJECT_ROOT/Saved/Automation"
mkdir -p "$REPORT_DIR"

info "Running automation tests matching '$FILTER'"
info "Log: $LOG"

set +e
"$EDITOR_CMD" "$(project_file)" \
	-ExecCmds="Automation RunTests $FILTER;Quit" \
	-unattended \
	-nullrhi \
	-nosplash \
	-stdout \
	-FullStdOutLogOutput \
	-abslog="$LOG" \
	-ReportExportPath="$REPORT_DIR" 2>&1 | tee "$LOG.stdout"
status=${PIPESTATUS[0]}
set -e

failed=1
if grep -qE 'Automation Test Succeeded|Result=\{Success\}|Result=\{Passed\}' "$LOG" 2>/dev/null &&
	! grep -qE 'Result=\{Failed\}|Automation Test Failures' "$LOG" 2>/dev/null; then
	failed=0
fi

if [[ $status -ne 0 || $failed -ne 0 ]]; then
	echo "----- TESTS FAILED (editor exit $status) -----" >&2
	grep -nE 'Result=\{Failed\}|Test Failed|Error:' "$LOG" | head -40 >&2 || true
	echo "Full log: $LOG" >&2
	exit 1
fi

info "All matched automation tests passed. Report: $REPORT_DIR"
