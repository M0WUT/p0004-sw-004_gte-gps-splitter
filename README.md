# P0004-SW-004 - GTE GPS Splitter
Firmware for GPS splitter and frequency counter based on GTE. Also serves as demo application for GTE Core.

## Building

The firmware is GTE Core (the [core/](core/) submodule) plus this Instrument's Application Service in [src/](src/). It's minimal so far: everything Core does, and one LCD page with the Instrument's name and version.

```sh
git submodule update --init
pio run -e release
```

The image is `.pio/build/release/firmware.bin`, to go at 0x08000000. Add `-t upload` to flash it over an STLINK.

`release` is what ships. Any `debug_<description>` env is for a test that can't run on `release`, and changes only what it must (Core's [gte.ini](core/gte.ini)).

## Testing

Every commit is tested as GTE Core's are: Core's hardware tests on this firmware's `release` env (all but those marked `test_app`, which need Core's test Application), plus this Instrument's own in [hardware_tests/](hardware_tests/). The pre-commit hook runs them and commits the result as [hardware_tests/REPORT.html](hardware_tests/REPORT.html). A failing test never blocks a commit, so read the report before pushing. Core's [APPLICATION_SOFTWARE_GUIDE.md](core/APPLICATION_SOFTWARE_GUIDE.md#testing-on-hardware) ("Testing on hardware") and [README](core/README.md#testing) say how it works, including how to run the suite in chunks.

Once per clone:

```sh
python3 -m venv hardware_tests/.venv
hardware_tests/.venv/bin/pip install -r hardware_tests/requirements.txt
git config core.hooksPath core/.githooks
```

A whole run by hand, from this repo's root: `hardware_tests/.venv/bin/pytest core/hardware_tests hardware_tests`.

## Releasing

A Release is always a GitHub Release made by GTE Core's release script, never just a pushed tag: GTEs look for Releases, not tags. Commit through the pre-commit hook, tag the commit `vMAJOR.MINOR.PATCH`, push the commit and the tag, then, from this repo's root:

```sh
python3 core/scripts/release.py
```

It checks the tag, the tree and the hardware report, builds `release` (and each `release_<name>`, one per further LCD Board), checks each image's details, and publishes once `publish` is typed: the Release is public at once. It needs `gh`, logged in. Core's [README](core/README.md#releasing) has the details.
