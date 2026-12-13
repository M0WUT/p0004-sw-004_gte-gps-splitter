# GTE GPS Splitter

The Instrument that splits a GNSS antenna feed in hardware and, through its firmware, shows what the GNSS Receiver sees and counts frequencies against PPS. Built on GTE Core, whose glossary (Instrument, Instrument Board, Application page, user IO connectors, ...) applies here unchanged.

## Language

**GNSS**:
Satellite navigation in general, across every constellation the GNSS Receiver tracks. "GPS" means only the US constellation.
_Avoid_: GPS (for anything but the US constellation)

**GNSS Receiver**:
The receiver module whose serial link and PPS reach the LCD Board through the user IO connectors.
_Avoid_: GPS receiver, GPS module, GPS

**PPS**:
The GNSS Receiver's once-per-second timing pulse, aligned to the start of each second.
_Avoid_: 1PPS, timepulse, tick

**Splitter**:
The hardware-only part of the Instrument that shares the antenna feed between outputs; the firmware neither sees nor controls it.
_Avoid_: distribution amplifier

**Frequency Counter**:
The part of the Instrument that counts input edges between PPS edges to measure frequency.
_Avoid_: counter (on its own), frequency meter

**Gate**:
The interval over which one channel of the Frequency Counter counts: a whole number of PPS periods. Each channel has its own.
_Avoid_: gate time (in seconds unrelated to PPS), window

**Auto Gate**:
The Gate setting under which a channel lengthens its own Gate while successive readings agree, and drops back to one PPS period when its input changes.
_Avoid_: autorange, auto gate time

**Locator**:
The Maidenhead grid locator of the GNSS Receiver's position, worked out from its latitude and longitude.
_Avoid_: grid square, QTH locator, Maidenhead (on its own)

**Tracked satellite**:
A satellite whose signal the **GNSS Receiver** is receiving, whether or not it is a **Used satellite**.
_Avoid_: seen, visible, in view

**Used satellite**:
A **Tracked satellite** in the GNSS Receiver's current fix.
_Avoid_: active, tracking (for in the fix)

**C/N0**:
The strength of a **Tracked satellite**'s signal as the **GNSS Receiver** reports it, in dB-Hz.
_Avoid_: SNR, S/N, signal-to-noise

**Sky Plot**:
The chart of every **Tracked satellite** that has orbit data, placed by azimuth and elevation, North up.
_Avoid_: polar plot, satellite map, skyview

**Azimuth History**:
The average **C/N0** of the **Tracked satellites** low in the sky in each direction around the horizon, gathered since power-up or since the user last reset it.
_Avoid_: azimuth stats, signal map, all-time history; clear (for resetting it)

**Primary clock**:
GTE's local time: UTC plus its own offset or **Auto-BST**. Every time GTE shows or records, such as log timestamps, is in it, and the Clock page shows it first.
_Avoid_: local clock, local time (for the Clock page's clock), main clock

**Secondary clock**:
A second time this Instrument's Clock page can show beside the **Primary clock**, with its own offset from UTC or **Auto-BST**. Nothing else uses it.
_Avoid_: UTC clock, second clock, alternate clock

**Auto-BST**:
The setting under which a clock follows UK rules, GMT in winter and BST in summer, instead of a fixed offset from UTC. The **Primary clock** and the **Secondary clock** each have their own.
_Avoid_: DST, daylight saving, auto timezone
