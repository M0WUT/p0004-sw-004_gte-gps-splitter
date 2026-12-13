# Which GNSS Receiver?

Research for [issue #2](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/2) (map: [#1](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/1)).
Researched 2026-12-13.

## Recommendation

**Use the u-blox MAX-M10S.** In firmware, correct each Gate edge with the `qErr` value from `UBX-TIM-TP`, which the M10 reports.

A timing module does not improve PPS jitter enough to justify its cost for this Instrument:

- With a 1 s Gate, the Frequency Counter's own ±1-count error is ±100 ns at 10 MHz and ±40 ns at 25 MHz. The MAX-M10S Gate error is about 42 ns RMS, so it is already at or below that floor.
- A timing module brings the PPS term down to about 7–28 ns. The ±1-count floor stays the same, so total error improves only modestly: roughly 25 % at 10 MHz and about 2× at 25 MHz.
- That improvement costs about 10× (LEA-M8T, £84) to 20× (ZED-F9T, £175) the module price, before counting the dearer antenna.
- Both error terms shrink as 1/N when the Gate is N PPS periods, so a longer Gate is the free way to gain resolution.
- The user already owns a MAX-M10S, so the distributor's out-of-stock status and 20-week lead time do not matter.

## Candidates compared

| | **MAX-M10S** (proposed) | LEA-M8T / NEO-M8T | NEO-F10T | ZED-F9T-20B (LEA-F9T similar) |
|---|---|---|---|---|
| Class | Standard precision, L1 | Timing, L1 | Timing, L1/L5 | Timing, multi-band |
| Time pulse accuracy | **30 ns RMS, 60 ns 99 %** [1] | 20 ns (clear sky) [5] | 10 ns 1σ; **5 ns 1σ with jitter removed** [3] | 5 ns 1σ (2.5 ns differential) [6][7] |
| Time pulse jitter (stated) | not stated separately | not stated | ±8 ns [3] | ±4 ns [6][7] |
| `qErr` in `UBX-TIM-TP` | **Yes**, plus a `qErrInvalid` flag [2] | Not checked (M8 `TIM-TP` is documented in the M8 interface description, not the data sheet) | Implied by the "jitter removed" figure [3] | Not checked (not in the data sheet) |
| Survey-in / fixed-position timing mode | **No** (no `CFG-TMODE` in the M10 SPG 5.10 interface) [2] | Yes, survey-in and fixed mode [5] | Yes; accuracy quoted in fixed-position mode [3] | Yes |
| Concurrent constellations | GPS, GLONASS, Galileo, BeiDou (4) [1] | GPS + Galileo + one of GLONASS or BeiDou (3) [5] | GPS, Galileo, BeiDou, NavIC; L1 + L5 [3] | GPS, Galileo, BeiDou, NavIC; L1/L2/L5 [6] |
| PPS frequency | 0.25 Hz – 10 MHz [1] | 0.25 Hz – 10 MHz, 2 outputs [5] | 0.25 Hz – 25 MHz [3] | 0.25 Hz – 25 MHz [6] |
| Supply (VCC) | 2.7–3.6 V with VIO_SEL open (1.8 V IO option) [1] | 2.7–3.6 V [5] | 2.7–3.6 V, IO at VCC [3] | 2.7–3.6 V [6] |
| Host interfaces | UART, I2C [1] | UART, USB, SPI, DDC [5] | UART only [3] | UART, SPI, I2C, USB [6] |
| UART default | 9600 8N1, NMEA + UBX in, NMEA out [1] | configurable (default not checked) [5] | 38400 8N1, NMEA + UBX in, NMEA out [3] | 38400 8N1, NMEA out [6] |
| Protocols | NMEA 4.11 (2.1–4.10 selectable) + UBX [1] | NMEA 4.0 (2.3/4.1) + UBX [5] | NMEA 4.11 + UBX [3] | NMEA 4.11 + UBX + RTCM 3.3 [6] |
| Antenna | Passive is fine (internal LNA + SAW) [1] | Active recommended | Active L1/L5 antenna recommended [3] | Active multi-band antenna |
| Price, qty 1 (DigiKey UK, ex-VAT, Dec 2026) | **£8.57**; out of stock, 20 weeks lead time, Active [8]. The user already owns a MAX-M10S, so lead time is not a concern | **£84.30** (LEA-M8T-0), 2,403 in stock, Active [9] | Not stocked: "Discontinued at DigiKey", supply constrained [10]. Elsewhere US$115–160 (aggregator, secondary) [11] | **£174.68**, 837 in stock, Active [12] |
| Lifecycle | Mass production [1] | Active at DigiKey; M8 generation (2016 platform) | Mass production per data sheet R06 [3] | Initial production (data sheet R03) [6] |

## How PPS jitter reaches the Frequency Counter

The counters (TIM2 and TIM5, 32-bit) count the input between two PPS edges N periods apart. A measurement has two independent errors:

1. **±1 count of the input**, which is the Gate quantisation: ±1/f, or ±100 ns at 10 MHz and ±40 ns at 25 MHz.
2. **Gate-length error from PPS.** Each edge has error σ, and the two ends are roughly uncorrelated, so the Gate error is √2·σ.

| Receiver | Edge σ | Gate error (√2·σ) | vs ±1 count at 10 MHz (100 ns) | vs ±1 count at 25 MHz (40 ns) |
|---|---|---|---|---|
| MAX-M10S | 30 ns RMS | ≈ 42 ns | well below | about equal |
| LEA-M8T | 20 ns | ≈ 28 ns | below | below |
| NEO-F10T | 10 ns (5 ns with qErr) | ≈ 14 ns (7 ns) | negligible | below |
| ZED-F9T | 5 ns | ≈ 7 ns | negligible | negligible |

Fractional resolution for a 1 s Gate:

- At 10 MHz, the ±1-count floor is 1×10⁻⁷, and MAX-M10S adds about 4×10⁻⁸ RMS.
- At 25 MHz, both terms are about 4×10⁻⁸.

Both terms divide by N for an N-second Gate. To do much better than ±1 count, the counter would need interpolation or reciprocal counting, which no receiver choice provides.

### Free improvement: `qErr` correction in firmware

The receiver times each pulse from its own oscillator, so the pulse lands up to one oscillator tick away from the ideal second. `UBX-TIM-TP` reports that offset (`qErr`, in ps) for the next pulse, and bit 4 of `flags` (`qErrInvalid`) says whether the value is valid [2]. The M10 integration manual recommends a 1 Hz measurement rate and a 1 Hz time pulse when using `UBX-TIM-TP` [4].

Firmware can then compute frequency = counts / (N·1 s + qErr_end − qErr_start) and drop measurements whose `qErrInvalid` is set.

u-blox does not publish how much of the MAX-M10S's 30 ns RMS this removes. The NEO-F10T figures (10 ns falling to 5 ns "jitter removed") show the size of effect on a timing part [3]. **Measure it on hardware**, for example against a 10 MHz reference, before relying on it. The sign convention of `qErr` also needs checking on hardware.

## MAX-M10S integration notes (for later tickets)

- **TIMEPULSE shares a pin with SAFEBOOT_N** through an internal 1 kΩ resistor. If the pin is held low at power-up, the receiver enters safeboot mode [1][4]. Nothing on the GTE user IO input (pull-down, ESD part, MCU default state) may pull it low at start-up.
- **IO levels:** leave VIO_SEL open for 2.7–3.6 V IO. Then VIH ≥ 0.68·V_IO (≈ 2.24 V at 3.3 V) and VOH ≥ V_IO − 0.4 V at 2 mA. TIMEPULSE can drive 4 mA [1]. This connects directly to the STM32H743's 3.3 V IO.
- **UART:** 9600–921600 baud with no flow control. The default is 9600 baud with NMEA GGA/GLL/GSA/GSV/RMC/VTG/TXT, and GSV only every 5 s [1]. Startup setup (#1, "GNSS Receiver setup at startup") should raise the baud rate and enable `UBX-TIM-TP` plus the satellite messages (`UBX-NAV-SAT` or GSV) that the sky plot needs.
- **No timing mode:** the M10 cannot be told it is stationary, so it keeps solving position. The 30 ns figure applies to normal navigation [1][2].
- **Supply:** 2.7–3.6 V, about 10 mA tracking [1].

## If better PPS is wanted later

- **LEA-M8T (£84):** the cheapest u-blox timing upgrade, but 20 ns against 30 ns is not *significantly* better, and it is an older M8 part.
- **ZED-F9T-20B (£175):** the realistic "significantly better" option at 5 ns. It costs 20× the MAX-M10S and needs a multi-band active antenna.
- **NEO-F10T:** good at 10 ns (5 ns corrected), but DigiKey UK lists it as discontinued with constrained supply. Avoid until supply is clear.

Non-u-blox timing modules were not researched.

## Sources

1. u-blox, *MAX-M10S Data sheet*, UBX-20035208 R08, 30 Jan 2026. https://content.u-blox.com/sites/default/files/MAX-M10S_DataSheet_UBX-20035208.pdf (Table 1 timing, §1.4 protocols, Tables 13–14 IO, §5 interfaces)
2. u-blox, *u-blox M10 SPG 5.10 Interface description*, UBX-21035062 R03, 27 Jun 2023, §3.18.2 `UBX-TIM-TP`. https://content.u-blox.com/sites/default/files/u-blox-M10-SPG-5.10_InterfaceDescription_UBX-21035062.pdf
3. u-blox, *NEO-F10T Data sheet*, UBX-22022576 R06, 28 Apr 2026. https://content.u-blox.com/sites/default/files/documents/NEO-F10T_DataSheet_UBX-22022576.pdf
4. u-blox, *MAX-M10S Integration manual*, UBX-20053088 R05, 28 Apr 2026, §3.2.3.3 and §3.9. https://content.u-blox.com/sites/default/files/MAX-M10S_IntegrationManual_UBX-20053088.pdf
5. u-blox, *NEO/LEA-M8T Data sheet*, UBX-15025193 R03, 21 Jun 2016 (mirror; the official copy was not reachable, and R10 exists). https://qsl.net/iz7slz/DOWNLOADS/NEO-LEA-M8T-FW3_DataSheet_(UBX-15025193).pdf
6. u-blox, *ZED-F9T-20B Data sheet*, UBXDOC-963802114-12681 R03, 3 Jan 2025 (Mouser copy). https://mouser.com/datasheet/2/1025/ZED_F9T_20B_DataSheet_UBXDOC_963802114_12681-3531872.pdf
7. u-blox, *LEA-F9T-10B Data sheet*, UBX-20032111 R06, 19 Dec 2024. https://content.u-blox.com/sites/default/files/documents/LEA-F9T_DataSheet_UBX-20032111.pdf
8. DigiKey UK, MAX-M10S-00B. https://www.digikey.co.uk/en/products/detail/u-blox/MAX-M10S-00B/15712906
9. DigiKey UK, LEA-M8T-0. https://www.digikey.co.uk/en/products/detail/u-blox/LEA-M8T-0/7931801
10. DigiKey UK, NEO-F10T-00B. https://www.digikey.co.uk/en/products/detail/u-blox/NEO-F10T-00B/17942669
11. the-esb.com aggregator (Mouser tiers; secondary source). https://the-esb.com/part/neof10t00b~ublox
12. DigiKey UK, ZED-F9T-20B. https://www.digikey.co.uk/en/products/detail/u-blox/ZED-F9T-20B/25651997
