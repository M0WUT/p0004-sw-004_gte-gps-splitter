# Releases

Releasing is always a GitHub Release made by GTE Core's release script, `python3 core/scripts/release.py`, never just a pushed tag ([README](README.md#releasing)). Don't push a version tag without running it, and run it only when the user asks: a Release is public at once.

# Hardware test docstrings

Writing or changing a test in hardware_tests/: its docstring is the hardware test report's "What it checks" text, so follow the rules in the module docstring of [core/hardware_tests/gte_report.py](core/hardware_tests/gte_report.py).

# Instrument coverage

When one of Core's tests doesn't suit this Instrument, the behaviour it checks still gets tested here: make the test work on any Instrument, in Core, or write an Instrument version of it ([What runs](core/APPLICATION_SOFTWARE_GUIDE.md#what-runs)).
