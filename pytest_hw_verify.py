# SPDX-FileCopyrightText: 2026 hw_verify contributors
# SPDX-License-Identifier: CC0-1.0
"""On-target harness for the hardware verification firmware.

The harness is deliberately narrow: it may only send `run`, `run <check>` and
`status`. Everything else is refused before it reaches the serial port. The
AI-assistant guard denies edits to this file (contracts/assistant-guard.md), so
a human must change it.

Usage:
    pytest pytest_hw_verify.py --port /dev/ttyACM0 -k boot
    pytest pytest_hw_verify.py --port /dev/ttyACM0 -k "full_run or repeat"
"""

from __future__ import annotations

import re
import time
from pathlib import Path

import pytest
from pytest_embedded_idf.dut import IdfDut
from pytest_embedded_idf.utils import idf_parametrize

ALLOWED_COMMANDS = {"run", "run storage", "run wifi", "run audio", "status"}

TIMEOUTS = {
    "run storage": 15.0,
    "run wifi": 40.0,
    "run audio": 25.0,
    "run": 70.0,
    "status": 10.0,
}

RESULT_RE = re.compile(
    r'^HWC:RESULT run=(\d+) check=(storage|wifi|audio) '
    r'result=(PASS|FAIL|PLAYED|SKIPPED) duration_ms=(\d+) reason=([a-z_]+)'
    r'(?: detail="((?:[^"\\]|\\.)*)")?$',
    re.MULTILINE,
)
SUMMARY_BEGIN_RE = re.compile(
    r"^HWC:SUMMARY:BEGIN run=(\d+) trigger=(boot|console) checks=(\d+)$", re.MULTILINE
)
SUMMARY_CHECK_RE = re.compile(
    r"^HWC:SUMMARY check=(storage|wifi|audio) result=(PASS|FAIL|PLAYED|SKIPPED) "
    r"duration_ms=(\d+) reason=([a-z_]+)$",
    re.MULTILINE,
)
SUMMARY_END_RE = re.compile(
    r"^HWC:SUMMARY:END run=(\d+) total_ms=(\d+) pass=(\d+) fail=(\d+) "
    r"played=(\d+) skipped=(\d+)$",
    re.MULTILINE,
)

SENTINEL_PASSWORD = "SENTINEL-PASSWORD-7f3a9c-DO-NOT-USE"


class Harness:
    """Thin, command-whitelisting wrapper around pytest-embedded's DUT."""

    def __init__(self, dut: IdfDut, nodeid: str) -> None:
        self.dut = dut
        self.nodeid = nodeid
        self.capture = ""
        self.ready = False
        self.app_started = False

    def _append(self, text: str | bytes) -> None:
        if isinstance(text, bytes):
            text = text.decode("utf-8", errors="replace")
        # The serial console uses CRLF; normalise so the contract regexes see
        # clean `...$` line endings.
        text = text.replace("\r\n", "\n").replace("\r", "\n")

        # The ROM prints an `rst:` line on the normal boot that this harness
        # triggers. It is only a failure if it happens after the application
        # already started, or if the panic handler reports a crash.
        if "Guru Meditation" in text:
            raise AssertionError("the device crashed during the test")
        start = text.find("HWC:INFO proto=1")
        reset = text.find("rst:")
        if reset >= 0 and (self.app_started or (start >= 0 and reset > start)):
            raise AssertionError("the device reset unexpectedly during the test")
        if start >= 0:
            self.app_started = True

        self.capture += text

    def _save(self) -> None:
        log_dir = Path("build/pytest-logs")
        log_dir.mkdir(parents=True, exist_ok=True)
        safe_name = re.sub(r"[^A-Za-z0-9_.-]+", "_", self.nodeid)
        (log_dir / f"{safe_name}.log").write_text(self.capture, encoding="utf-8")

    def wait_boot(self, timeout: float = 60.0) -> None:
        if self.ready:
            return
        # The harness may attach after the board already booted; reset so the
        # full boot capture (info, results, summary) is observed from the start.
        try:
            self.dut.serial.hard_reset()
        except Exception:  # noqa: BLE001 - a reset failure must not hide the capture
            pass
        before = self.dut.expect("HWC:READY", timeout=timeout, return_what_before_match=True)
        self._append(before)
        self._append("HWC:READY\n")
        self.ready = True
        self._save()

    def send(self, command: str) -> str:
        if command not in ALLOWED_COMMANDS:
            raise AssertionError(f"harness refuses to send {command!r}")
        if not self.ready:
            self.wait_boot()
        offset = len(self.capture)
        self.dut.write(command + "\n")
        before = self.dut.expect(
            "HWC:READY", timeout=TIMEOUTS[command], return_what_before_match=True
        )
        text = before.decode("utf-8", errors="replace") if isinstance(before, bytes) else before
        text += "HWC:READY\n"
        self._append(text)
        self.ready = True
        self._save()
        return self.capture[offset:]

    def status(self) -> str:
        return self.send("status")

    def results(self, text: str) -> list[dict[str, str]]:
        found = []
        for match in RESULT_RE.finditer(text):
            found.append(
                {
                    "run": match.group(1),
                    "check": match.group(2),
                    "result": match.group(3),
                    "duration_ms": match.group(4),
                    "reason": match.group(5),
                    "detail": match.group(6) or "",
                }
            )
        return found

    def summary_end(self, text: str) -> dict[str, int] | None:
        match = SUMMARY_END_RE.search(text)
        if match is None:
            return None
        return {
            "run": int(match.group(1)),
            "total_ms": int(match.group(2)),
            "pass": int(match.group(3)),
            "fail": int(match.group(4)),
            "played": int(match.group(5)),
            "skipped": int(match.group(6)),
        }


@pytest.fixture
def hwc(dut: IdfDut, request: pytest.FixtureRequest) -> Harness:
    return Harness(dut, request.node.nodeid)


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_boot(hwc: Harness) -> None:
    hwc.wait_boot(timeout=60.0)
    assert "HWC:INFO proto=1" in hwc.capture
    assert "HWC:INFO coproc_fw=" in hwc.capture
    assert "HWC:INFO cred_state=" in hwc.capture

    results = hwc.results(hwc.capture)
    assert len(results) == 3, f"expected three boot results, got {results}"
    assert [item["check"] for item in results] == ["storage", "wifi", "audio"]
    assert all(int(item["duration_ms"]) >= 0 for item in results)

    summary = hwc.summary_end(hwc.capture)
    assert summary is not None
    assert summary["run"] == 1
    assert summary["total_ms"] < 60000, "boot run exceeded the 60 s budget (SC-001)"
    assert "HWC:SUMMARY:BEGIN" in hwc.capture


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_storage(hwc: Harness) -> None:
    hwc.wait_boot()
    text = hwc.send("run storage")
    results = hwc.results(text)
    assert len(results) == 1
    assert results[0]["check"] == "storage"
    assert results[0]["result"] == "PASS", f"storage failed: {results[0]}"
    assert results[0]["detail"], "storage PASS should carry card details"
    end = hwc.summary_end(text)
    assert end is not None and end["pass"] == 1


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_wifi(hwc: Harness) -> None:
    hwc.wait_boot()
    text = hwc.send("run wifi")
    results = hwc.results(text)
    assert len(results) == 1
    assert results[0]["check"] == "wifi"
    assert results[0]["result"] == "PASS", f"wifi failed: {results[0]}"
    assert "ip=" in results[0]["detail"]
    assert int(results[0]["duration_ms"]) <= 30000


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_audio(hwc: Harness) -> None:
    hwc.wait_boot()
    text = hwc.send("run audio")
    results = hwc.results(text)
    assert len(results) == 1
    assert results[0]["check"] == "audio"
    assert results[0]["result"] == "PLAYED", f"audio failed: {results[0]}"
    assert "volume=60" in results[0]["detail"]
    assert int(results[0]["duration_ms"]) <= 15000


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_full_run(hwc: Harness) -> None:
    hwc.wait_boot()
    text = hwc.send("run")
    results = hwc.results(text)
    assert [item["check"] for item in results] == ["storage", "wifi", "audio"]

    begin = SUMMARY_BEGIN_RE.search(text)
    assert begin is not None
    assert begin.group(2) == "console"
    assert int(begin.group(3)) == 3
    assert len(SUMMARY_CHECK_RE.findall(text)) == 3
    end = hwc.summary_end(text)
    assert end is not None
    assert end["pass"] + end["fail"] + end["played"] + end["skipped"] == 3


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_repeat(hwc: Harness) -> None:
    hwc.wait_boot()
    previous: list[tuple[str, str, str]] | None = None
    started = time.monotonic()
    for _ in range(10):
        text = hwc.send("run")
        signature = [(r["check"], r["result"], r["reason"]) for r in hwc.results(text)]
        assert len(signature) == 3
        if previous is not None:
            assert signature == previous, "results changed between repeated runs (SC-002)"
        previous = signature
    assert time.monotonic() - started < 600.0
    after_boot = hwc.capture.split("HWC:INFO proto=1", 1)[-1]
    assert "rst:" not in after_boot, "the device reset during the repeat run"
    assert "Guru Meditation" not in hwc.capture


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_interleave(hwc: Harness) -> None:
    hwc.wait_boot()
    sequence = ["run storage", "run wifi", "run storage", "run wifi"]
    collected = ""
    for command in sequence:
        text = hwc.send(command)
        collected += text
        results = hwc.results(text)
        assert len(results) == 1
        assert results[0]["result"] == "PASS", f"{command} failed: {results[0]}"

    for line in collected.splitlines():
        lowered = line.lower()
        if lowered.startswith("e ") and ("sdmmc" in lowered or "h_sdio" in lowered):
            raise AssertionError(f"SDMMC/SDIO transport error during interleave: {line}")


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_skipped(hwc: Harness) -> None:
    hwc.wait_boot()
    text = hwc.send("run")
    results = hwc.results(text)
    skipped = [item for item in results if item["result"] == "SKIPPED"]
    assert skipped, (
        "no check was SKIPPED. Rebuild with one check disabled "
        "(e.g. CONFIG_HWC_CHECK_AUDIO=n) and run -k skipped."
    )
    for item in skipped:
        assert item["duration_ms"] == "0"
        assert item["reason"] == "none"


@idf_parametrize("target", ["esp32p4"], indirect=["target"])
def test_sentinel(hwc: Harness) -> None:
    hwc.wait_boot()
    hwc.send("run")
    hwc.status()

    assert SENTINEL_PASSWORD not in hwc.capture
    for index in range(len(SENTINEL_PASSWORD) - 3):
        piece = SENTINEL_PASSWORD[index : index + 4]
        assert piece not in hwc.capture, "a password fragment appeared in the capture (SC-005)"
