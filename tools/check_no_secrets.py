#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
"""Build gate: no credentials in configuration, sources or the linked ELF.

Two checks:
  * --sdkconfig PATH ...   fail if a CONFIG_*SSID*, CONFIG_*PASSWORD* or
                           CONFIG_*PSK* symbol has a non-empty value.
  * --elf PATH             fail if nvs_flash_init or
                           nvs_flash_generate_keys_v2 is linked (the ELF could
                           otherwise run the eFuse auto-burn path).
  * always                 fail if a Kconfig file in the repository declares
                           such a credential symbol.

The script never reads credential values from any file and never prints them.
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

CREDENTIAL_SYMBOL = re.compile(r"(SSID|PASSWORD|PSK)", re.IGNORECASE)
CONFIG_LINE = re.compile(r"^(CONFIG_[A-Za-z0-9_]*(?:SSID|PASSWORD|PSK)[A-Za-z0-9_]*)=(.*)$")
KCONFIG_DECL = re.compile(r"^\s*(?:config|menuconfig)\s+([A-Za-z0-9_]*(?:SSID|PASSWORD|PSK)[A-Za-z0-9_]*)")
FORBIDDEN_ELF_SYMBOLS = ("nvs_flash_init", "nvs_flash_generate_keys_v2")

SKIP_DIRS = {".git", "build", "managed_components", "pytest-logs", "__pycache__"}


def check_sdkconfig(paths: list[str]) -> list[str]:
    problems: list[str] = []
    for name in paths:
        path = Path(name)
        if not path.is_file():
            problems.append(f"sdkconfig file not found: {name}")
            continue
        for number, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
            stripped = line.strip()
            if not stripped or stripped.startswith("#"):
                continue
            match = CONFIG_LINE.match(stripped)
            if not match:
                continue
            value = match.group(2).strip()
            if value in ("", '""', "n", "0"):
                continue
            problems.append(f"credential config {match.group(1)} is set in {name}:{number}")
    return problems


def run_nm(elf: str) -> tuple[int, str]:
    candidates = []
    prefix = os.environ.get("CROSS_COMPILE")
    if prefix:
        candidates.append(prefix + "nm")
    candidates.extend(["riscv32-esp-elf-nm", "xtensa-esp32s3-elf-nm", "xtensa-esp32-elf-nm", "nm"])
    for candidate in candidates:
        tool = shutil.which(candidate)
        if tool:
            result = subprocess.run([tool, "--defined-only", elf], capture_output=True, text=True)
            return result.returncode, result.stdout + result.stderr
    raise FileNotFoundError("no nm toolchain found; export the ESP-IDF environment first")


def check_elf(path: str) -> list[str]:
    elf = Path(path)
    if not elf.is_file():
        return [f"ELF file not found: {path}"]
    try:
        code, output = run_nm(str(elf))
    except FileNotFoundError as error:
        return [str(error)]
    if code != 0:
        return [f"nm failed on {path}: {output.strip()}"]

    problems: list[str] = []
    for line in output.splitlines():
        parts = line.split()
        if not parts:
            continue
        symbol = parts[-1]
        if symbol in FORBIDDEN_ELF_SYMBOLS:
            problems.append(f"forbidden ELF symbol linked: {symbol}")
    return problems


def check_kconfigs(root: Path) -> list[str]:
    problems: list[str] = []
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [name for name in dirnames if name not in SKIP_DIRS]
        for filename in filenames:
            if not filename.startswith("Kconfig"):
                continue
            path = Path(dirpath) / filename
            for number, line in enumerate(path.read_text(errors="replace").splitlines(), 1):
                match = KCONFIG_DECL.match(line)
                if match:
                    problems.append(f"Kconfig credential symbol {match.group(1)} at {path}:{number}")
    return problems


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdkconfig", nargs="+", default=[], help="sdkconfig file(s) to scan")
    parser.add_argument("--elf", help="linked ELF to scan for forbidden NVS symbols")
    parser.add_argument("--root", default=Path(__file__).resolve().parent.parent, help=argparse.SUPPRESS)
    args = parser.parse_args()

    problems: list[str] = []
    if args.sdkconfig:
        problems.extend(check_sdkconfig(args.sdkconfig))
    if args.elf:
        problems.extend(check_elf(args.elf))
    problems.extend(check_kconfigs(Path(args.root)))

    if problems:
        print("FAIL: credential safety gate", file=sys.stderr)
        for problem in problems:
            print(f"  - {problem}", file=sys.stderr)
        return 1

    print("OK: no credential config, no nvs_flash_init / nvs_flash_generate_keys_v2 in ELF")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
