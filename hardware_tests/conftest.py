"""Loads GTE Core's test plugins, so that pytest core/hardware_tests hardware_tests runs
Core's hardware tests and this Instrument's own on the release firmware (Core's
APPLICATION_SOFTWARE_GUIDE.md, "Testing on hardware")."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "core/hardware_tests"))
from gte_project import PLUGINS  # noqa: E402

pytest_plugins = PLUGINS
