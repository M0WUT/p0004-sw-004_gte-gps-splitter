# P0004-SW-004 - GTE GPS Splitter
Firmware for GPS splitter and frequency counter based on GTE. Also serves as demo application for GTE Core.

## Building

The firmware is GTE Core (the [core/](core/) submodule) plus this Instrument's Application Service in [src/](src/). It's minimal so far: everything Core does, and one LCD page with the Instrument's name and version.

```sh
git submodule update --init
cd core && pio run -c ../platformio.ini -e p0004-pcb-001_v1-gps-splitter
```

The image is `.pio/build/p0004-pcb-001_v1-gps-splitter/firmware.bin`, to go at 0x08000000. Add `-t upload` to flash it over an STLINK.
