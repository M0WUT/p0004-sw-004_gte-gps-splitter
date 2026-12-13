# What satellite and fix data the GNSS Receiver reports

Research for [issue #4](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/4) (map: [#1](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/1)).
The receiver is the u-blox MAX-M10S, per [#2](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/2). It runs ROM firmware SPG 5.10, protocol version 34.10 [DS p.2][ID §1.2].
Researched 2026-12-13.

## Recommendation

- **Use UBX only and turn NMEA output off.** UBX carries every field the six pages need. NMEA has no per-satellite health and no `qErr`, and it costs more bytes for less data (see [Is NMEA needed?](#is-nmea-needed)).
- **Periodic message set, all at 1 Hz on UART1:**
  - Fix: `UBX-NAV-PVT`, `UBX-NAV-DOP`, `UBX-NAV-STATUS`
  - Satellites: `UBX-NAV-SAT`, `UBX-NAV-SIG`
  - Time: `UBX-NAV-TIMEUTC`, `UBX-NAV-TIMELS`, `UBX-NAV-CLOCK`, `UBX-TIM-TP`
  - Receiver health: `UBX-MON-RF`, `UBX-MON-COMMS`
  - Epoch marker: `UBX-NAV-EOE`

  Poll `UBX-MON-VER` and `UBX-MON-GNSS` once after configuration.
- **UART at 115200 baud.** That is about 13 % load for a typical sky, 19 % with 64 satellites, and still 65 % at the protocol's theoretical maximum of 255 satellites. The default 9600 baud cannot carry the set.
- **Track four constellations: GPS + Galileo + GLONASS + BeiDou B1C** (plus SBAS and QZSS). The MAX-M10S ships with GPS + Galileo + BeiDou B1I. B1I cannot run alongside GLONASS, so the four-constellation set needs B1C [IM §2.1.3].
- **Configure the RAM layer only, and resend the whole configuration at every host boot.** The MAX-M10S has no flash layer, and its BBR layer survives only while V_BCKP is powered [IM §2]. Probe both baud rates at startup, because the host can reset without the receiver resetting.
- **`qErr` in `UBX-TIM-TP` refers to the *next* time pulse.** The message arrives after the pulse it does not describe, so firmware must hold it and apply it to the following PPS edge [ID §3.18.2][IM §3.9.1 Fig. 17].

## Constellations the M10 can track concurrently

- **Up to four major GNSS at once:** GPS L1C/A, Galileo E1, GLONASS L1OF and BeiDou, plus QZSS L1C/A, QZSS L1S and SBAS [DS §1.3 Table 4][IM §2.1.3].
- **BeiDou B1I cannot be enabled together with B1C or GLONASS L1OF** [DS fn. 13][IM §2.1.3]. The four-constellation set therefore uses B1C: "Concurrent reception of 4 GNSSs with GPS L1 C/A, Galileo E1, BeiDou B1C, and GLONASS L1OF" [IM §2.1.3.1].
- **Factory default on MAX-M10S:** GPS + Galileo + BeiDou B1I, with QZSS and SBAS [DS §1.3]. The generic firmware default table differs (it has BDS off and B1C on), but production values override it [ID "Configuration defaults"].
- **SBAS and QZSS work only with GPS enabled** [DS Table 6 note].
- **Trade-off of B1C:** cold-start sensitivity is −136 dBm against −146 dBm for B1I, and single-constellation cold TTFF is 56 s against 30 s. In the GPS+GAL+GLO+BDS B1C combination, cold TTFF is 23 s and the maximum navigation rate is 4 Hz, which is ample at 1 Hz [DS Tables 2–3]. B1I acquires more BeiDou satellites at low signal levels [IM §2.1.3.1]. Four constellations give the sky plot and Azimuth History the most satellites, so B1C is the better fit here.
- **Confirming at runtime:** `UBX-MON-GNSS` (polled) reports the supported, default and enabled constellations, and the maximum number that can run concurrently [ID §3.14.3].

### How many satellites to size for

- **u-blox does not publish a tracking-channel count** for the M10 or the MAX-M10S. It is not in the data sheet, the integration manual or the interface description. It says only that "the number of tracking channels in use may vary" [IM §2.1.7].
- **Hard upper bound:** `UBX-NAV-SAT.numSvs` and `UBX-NAV-SIG.numSigs` are U1 fields, so neither message can carry more than 255 entries [ID §3.15.13, §3.15.15]. A 4 KiB frame buffer holds the largest possible frame of either message (4096 bytes for NAV-SIG at 255 signals).
- **Planning figures (my estimate, not from u-blox):** about 40 satellites in a typical four-constellation sky, and 64 as a comfortable design figure. Check the real `numSvs` on hardware.
- **Untracked satellites are listed too.** `UBX-NAV-SAT` covers satellites "either known to be visible or currently tracked" [ID §3.15.13]. Its `numSvs` therefore includes predicted-but-untracked satellites (`qualityInd` 0–1, `cno` 0). Pages that show "tracked" satellites should filter on `qualityInd`.

## Field-to-message map

UBX frames are 8 bytes of overhead (sync ×2, class, ID, length U2, checksum ×2) plus the payload [ID §3.2]. All values below are little-endian.

### Per-satellite data (sky plot, Azimuth History, per-satellite page)

| Field | Message.field | Notes |
|---|---|---|
| Constellation | `NAV-SAT.gnssId` | 0 GPS, 1 SBAS, 2 Galileo, 3 BeiDou, 5 QZSS, 6 GLONASS [ID §1.5.2] |
| Satellite ID | `NAV-SAT.svId` | Native number. GLONASS satellites not yet identified are reported as svId 255 [ID §1.5.1, §1.5.3] |
| Elevation | `NAV-SAT.elev` (I1, deg) | Integer degrees, ±90. "Unknown if out of range" [ID §3.15.13] |
| Azimuth | `NAV-SAT.azim` (I2, deg) | Integer degrees, 0–360. Unknown if elevation is out of range |
| C/N0 | `NAV-SAT.cno` (U1, dBHz) | Integer dB-Hz. The host finds the strongest 8 by sorting |
| Used in fix | `NAV-SAT.flags.svUsed` (bit 3) | |
| Health | `NAV-SAT.flags.health` (bits 5…4) | 0 unknown, 1 healthy, 2 unhealthy. `NAV-SIG.sigFlags.health` gives the same per signal |
| Signal quality | `NAV-SAT.flags.qualityInd` (bits 2…0) | 0 no signal … 4 code locked, 5–7 code and carrier locked |
| Pseudorange residual | `NAV-SAT.prRes` (I2, 0.1 m) | |
| Orbit source / ephemeris / almanac | `NAV-SAT.flags.orbitSource`, `ephAvail`, `almAvail` | Useful on the per-satellite page |
| Corrections used | `NAV-SAT.flags.sbasCorrUsed` etc.; `NAV-SIG.corrSource` | |
| Signal ID, GLONASS frequency slot | `NAV-SIG.sigId`, `NAV-SIG.freqId` | `freqId` is slot + 7 |
| Iono model, pseudorange/Doppler used | `NAV-SIG.ionoModel`, `sigFlags.prUsed`/`doUsed` | |
| Galileo OSNMA authentication | `NAV-SIG.sigFlags.authStatus` | |

All `NAV-SAT` signal fields describe one signal per satellite, the L1 subset in [ID §1.5.4]. The M10 is single-band, so `NAV-SIG` has one entry per tracked satellite. Its value is the extra per-signal detail: `sigId`, `freqId`, `corrSource`, `ionoModel` and `authStatus`. `NAV-SIG` lists only signals "currently tracked or searched", not predicted-visible satellites [ID §3.15.15].

### Fix data (receiver details page, sky plot header)

| Field | Message.field | Notes |
|---|---|---|
| Position (lat, lon) | `NAV-PVT.lat`, `lon` (I4, 1e-7 deg) | Maidenhead locator is computed on the host from these. Discard when `flags3.invalidLlh` is set |
| Height | `NAV-PVT.height` (ellipsoid), `hMSL` (mm) | |
| Position accuracy | `NAV-PVT.hAcc`, `vAcc` (mm) | |
| Fix type | `NAV-PVT.fixType` | 0 none, 2 2D, 3 3D, 5 time-only. `NAV-STATUS.gpsFix` is the same value |
| Fix valid | `NAV-PVT.flags.gnssFixOK` | "within DOP & accuracy masks" |
| SBAS/differential applied | `NAV-PVT.flags.diffSoln` | `NAV-SBAS` has the details if wanted |
| Satellites used | `NAV-PVT.numSV` | Count used in the solution. Tracked and visible counts come from `NAV-SAT` |
| PDOP | `NAV-PVT.pDOP` or `NAV-DOP.pDOP` (0.01) | |
| **HDOP, VDOP**, GDOP, TDOP, NDOP, EDOP | `NAV-DOP` (U2, 0.01) | **NAV-PVT has PDOP only**, so `NAV-DOP` is required for HDOP |
| Velocity, ground speed, heading | `NAV-PVT.velN/E/D`, `gSpeed`, `headMot`, `sAcc` | |
| Time to first fix, uptime | `NAV-STATUS.ttff`, `msss` (ms) | |
| Spoofing detector state | `NAV-STATUS.flags2.spoofDetState` | Per-epoch detector state only [ID §3.15.17] |
| Jamming state, antenna status/power, noise, AGC, CW suppression | `MON-RF` (one RF block, L1) | `jammingState` is not deprecated on SPG 5.10, which has no `UBX-SEC-SIG` [ID §3.14.6, §3.8] |
| UART TX buffer usage, overruns | `MON-COMMS.txUsage`, `txPeakUsage`, `overrunErrs` | Confirms on hardware that the baud rate has headroom |
| Firmware, hardware and protocol version | `MON-VER` (polled) | |
| Enabled constellations | `MON-GNSS` (polled) | |

### Time and timepulse (clock page, Frequency Counter)

| Field | Message.field | Notes |
|---|---|---|
| UTC date and time | `NAV-PVT.year…sec`, `nano`; or `NAV-TIMEUTC` | u-blox recommends NAV-PVT's UTC fields for absolute time [IM §3.7.4] |
| Time valid | `NAV-PVT.valid.validDate`, `validTime`, `fullyResolved`; `flags2.confirmedDate/Time`; `NAV-TIMEUTC.valid.validUTC` | Unresolved leap seconds can make the time wrong by ~20 s until `fullyResolved` [IM §3.7.5] |
| Time accuracy | `NAV-PVT.tAcc`, `NAV-TIMEUTC.tAcc`, `NAV-CLOCK.tAcc` (ns) | |
| UTC source standard | `NAV-TIMEUTC.valid.utcStandard`; `TIM-TP.refInfo.utcStandard` | e.g. USNO, BIPM, European labs |
| Leap seconds, next leap second | `NAV-TIMELS.currLs`, `lsChange`, … | |
| Receiver clock bias and drift, frequency accuracy | `NAV-CLOCK.clkB` (ns), `clkD` (ns/s), `fAcc` (ps/s) | |
| Time of the next pulse | `TIM-TP.towMS`, `towSubMS`, `week` | In the time base set by `CFG-TP-TIMEGRID_TP1` |
| **Quantisation error of the next pulse** | `TIM-TP.qErr` (I4, ps) | See [qErr timing](#is-tim-tp-qerr-valid-for-the-next-pps-edge) |
| qErr valid | `TIM-TP.flags.qErrInvalid` (bit 4) | |
| PPS locked to GNSS | `TIM-TP.flags.TpNotLocked` (bit 5) | 1 = "next TP is based on local time and not locked to GNSS" |
| UTC available, time base, RAIM | `TIM-TP.flags.utc`, `timeBase`, `raim` | |

## Message sizes and UART baud rate

Frame sizes are payload + 8, from the interface description's length fields:

| Message | Class/ID | Payload | Frame |
|---|---|---|---|
| NAV-PVT | 0x01 0x07 | 92 | 100 |
| NAV-DOP | 0x01 0x04 | 18 | 26 |
| NAV-STATUS | 0x01 0x03 | 16 | 24 |
| NAV-TIMEUTC | 0x01 0x21 | 20 | 28 |
| NAV-TIMELS | 0x01 0x26 | 24 | 32 |
| NAV-CLOCK | 0x01 0x22 | 20 | 28 |
| NAV-EOE | 0x01 0x61 | 4 | 12 |
| TIM-TP | 0x0d 0x01 | 16 | 24 |
| MON-RF | 0x0a 0x38 | 4 + 24·nBlocks (1) | 36 |
| MON-COMMS | 0x0a 0x36 | 8 + 40·nPorts (1) | 56 |
| **NAV-SAT** | 0x01 0x35 | 8 + 12·numSvs | **16 + 12·N** |
| **NAV-SIG** | 0x01 0x43 | 8 + 16·numSigs | **16 + 16·N** |

The fixed messages total **366 bytes per epoch**. 8N1 framing costs 10 bits per byte.

| Satellites N | NAV-SAT | NAV-SIG | Total per s | Bit rate | Load at 9600 | at 38400 | **at 115200** |
|---|---|---|---|---|---|---|---|
| 40 (typical estimate) | 496 | 656 | 1518 B | 15.2 kbit/s | 158 % ✗ | 40 % | **13 %** |
| 64 (design figure) | 784 | 1040 | 2190 B | 21.9 kbit/s | 228 % ✗ | 57 % | **19 %** |
| 255 (U1 maximum) | 3076 | 4096 | 7538 B | 75.4 kbit/s | ✗ | 196 % ✗ | **65 %** |

**Choose 115200 baud.**

- It is the lowest standard rate that carries even the theoretical maximum [IM §3.2.1 Table 16].
- With 64 satellites, a whole epoch's burst takes about 190 ms. `TIM-TP` therefore reaches the host long before the next PPS edge.
- When the TX buffer overflows the receiver drops messages, and u-blox warns that low baud rates cause buffering problems [IM §3.2.1].
- Even without NAV-SIG, 9600 would run at about 90 % load. The factory configuration already throttles GSV to every 5 s for this reason [DS Table 20 fn. 33][IM §2.1.5].

Supported rates are 4800–921600 baud, 8N1 only, with no flow control. RX tolerance is ±2.5 % [DS §5.1][IM §3.2.1]. Watch `MON-COMMS.txPeakUsage` on hardware to confirm the headroom.

## Is NMEA needed?

**No.** Every field above is in UBX, and NMEA lacks several of them:

- **GSV** carries svid, elevation, azimuth and C/N0, at most 4 satellites per sentence, in sets per constellation and signal [ID §2.7.15]. It has no used-in-fix flag, no health, no residuals and no quality indicator.
- **GSA** lists the satellites used. The full set needs GSV, GSA, GGA (fix, HDOP) and RMC/ZDA (time), all ASCII.
- **Nothing in NMEA carries `qErr`, `TpNotLocked`, `tAcc`, jamming or antenna status.** The Frequency Counter needs UBX regardless.
- **Satellite numbering:** NMEA needs per-version numbering rules (strict or extended) [ID §1.5.3]. UBX uses a plain `gnssId`/`svId`.

Set `CFG-UART1OUTPROT-NMEA = 0`. NMEA input can stay enabled; it is harmless. Disabling NMEA output also removes the six default sentences and NMEA-TXT boot messages from the link.

## Is TIM-TP qErr valid for the next PPS edge?

**Yes, and only for the next edge.**

- **The message describes the next pulse.** "This message contains information on the timing of the **next** pulse at the TIMEPULSE0 output" [ID §3.18.2].
- **It is sent after the previous pulse.** Integration manual Figure 17 shows that after the pulse at UTC 8:29:59, the receiver sends "UBX-TIM-TP for UTC 8:30:00 and e.g. UBX-NAV-PVT for UTC 8:29:59" [IM §3.9.1]. So in each second, `TIM-TP` (towMS = next second) arrives in the gap after the fix calculation, before the edge it describes.
- **Firmware should:**
  1. On receiving `TIM-TP`, store `qErr`, `qErrInvalid`, `TpNotLocked` and `towMS`/`week` as "pending for next edge".
  2. On the next captured PPS edge, attach the pending values to that edge, then clear them. Optionally check that `towMS` matches the time the host expects for that edge, for example from the preceding `NAV-PVT` + 1 s.
  3. Treat an edge as uncorrectable if no `TIM-TP` arrived since the previous edge (a lost or late message), if `qErrInvalid` = 1, or if `TpNotLocked` = 1.
- **u-blox recommends 1 Hz** for both the measurement rate and the time pulse when using `TIM-TP` [ID §3.18.2][IM §3.9.1]. The configuration below does this.
- **Still open, as in #2:** the sign convention of `qErr` and how much it helps on the M10 are not documented. Measure both on hardware.

## Startup configuration

### Configuration layers

| Layer | Survives | Use here |
|---|---|---|
| RAM | Until power-down, RESET_N, most `CFG-RST` types, software standby or PSM off states [IM §2 Table 2] | **Yes.** Write every boot |
| BBR | While V_BCKP or V_IO stays powered. Cleared by RESET_N and hardware-reset `CFG-RST` [IM §2 Table 2][IM §4.1.2] | Not needed |
| Flash | MAX-M10S has none; the integration manual lists only RAM and BBR [IM §2] | n/a |
| OTP | Permanent, irreversible (LNA mode, high-CPU-clock option) [IM §2.1.2, §2.1.7] | **Do not use** |

Writing RAM only, every boot, keeps the host firmware as the single source of truth. The configuration then cannot drift from what the firmware expects after a receiver reset or a module swap. `UBX-CFG-VALSET` takes up to 64 key/value pairs per message, and is NAKed with nothing applied if any key is unknown or the result is invalid [ID §3.10.5].

### Sequence

1. **Find the receiver's current baud rate.** The receiver may be at 9600 (fresh power-up) or still at 115200 (host reset alone).
   - Configure the STM32 UART at 115200 and poll `UBX-MON-VER` (empty payload, class/ID 0x0a 0x04). Wait up to about 1 s for the reply.
   - If there is no reply, wait over 1 s, switch to 9600, and poll again. The wait matters because the M10 disables UART RX for the rest of a one-second period after more than 100 frame errors in that period [IM §3.2.1], so a probe at the wrong rate can briefly deafen it.
   - Optionally pulse RESET_N low for at least 1 ms first, to force a known 9600 state [DS §3.1].
2. **If the receiver answered at 9600, change its baud rate.**
   - Send a `CFG-VALSET` to the RAM layer with only `CFG-UART1-BAUDRATE = 115200`.
   - Don't rely on its ACK: the documents do not say whether the ACK goes out at the old or the new rate.
   - Wait about 100 ms, as u-blox recommends between a baud change and new input [IM §3.2.1]. Then switch the STM32 to 115200 and poll `MON-VER` to confirm.
3. **Send the main `CFG-VALSET`** to the RAM layer (`layers` = 0x01) with the items below. Expect an `ACK-ACK` (0x05 0x01) [ID §3.5.1].
4. **Send the constellation `CFG-VALSET`** in its own message. Any `CFG-SIGNAL-*` change restarts the GNSS subsystem, so wait for the ACK plus 0.5 s before sending anything else [ID §4.9.21][IM §2.1.3]. An invalid combination is NAKed with "inv sig cfg".
5. **Poll `MON-VER` and `MON-GNSS`** for the receiver details page and to confirm the constellations.
6. **Watch for the receiver resetting while running.** If UBX frames stop for more than about 2 s, or NMEA appears, the receiver has lost its RAM configuration (for example after a brown-out). Rerun from step 1.

### Configuration items

Main `CFG-VALSET`, RAM layer:

| Key name | Key ID | Type | Value | Why |
|---|---|---|---|---|
| CFG-UART1OUTPROT-UBX | 0x10740001 | L | 1 | UBX out |
| CFG-UART1OUTPROT-NMEA | 0x10740002 | L | 0 | No NMEA out |
| CFG-RATE-MEAS | 0x30210001 | U2 | 1000 (ms) | 1 Hz, as recommended for TIM-TP |
| CFG-RATE-NAV | 0x30210002 | U2 | 1 | One solution per measurement |
| CFG-NAVSPG-DYNMODEL | 0x20110021 | E1 | 2 (STAT) | Stationary: "used in timing applications", velocity held at 0 [IM §2.2.1]. Use PORT (0) if the Instrument may move while running |
| CFG-MSGOUT-UBX_NAV_PVT_UART1 | 0x20910007 | U1 | 1 | |
| CFG-MSGOUT-UBX_NAV_DOP_UART1 | 0x20910039 | U1 | 1 | |
| CFG-MSGOUT-UBX_NAV_STATUS_UART1 | 0x2091001b | U1 | 1 | |
| CFG-MSGOUT-UBX_NAV_SAT_UART1 | 0x20910016 | U1 | 1 | |
| CFG-MSGOUT-UBX_NAV_SIG_UART1 | 0x20910346 | U1 | 1 | Optional; per-satellite page only |
| CFG-MSGOUT-UBX_NAV_TIMEUTC_UART1 | 0x2091005c | U1 | 1 | |
| CFG-MSGOUT-UBX_NAV_TIMELS_UART1 | 0x20910061 | U1 | 1 | Could be slower, e.g. 60 |
| CFG-MSGOUT-UBX_NAV_CLOCK_UART1 | 0x20910066 | U1 | 1 | |
| CFG-MSGOUT-UBX_NAV_EOE_UART1 | 0x20910160 | U1 | 1 | Marks the end of each epoch's burst |
| CFG-MSGOUT-UBX_TIM_TP_UART1 | 0x2091017e | U1 | 1 | |
| CFG-MSGOUT-UBX_MON_RF_UART1 | 0x2091035a | U1 | 1 | |
| CFG-MSGOUT-UBX_MON_COMMS_UART1 | 0x20910350 | U1 | 1 | |
| CFG-TP-TP1_ENA | 0x10050007 | L | 1 | |
| CFG-TP-PULSE_DEF | 0x20050023 | E1 | 0 (PERIOD) | |
| CFG-TP-PULSE_LENGTH_DEF | 0x20050030 | E1 | 1 (LENGTH) | |
| CFG-TP-PERIOD_TP1 | 0x40050002 | U4 | 1000000 (µs) | |
| CFG-TP-PERIOD_LOCK_TP1 | 0x40050003 | U4 | 1000000 (µs) | |
| CFG-TP-LEN_TP1 | 0x40050004 | U4 | 0 | **No pulse until locked to GNSS time** |
| CFG-TP-LEN_LOCK_TP1 | 0x40050005 | U4 | 100000 (µs) | 100 ms pulse when locked |
| CFG-TP-USE_LOCKED_TP1 | 0x10050009 | L | 1 | |
| CFG-TP-SYNC_GNSS_TP1 | 0x10050008 | L | 1 | |
| CFG-TP-ALIGN_TO_TOW_TP1 | 0x1005000a | L | 1 | Edge on top of second |
| CFG-TP-POL_TP1 | 0x1005000b | L | 1 | Rising edge at top of second |
| CFG-TP-TIMEGRID_TP1 | 0x2005000c | E1 | 0 (UTC) | Also sets the TIM-TP time base |

The `CFG-TP-*` values equal the firmware defaults [ID "Configuration defaults" Table 83]. Set them explicitly so behaviour does not depend on production values, which u-blox says "may be changed in production". With `LEN_TP1` = 0, the TIMEPULSE pin stays idle until the receiver has GNSS time. That suits the Frequency Counter: no edge is better than an unlocked edge. `CFG-TP-ANT_CABLEDELAY` defaults to 50 ns, which only offsets the PPS phase and does not affect a frequency measurement.

Constellation `CFG-VALSET`, RAM layer, sent separately:

| Key name | Key ID | Value |
|---|---|---|
| CFG-SIGNAL-GPS_ENA / GPS_L1CA_ENA | 0x1031001f / 0x10310001 | 1 / 1 |
| CFG-SIGNAL-SBAS_ENA / SBAS_L1CA_ENA | 0x10310020 / 0x10310005 | 1 / 1 |
| CFG-SIGNAL-GAL_ENA / GAL_E1_ENA | 0x10310021 / 0x10310007 | 1 / 1 |
| CFG-SIGNAL-GLO_ENA / GLO_L1_ENA | 0x10310025 / 0x10310018 | 1 / 1 |
| CFG-SIGNAL-BDS_ENA | 0x10310022 | 1 |
| CFG-SIGNAL-BDS_B1_ENA | 0x1031000d | **0** (B1I off: it conflicts with GLONASS) |
| CFG-SIGNAL-BDS_B1C_ENA | 0x1031000f | **1** |
| CFG-SIGNAL-QZSS_ENA / QZSS_L1CA_ENA | 0x10310024 / 0x10310012 | 1 / 1 (u-blox recommends QZSS L1C/A whenever GPS is on [IM §2.1.3]) |

### UBX framing reminders for the host parser

- **Frame layout:** `B5 62 class id lenLo lenHi payload CK_A CK_B`. The checksum is 8-bit Fletcher over class through payload [ID §3.2, §3.4].
- **Epoch grouping:** messages with the same `iTOW` belong to the same navigation epoch [IM §3.7.4]. `NAV-EOE` closes each epoch, so firmware can update the pages once per epoch.
- **Don't use iTOW as time:** it is GPS time without leap seconds and may be invalid. Use NAV-PVT's UTC fields [IM §3.7.4].

## Gaps: requested data the M10 cannot report

- **Maximum tracked satellites or channels:** not published. Use 255 (the U1 limit) for buffer sizing and measure the real count.
- **Resolution:** elevation, azimuth and C/N0 are whole degrees and whole dB-Hz. There is no fractional C/N0 for the Azimuth History average.
- **Satellites without orbit data** have no valid elevation or azimuth, so the sky plot cannot place them. Unidentified GLONASS satellites appear as svId 255.
- **Health is coarse:** unknown, healthy or unhealthy per satellite or signal. Raw health words are not decoded.
- **No confirmation that a pulse was actually output.** The receiver reports in advance, through `TIM-TP.TpNotLocked`, whether the next pulse will be GNSS-locked. The host should also check that a PPS edge arrives each second.
- **`qErr` sign convention and the size of its benefit** are not documented (carried over from #2).
- **No timing/fixed-position mode** on SPG 5.10 (from #2). The stationary dynamic model is the closest setting.
- **No flash configuration layer.** Configuration must be resent each boot.

## Sources

- **[ID]** u-blox, *u-blox M10 SPG 5.10 Interface description*, UBX-21035062 R03, 27 Jun 2023. https://content.u-blox.com/sites/default/files/u-blox-M10-SPG-5.10_InterfaceDescription_UBX-21035062.pdf. Sections used:
  - §1.2 versions, §1.5 identifiers
  - §3.2–3.5 framing, checksum, ACK and polling
  - §3.10.2 CFG-RST, §3.10.5 CFG-VALSET
  - §3.14.2/3/6/9 MON-COMMS, GNSS, RF, VER
  - §3.15.2/4/5/11/13/15/17/22/24 NAV-CLOCK, DOP, EOE, PVT, SAT, SIG, STATUS, TIMELS, TIMEUTC
  - §3.18.2 TIM-TP
  - §4.1–4.7 configuration layers and transactions
  - §4.9.11/12/17/21/25/27–29 configuration keys
  - "Configuration defaults" tables
- **[DS]** u-blox, *MAX-M10S Data sheet*, UBX-20035208 R08, 30 Jan 2026. https://content.u-blox.com/sites/default/files/MAX-M10S_DataSheet_UBX-20035208.pdf. Sections used: §1.2–1.4 performance, constellations and protocols; §3.1 pins; §5.1 UART; §5.3 default interface settings.
- **[IM]** u-blox, *MAX-M10S Integration manual*, UBX-20053088 R05, 28 Apr 2026. https://content.u-blox.com/sites/default/files/MAX-M10S_IntegrationManual_UBX-20053088.pdf. Sections used:
  - §2 memory permanence (Table 2)
  - §2.1.2–2.1.7 basic configuration, signals and message output
  - §2.2.1 dynamic platform
  - §3.2.1 UART
  - §3.4 resets
  - §3.7.3–3.7.5 epochs, iTOW and time validity
  - §3.9 time pulse, including Fig. 17
  - §4.1.2 V_IO and BBR
- Previous research: [docs/research/gnss-receiver.md](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/blob/research/gnss-receiver/docs/research/gnss-receiver.md) (branch `research/gnss-receiver`).
