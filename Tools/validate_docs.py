#!/usr/bin/env python3
"""Offline repository checks that need no Unreal Engine.

Run: python3 Tools/validate_docs.py

Checks:
  1. Every .ini parses and required branding keys exist.
  2. GTAIndia.uproject is valid JSON and lists exactly the modules present on disk.
  3. No hard-coded absolute paths in tracked text files (outside .env / docs examples).
  4. Every docs/*.md referenced from AGENTS.md / ROADMAP.md exists.
  5. knowledge.md matches AGENTS.md.
  6. Shell scripts parse (bash -n).

Exit code 0 = all checks passed.
"""

from __future__ import annotations

import configparser
import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
FAILURES: list[str] = []
CHECKS = 0


def check(condition: bool, message: str) -> None:
    global CHECKS
    CHECKS += 1
    if not condition:
        FAILURES.append(message)


def check_inis() -> None:
    for ini in sorted((ROOT / "Config").glob("*.ini")):
        parser = configparser.ConfigParser(strict=False, interpolation=None)
        try:
            parser.read(ini, encoding="utf-8")
        except configparser.Error as exc:
            FAILURES.append(f"{ini.relative_to(ROOT)}: invalid ini ({exc})")
            continue
        check(True, "")
    branding = configparser.ConfigParser(interpolation=None)
    branding.read(ROOT / "Config" / "GameBranding.ini", encoding="utf-8")
    section_name = "/Script/GTAIndiaCore.GTAIndiaBrandingSettings"
    has_section = branding.has_section(section_name)
    check(has_section, f"GameBranding.ini missing section [{section_name}]")
    if has_section:
        check(bool(branding.get(section_name, "GameTitle", fallback="")), "GameBranding.ini missing GameTitle")
        check(bool(branding.get(section_name, "Codename", fallback="")), "GameBranding.ini missing Codename")


def check_uproject() -> None:
    uproject = ROOT / "GTAIndia.uproject"
    check(uproject.is_file(), "GTAIndia.uproject missing")
    if not uproject.is_file():
        return
    data = json.loads(uproject.read_text(encoding="utf-8"))
    declared = {m["Name"] for m in data.get("Modules", [])}
    on_disk = {
        p.name
        for p in (ROOT / "Source").iterdir()
        if p.is_dir() and (p / f"{p.name}.Build.cs").is_file()
    }
    check(declared == on_disk, f"module mismatch: uproject={sorted(declared)} disk={sorted(on_disk)}")
    for module in declared:
        check(
            (ROOT / "Source" / module / f"{module}.Build.cs").is_file(),
            f"missing Build.cs for {module}",
        )


ABS_PATH_RE = re.compile(r'(?<![\w.])/(?:Users|home|Volumes)/[\w./ -]+')


def check_absolute_paths() -> None:
    allowed = {".env", ".env.example", "docs/HUMAN_TODO.md", "docs/PROJECT_STATE.md", "docs/MAC_COMPAT.md"}
    skip_dirs = {".git", "Binaries", "Intermediate", "Saved", "DerivedDataCache", "node_modules"}
    for path in ROOT.rglob("*"):
        if not path.is_file():
            continue
        rel = path.relative_to(ROOT)
        if any(part in skip_dirs for part in rel.parts):
            continue
        if str(rel) in allowed or path.suffix in {".uasset", ".umap", ".png", ".jpg"}:
            continue
        if path.suffix not in {".cpp", ".h", ".cs", ".ini", ".py", ".sh", ".md", ".json", ".uproject", ""}:
            continue
        try:
            text = path.read_text(encoding="utf-8", errors="ignore")
        except OSError:
            continue
        for match in ABS_PATH_RE.finditer(text):
            line = text[: match.start()].count("\n") + 1
            FAILURES.append(f"{rel}:{line}: hard-coded absolute path '{match.group(0)}'")


def check_doc_links() -> None:
    pattern = re.compile(r"`(docs/[A-Za-z0-9_]+\.md)`")
    sources = [ROOT / "AGENTS.md", ROOT / "docs" / "ROADMAP.md", ROOT / "docs" / "PROJECT_STATE.md"]
    for src in sources:
        if not src.is_file():
            FAILURES.append(f"missing {src.relative_to(ROOT)}")
            continue
        for link in set(pattern.findall(src.read_text(encoding="utf-8"))):
            check((ROOT / link).is_file(), f"{src.relative_to(ROOT)} references missing {link}")


def check_knowledge_mirror() -> None:
    agents = ROOT / "AGENTS.md"
    knowledge = ROOT / "knowledge.md"
    check(knowledge.is_file(), "knowledge.md missing")
    if agents.is_file() and knowledge.is_file():
        check(
            agents.read_text(encoding="utf-8") == knowledge.read_text(encoding="utf-8"),
            "knowledge.md is out of date (run: cp AGENTS.md knowledge.md)",
        )


def check_scripts() -> None:
    for script in sorted((ROOT / "scripts").glob("*.sh")):
        result = subprocess.run(["bash", "-n", str(script)], capture_output=True, text=True)
        check(result.returncode == 0, f"{script.name}: bash syntax error: {result.stderr.strip()}")


def main() -> int:
    check_inis()
    check_uproject()
    check_absolute_paths()
    check_doc_links()
    check_knowledge_mirror()
    check_scripts()

    if FAILURES:
        print(f"FAILED: {len(FAILURES)} problem(s) in {CHECKS} checks")
        for failure in FAILURES:
            print(f"  - {failure}")
        return 1

    print(f"OK: {CHECKS} checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
