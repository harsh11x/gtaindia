#!/usr/bin/env bash
# Shared helpers for all GTAIndia shell scripts.
# This file is meant to be sourced, never executed directly.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"

# Load .env (UE_ROOT and other machine settings) when present.
if [[ -f "$PROJECT_ROOT/.env" ]]; then
	set -a
	# shellcheck disable=SC1091
	source "$PROJECT_ROOT/.env"
	set +a
fi

LOG_DIR="$PROJECT_ROOT/Saved/Logs"
mkdir -p "$LOG_DIR"

die() {
	echo "ERROR: $*" >&2
	exit 1
}

info() {
	echo "[gtaindia] $*"
}

# Fail loudly, with actionable text, when the engine is missing or incomplete.
require_ue_root() {
	if [[ -z "${UE_ROOT:-}" ]]; then
		die "UE_ROOT is not set. Copy .env.example to .env and set UE_ROOT to the Unreal Engine install folder. See docs/HUMAN_TODO.md."
	fi
	[[ -d "$UE_ROOT" ]] || die "UE_ROOT='$UE_ROOT' is not a directory."

	local engine_dir="$UE_ROOT/Engine"
	local missing=()

	[[ -d "$engine_dir" ]] || missing+=("Engine/")
	[[ -d "$engine_dir/Build/BatchFiles/Mac" ]] || missing+=("Engine/Build/BatchFiles/Mac/")
	[[ -d "$engine_dir/Binaries/Mac" ]] || missing+=("Engine/Binaries/Mac/")

	if ((${#missing[@]} > 0)); then
		die "Unreal Engine at '$UE_ROOT' is incomplete (missing: ${missing[*]}).
       Install Unreal Engine 5.8 via the Epic Games Launcher with the macOS target platform.
       Step-by-step instructions: docs/HUMAN_TODO.md (item 1)."
	fi
}

# Print the first existing path from the argument list.
first_existing() {
	local candidate
	for candidate in "$@"; do
		if [[ -e "$candidate" ]]; then
			printf '%s\n' "$candidate"
			return 0
		fi
	done
	return 1
}

# Resolve the Unreal Editor GUI binary (installed builds use an .app bundle).
editor_bin() {
	require_ue_root
	first_existing \
		"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" \
		"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor" ||
		die "UnrealEditor binary not found under '$UE_ROOT/Engine/Binaries/Mac'."
}

# Resolve the commandlet editor binary used for headless runs.
editor_cmd_bin() {
	require_ue_root
	first_existing \
		"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor-Cmd.app/Contents/MacOS/UnrealEditor-Cmd" \
		"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor-Cmd" \
		"$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ||
		die "UnrealEditor-Cmd binary not found under '$UE_ROOT/Engine/Binaries/Mac'."
}

project_file() {
	printf '%s\n' "$PROJECT_ROOT/GTAIndia.uproject"
}
