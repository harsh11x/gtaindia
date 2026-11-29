#!/usr/bin/env bash
# Check that this Mac can build GTAIndia. Prints what is missing and how to fix it.
# Usage: scripts/doctor.sh
# Exit 0 = ready to build, 1 = problems found.

set -uo pipefail
source "$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/lib_common.sh"

problems=0
warnings=0

ok() { echo "  [ OK ]   $*"; }
warn() {
	echo "  [ WARN ] $*"
	warnings=$((warnings + 1))
}
bad() {
	echo "  [ FAIL ] $*"
	problems=$((problems + 1))
}

echo "GTAIndia environment check ($PROJECT_ROOT)"
echo

echo "Machine"
arch=$(uname -m)
if [[ "$arch" == "arm64" ]]; then
	ok "architecture: arm64 (Apple Silicon)"
else
	bad "architecture: $arch (this project targets arm64 Apple Silicon)"
fi
ok "macOS: $(sw_vers -productVersion)"

if command -v xcodebuild >/dev/null 2>&1; then
	xcode_ver=$(xcodebuild -version 2>/dev/null | awk '/^Xcode/ {print $2}')
	ok "Xcode: ${xcode_ver:-unknown} ($(xcode-select -p 2>/dev/null))"
	# Epic documents Xcode 26.0 minimum, 26.1.1 recommended, 26.4 incompatible for UE 5.8.
	case "${xcode_ver:-}" in
	26.4*) bad "Xcode 26.4 is documented as incompatible with UE 5.8. Install 26.1.1 (docs/HUMAN_TODO.md item 2)." ;;
	27.*) warn "Xcode $xcode_ver is newer than the UE 5.8 documented maximum (26.1.1) and is untested here." ;;
	esac
else
	bad "Xcode not found. Install Xcode and run: sudo xcode-select -s /Applications/Xcode.app"
fi

if git lfs version >/dev/null 2>&1; then
	ok "git-lfs: $(git lfs version | awk '{print $1}')"
else
	warn "git-lfs missing; binary assets cannot be committed properly (brew install git-lfs)."
fi

# Metal shader compiler ships as a separate Xcode component. Without it UBT still links
# but nothing renders ("cannot execute tool 'metal'").
if xcrun metal --version >/dev/null 2>&1; then
	ok "Metal toolchain: present"
else
	bad "Metal toolchain missing — run: xcodebuild -downloadComponent MetalToolchain"
fi

echo
echo "Disk space"
free_gb=$(df -g "$PROJECT_ROOT" | awk 'NR==2 {print $4}')
# The engine lives outside the project, so this covers derived data, shader cache,
# intermediates and a packaged build.
if [[ "${free_gb:-0}" -ge 40 ]]; then
	ok "free: ${free_gb} GiB"
elif [[ "${free_gb:-0}" -ge 20 ]]; then
	warn "free: ${free_gb} GiB — code builds fit, but a full cook/package pass may not."
else
	bad "free: ${free_gb} GiB — too low for Unreal derived data and packaging. See docs/HUMAN_TODO.md item 1."
fi

echo
echo "Unreal Engine (.env UE_ROOT='${UE_ROOT:-<unset>}')"
if [[ -z "${UE_ROOT:-}" ]]; then
	bad "UE_ROOT is not set. Copy .env.example to .env and set UE_ROOT."
elif [[ ! -d "$UE_ROOT/Engine" ]]; then
	bad "'$UE_ROOT' has no Engine/ folder — the install did not complete (docs/HUMAN_TODO.md item 1)."
	if [[ -d "$UE_ROOT/.egstore" ]]; then
		echo "           found only Launcher cache (.egstore): the download is unfinished."
	fi
else
	ok "engine folder present"
	if [[ -f "$UE_ROOT/Engine/Build/Build.version" ]]; then
		python3 - "$UE_ROOT/Engine/Build/Build.version" <<'PY'
import json, sys
try:
    v = json.load(open(sys.argv[1]))
    print(f"  [ OK ]   engine version: {v.get('MajorVersion')}.{v.get('MinorVersion')}.{v.get('PatchVersion')}")
except Exception as exc:  # noqa: BLE001
    print(f"  [ WARN ] could not read Build.version: {exc}")
PY
	else
		warn "Engine/Build/Build.version missing; cannot confirm the engine version."
	fi
	for rel in \
		"Engine/Build/BatchFiles/Mac/Build.sh" \
		"Engine/Build/BatchFiles/Mac/GenerateProjectFiles.sh" \
		"Engine/Build/BatchFiles/RunUAT.sh"; do
		[[ -x "$UE_ROOT/$rel" ]] && ok "$rel" || bad "missing/not executable: $rel"
	done
	if editor_bin >/dev/null 2>&1; then
		ok "UnrealEditor binary found"
	else
		bad "UnrealEditor binary not found under Engine/Binaries/Mac"
	fi
	if editor_cmd_bin >/dev/null 2>&1; then
		ok "UnrealEditor-Cmd binary found"
	else
		warn "UnrealEditor-Cmd not found; headless tests/Python scripts will not run."
	fi
fi

echo
echo "Project"
[[ -f "$(project_file)" ]] && ok "GTAIndia.uproject present" || bad "GTAIndia.uproject missing"
module_count=$(find "$PROJECT_ROOT/Source" -maxdepth 2 -name '*.Build.cs' | wc -l | tr -d ' ')
ok "modules with Build.cs: $module_count"
if python3 "$PROJECT_ROOT/Tools/validate_docs.py" >/dev/null 2>&1; then
	ok "offline repo validator: passing"
else
	warn "offline repo validator reports problems; run: python3 Tools/validate_docs.py"
fi

echo
if [[ $problems -gt 0 ]]; then
	echo "NOT READY: $problems blocker(s), $warnings warning(s). See docs/HUMAN_TODO.md."
	exit 1
fi
echo "READY TO BUILD ($warnings warning(s)). Next: scripts/gen_project.sh && scripts/build.sh"
