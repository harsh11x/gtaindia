#!/usr/bin/env bash
# Launch the project standalone (no editor UI) for a quick playtest.
# Usage: scripts/run_game.sh [map path]   e.g. scripts/run_game.sh /Game/Maps/ProvingBlock

set -uo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

EDITOR="$(editor_bin)"
MAP="${1:-}"
LOG="$LOG_DIR/game.log"

ARGS=("$(project_file)" -game -windowed -resx=1280 -resy=720 -log -abslog="$LOG")
if [[ -n "$MAP" ]]; then
	ARGS+=("$MAP")
fi

info "Launching game: ${ARGS[*]}"
info "Log: $LOG"
exec "$EDITOR" "${ARGS[@]}"
