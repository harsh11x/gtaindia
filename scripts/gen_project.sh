#!/usr/bin/env bash
# Generate IDE project files for GTAIndia (macOS, game configuration).
# Usage: scripts/gen_project.sh

set -euo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

require_ue_root

GEN="$UE_ROOT/Engine/Build/BatchFiles/Mac/GenerateProjectFiles.sh"
[[ -x "$GEN" ]] || die "GenerateProjectFiles.sh not found or not executable at '$GEN'."

info "Generating project files for $(project_file)"
"$GEN" -project="$(project_file)" -game
info "Done. Project files should now exist in the project root."
