#!/usr/bin/env bash
# Rename the shipped game title.
# "GTAIndia" is a working codename; the released name must be changed before shipping.
#
# Usage: scripts/rename_project.sh "New Name"
#
# What this changes:
#   - Config/GameBranding.ini  (GameTitle)
#   - Config/DefaultGame.ini   (ProjectName / Description line)
#   - Config/DefaultEngine.ini (window title uses GameTitle at runtime, no change needed)
#   - GTAIndia.uproject        file name -> <NewName>.uproject
#
# What this does NOT change: C++ module names, class names, and the code word
# GTAIndia inside source paths. Those are internal identifiers and are safe to keep;
# renaming them is a large, risky change and is deferred to the packaging milestone.

set -euo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

[[ $# -ge 1 ]] || die "Usage: scripts/rename_project.sh \"New Product Name\""
NEW_NAME="$1"
[[ -n "$NEW_NAME" ]] || die "Empty name."

cd "$PROJECT_ROOT"

# 1. Branding config: the single source of the displayed title.
perl -0pi -e "s/^GameTitle=.*\$/GameTitle=$NEW_NAME/m" Config/GameBranding.ini
info "Config/GameBranding.ini: GameTitle=$NEW_NAME"

# 2. Project display name (used by the platform layer / packaging).
perl -0pi -e "s/^ProjectName=.*\$/ProjectName=$NEW_NAME/m" Config/DefaultGame.ini
info "Config/DefaultGame.ini: ProjectName=$NEW_NAME"

# 3. Uproject file name (derived data and packaging use it).
SAFE_NAME="$(printf '%s' "$NEW_NAME" | tr ' ' '_' | tr -cd '[:alnum:]_-')"
[[ -n "$SAFE_NAME" ]] || die "Name has no usable characters."

if [[ "$SAFE_NAME" != "GTAIndia" && -f "GTAIndia.uproject" && ! -f "$SAFE_NAME.uproject" ]]; then
	mv "GTAIndia.uproject" "$SAFE_NAME.uproject"
	info "Renamed GTAIndia.uproject -> $SAFE_NAME.uproject"
	info "NOTE: scripts/ still reference GTAIndia.uproject; update them with:"
	info "      grep -rl 'GTAIndia.uproject' scripts | xargs sed -i '' 's/GTAIndia.uproject/$SAFE_NAME.uproject/g'"
	info "      scripts/rename_project.sh itself uses the new name too."
else
	info "Uproject file name unchanged (already '$SAFE_NAME' or target name exists)."
fi
