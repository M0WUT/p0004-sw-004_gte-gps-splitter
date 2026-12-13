"""Shared fixtures for this Instrument's bring-up spikes, which run against a real LCD
Board on an STLINK-V3. Copied from GTE Core's bringup/conftest.py, with only what the
spikes here use.

Set up once:      python3 -m venv bringup/.venv
                  bringup/.venv/bin/pip install -r bringup/requirements.txt
Run everything:   bringup/.venv/bin/pytest bringup -v
Skip flashing:    ... --no-flash   (use what is already on the board)

The bench is shared with GTE Core's suite: take a rig first with Core's
hardware_tests/rigs.py run -- <command>.

Each test flashes its own firmware and asserts on observable behaviour only.
"""

import glob
import re
import subprocess
import threading
import time
from pathlib import Path

import pytest
import serial

HERE = Path(__file__).resolve().parent
PIO = Path.home() / ".platformio/penv/bin/pio"
OPENOCD_DIR = Path.home() / ".platformio/packages/tool-openocd"
STLINK_VCP_GLOB = "/dev/serial/by-id/usb-STMicroelectronics_STLINK-V3_*-if02"


def pytest_addoption(parser):
    parser.addoption(
        "--no-flash", action="store_true", help="do not flash firmware before each test"
    )


def openocd(commands: str, timeout: float = 60) -> str:
    """Run an OpenOCD command string against the STLINK-V3 + STM32H7 and return its
    output."""
    r = subprocess.run(
        [
            str(OPENOCD_DIR / "bin/openocd"),
            "-s",
            str(OPENOCD_DIR / "openocd/scripts"),
            "-f",
            "interface/stlink.cfg",
            "-f",
            "target/stm32h7x.cfg",
            "-c",
            commands,
        ],
        capture_output=True,
        text=True,
        timeout=timeout,
    )
    out = r.stdout + r.stderr
    if "Error: open failed" in out:
        pytest.fail("STLINK-V3 not found - is it attached to the VM?")
    return out


def reset_board():
    openocd("init; reset run; shutdown")


def wait_for_path(pattern: str, timeout: float) -> str:
    end = time.time() + timeout
    while time.time() < end:
        hits = glob.glob(pattern)
        if hits:
            return hits[0]
        time.sleep(0.2)
    pytest.fail(f"{pattern} did not appear within {timeout} s")


class UartCapture:
    """Background reader for the debug UART (STLINK-V3 VCP)."""

    def __init__(self, port: str, baud: int = 115200):
        self._s = serial.Serial(port, baud, timeout=0.1)
        self._buf = bytearray()
        self._lock = threading.Lock()
        self._stop = False
        self._t = threading.Thread(target=self._run, daemon=True)
        self._t.start()

    def _run(self):
        while not self._stop:
            try:
                d = self._s.read(4096)
            except serial.SerialException:
                break
            if d:
                with self._lock:
                    self._buf += d

    @property
    def text(self) -> str:
        with self._lock:
            return self._buf.decode("ascii", "replace")

    def clear(self):
        with self._lock:
            self._buf.clear()

    def write(self, data: bytes):
        self._s.write(data)

    def wait_for(self, regex: str, timeout: float) -> re.Match:
        end = time.time() + timeout
        r = re.compile(regex, re.M)
        while time.time() < end:
            m = r.search(self.text)
            if m:
                return m
            time.sleep(0.1)
        pytest.fail(
            f"UART: /{regex}/ not seen within {timeout} s. "
            f"Last output:\n{self.text[-2000:]}"
        )

    def close(self):
        self._stop = True
        self._t.join(1)
        self._s.close()

    def save(self, path: Path):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(self.text)


@pytest.fixture
def flash(request):
    """flash(project_dir, env=None): build and flash a PlatformIO project (skipped with
    --no-flash)."""

    def _flash(project: Path, env: str | None = None):
        if request.config.getoption("--no-flash"):
            return
        key = (str(project), env)
        if _last_flashed.get("key") == key:
            return  # already on the board from an earlier test in this session
        cmd = [str(PIO), "run", "-d", str(project), "-t", "upload"] + (
            ["-e", env] if env else []
        )
        r = subprocess.run(cmd, capture_output=True, text=True, timeout=600)
        assert (
            r.returncode == 0 and "Verified OK" in r.stdout + r.stderr
        ), f"flash failed:\n{(r.stdout + r.stderr)[-3000:]}"
        time.sleep(1)  # the STLINK-V3 VCP can re-enumerate after programming
        _last_flashed["key"] = key

    return _flash


_last_flashed: dict = {}


@pytest.fixture
def open_uart(request):
    """open_uart() -> UartCapture on the debug UART. Call it after flashing (the VCP may
    re-enumerate)
    and before resetting the board. The capture is saved to logs/<test>.uart.log on
    teardown.
    """
    caps = []

    def _open():
        port = wait_for_path(STLINK_VCP_GLOB, 15)
        cap = UartCapture(port)
        caps.append(cap)
        return cap

    yield _open
    for cap in caps:
        cap.close()
        cap.save(HERE / "logs" / f"{request.node.name}.uart.log")
