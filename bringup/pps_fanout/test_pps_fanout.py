"""Bring-up spike for the GNSS Splitter's Frequency Counter: does one PPS pin, captured
on TIM4, latch TIM2 and TIM5 through ITR3? Not production tests. Ticket: "Bench-test
PPS fan-out from TIM4 to TIM2 and TIM5 on LCD Board v1"
(#12).

Wiring (GND on pin 1 of each connector):
- 10 MHz, 3.3 V CMOS square (PA4/PA5 are not 5 V tolerant), split to both
  CN9 pin 2 (PA4, TIM5_ETR, input B) and CN9 pin 3 (PA5, TIM2_ETR, input A).
- GNSS Receiver PPS to CN7 pin 2 (PB6, TIM4_CH1): Option B, the plan.
- Optionally the same PPS to CN11 pin 2 (PA3, TIM2_CH4) and CN10 pin 3 (PA2,
  TIM5_CH3): Option A, the fallback. Its test skips if they aren't wired.

The "within +-1 of 10 MHz" checks only mean something with a GNSS-disciplined
reference. Run for longer with GTE_PPS_SECONDS (default 600).

  ../p0004-sw-002_claude-firmware/hardware_tests/.venv/bin/python \
    ../p0004-sw-002_claude-firmware/hardware_tests/rigs.py run -- \
    bringup/.venv/bin/pytest bringup/pps_fanout -v
"""

import os
import re
import time
from pathlib import Path

import pytest

PROJECT = Path(__file__).parent
SECONDS = int(os.environ.get("GTE_PPS_SECONDS", "600"))

TRACK = re.compile(
    r"^  (\S+) seconds=(\d+) missed=(\d+) doubled=(\d+) outside\+-1=(\d+) "
    r"worst=(\d+) overcaptures=(\d+)",
    re.M,
)
PAIRS = re.compile(
    r"B A-B pairs=(\d+) disagree>1=(\d+) \| A A-B pairs=(\d+) disagree>1=(\d+) "
    r"\| TIM4 overcaptures=(\d+)"
)


_summary: dict = {}


@pytest.fixture
def summary(flash, open_uart):
    """The spike's last summary after SECONDS, parsed. One run serves every test."""
    if not _summary:
        _summary.update(run_spike(flash, open_uart))
    return _summary


def run_spike(flash, open_uart) -> dict:
    flash(PROJECT)
    uart = open_uart()
    uart.wait_for(r"^PPS n=\d+", timeout=30)
    uart.write(b"r")
    uart.wait_for(r"^Statistics reset", timeout=5)
    time.sleep(SECONDS + 11)  # a summary comes every 10 PPS
    text = uart.text.split("Statistics reset", 1)[1]
    last = text.rsplit("SUMMARY", 1)[1]
    tracks = {
        m.group(1): dict(
            zip(
                ("seconds", "missed", "doubled", "outside", "worst", "overcaptures"),
                map(int, m.groups()[1:]),
            )
        )
        for m in TRACK.finditer(last)
    }
    pairs = PAIRS.search(last)
    assert pairs and len(tracks) == 4, f"no summary in:\n{text[-2000:]}"
    b_pairs, b_disagree, a_pairs, a_disagree, tim4_over = map(int, pairs.groups())
    return {
        "tracks": tracks,
        "B": (b_pairs, b_disagree),
        "A": (a_pairs, a_disagree),
        "tim4_overcaptures": tim4_over,
    }


@pytest.mark.parametrize("option", ["B", "A"])
def test_both_counters_latch_every_pps(summary, option):
    """Every PPS edge gives exactly one capture on TIM2 and on TIM5."""
    tracks = [summary["tracks"][f"{option}.A"], summary["tracks"][f"{option}.B"]]
    if option == "A" and not any(t["seconds"] for t in tracks):
        pytest.skip("Option A not wired (PA3, PA2)")
    assert summary["tim4_overcaptures"] == 0
    for t in tracks:
        assert t["seconds"] >= SECONDS - 2, t
        assert t["missed"] == t["doubled"] == t["overcaptures"] == 0, t


@pytest.mark.parametrize("option", ["B", "A"])
def test_channels_agree(summary, option):
    """Inputs A and B, fed the same 10 MHz, count within 1 of each other."""
    pairs, disagree = summary[option]
    if option == "A" and not pairs:
        pytest.skip("Option A not wired (PA3, PA2)")
    assert pairs >= SECONDS - 2
    assert disagree == 0


@pytest.mark.parametrize("option", ["B", "A"])
def test_count_within_one_of_reference(summary, option):
    """Each second's count is within +-1 of 10 000 000."""
    tracks = [summary["tracks"][f"{option}.A"], summary["tracks"][f"{option}.B"]]
    if option == "A" and not any(t["seconds"] for t in tracks):
        pytest.skip("Option A not wired (PA3, PA2)")
    for t in tracks:
        assert t["outside"] == 0, t
