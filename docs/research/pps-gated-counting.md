# PPS-gated counting on TIM2 and TIM5 (STM32H743VIT6)

Research for [#3](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/3), part of the map in [#1](https://github.com/M0WUT/p0004-sw-004_gte-gps-splitter/issues/1).

**Question.** How do TIM2 and TIM5 each count an external signal up to about 25 MHz (and at least 10 MHz with headroom), gated over a whole number of PPS periods? This note covers external clock mode 1 against mode 2, whether TIM5 has an ETR input on the H743, the input-frequency limits, how one PPS edge latches both counters at the same instant, the resolution and error sources, and which pin functions LCD Board v2 must bring out.

## Sources

| Tag | Document |
|---|---|
| **RM** | ST RM0433 Rev 9, *STM32H742, STM32H743/753 and STM32H750 reference manual*: §39 General-purpose timers (TIM2/TIM3/TIM4/TIM5), §8 RCC Table 57 |
| **DS** | ST DS12110 Rev 11, *STM32H742xI/G STM32H743xI/G datasheet*: pinout table, alternate-function table, Table 93 *TIMx characteristics* |
| **AN** | ST AN4776 Rev 5, *General-purpose timer cookbook for STM32 microcontrollers*: §2 *Timer clocking using external clock-source* |
| **HAL** | STM32H7 HAL `stm32h7xx_hal_tim_ex.h` (in the local STM32duino core, `~/.platformio/packages/framework-arduinoststm32/system/Drivers/STM32H7xx_HAL_Driver/Inc/`) |
| **CORE** | GTE Core firmware ([p0004-sw-002_claude-firmware](https://github.com/M0WUT/p0004-sw-002_claude-firmware)): `variants/p0004_pcb_001_v1/variant_p0004_pcb_001_v1.cc`, `include/STM32FreeRTOSConfig.h`, `lib/drivers/src/gte/buzzer.cc` |
| **M10** | u-blox MAX-M10S data sheet UBX-20035208 R08; u-blox M10 SPG 5.10 interface description UBX-21035062 |

## Recommended scheme

1. **Count in external clock mode 2 (ETR) on both timers.** Input A goes to TIM2_ETR and input B to TIM5_ETR, with `ECE=1`, `ETPS=00` (no prescaler) and `ETF=0000` or `0001`. Each counter free-runs over its full 32 bits (`ARR=0xFFFFFFFF`) and is never stopped or reset.
2. **Timestamp every PPS edge by input capture on each timer.** The PPS net drives one TIM2 channel and one TIM5 channel; on LQFP100, TIM2 and TIM5 cannot share a pin. Each rising PPS edge copies CNT into CCRx in both timers on the same timer-clock edge. Firmware handles a capture interrupt once a second (or DMA, which is optional) and accumulates `delta = CCR[k] − CCR[k−1]` as unsigned 32-bit modular differences into a 64-bit sum.
3. **A gate is N consecutive per-second deltas.** Frequency = Σdelta / N seconds of GNSS time. The end capture of one gate is the start of the next, so back-to-back gates have no dead time. Gates of any length work because no single delta can wrap.
4. **Gate validity** comes from software. A gate is valid only if N PPS edges arrived with no over-capture (`CCxOF`) and the receiver reported a good time pulse. An optional refinement corrects each gate length with the receiver's `qErr` (UBX-TIM-TP).

This is ST's own frequency-meter recipe from AN4776 §2.6 (TIM2 clocked from ETR, reference edges captured on a channel with DMA), with the GNSS PPS as the reference. A single-PPS-pin variant is described below as an alternative.

## 1. External clock mode 1 (TI1/TI2) vs mode 2 (ETR)

- **Mode 1** (`SMS=0111`): TRGI clocks the counter, and `TS` selects TRGI. For an external pin it must be TI1FP1 (`TS=00101`), TI2FP2 (`00110`) or TI1F_ED (`00100`). Only TI1 and TI2 can clock the counter; TI3 and TI4 cannot. Each input is synchronised first, then filtered and edge-detected. (RM §39.3.3 "External clock source mode 1", SMCR TS/SMS; AN §2.3.)
- **Mode 2** (`ECE=1`): the counter counts edges on ETRF. ETR passes through polarity → an **asynchronous** /1, /2, /4, /8 divider (`ETPS`) → resynchronisation → filter (`ETF`). AN §2.4: "The ETR timer input is the only timer input that features a prescaler stage before the resynchronization stage. This prescaler stage is fully asynchronous." (RM §39.3.3 "External clock source mode 2", Figure 427; RM §39.4.3 ECE/ETPS.)
- **Why mode 2 is recommended here:**
  - In mode 1, TS is taken by the clock input. In mode 2, TS stays free, so the timer can also use an internal trigger (ITRx/TRC). That is what makes the single-PPS-pin alternative possible. RM §39.4.3 ECE note: ECE "can be used simultaneously with reset, gated and trigger mode", provided TRGI is not ETRF.
  - ETR's asynchronous prescaler gives a way past the synchronous limit if a later version needs more than 60 MHz.
  - It matches AN §2.6 directly: ETR clocks the timer and a channel captures the reference.
- **Mode 1 is also viable** at 25 MHz and has the higher synchronous limit (see §3). If v2 routing makes ETR awkward, count on TI1/TI2 and capture PPS on CH3/CH4. The single-PPS-pin variant then becomes unavailable.

## 2. Does TIM5 have an ETR input on the H743? Yes

- RM §39 covers TIM2–TIM5 with the same SMCR (ECE/ETPS/ETF/ETP) and a `TIMx_AF1.ETRSEL` mux (RM Figure 427). HAL defines `TIM_TIM5_ETR_GPIO` (ETRSEL=0, the pin) alongside SAI2/SAI4 frame-sync sources. Leave ETRSEL at 0.
- **DS pin/AF table:** TIM5_ETR is **PA4 (AF2)** and PH8 (AF2). PH8 is not bonded on LQFP100, so on the STM32H743**V**IT6 **PA4 is the only TIM5_ETR pin**. PA4 is LQFP100 pin 28, I/O structure `TT_a`, which means 3.3 V tolerant and **not** 5 V tolerant.
- **TIM2_ETR** shares a pin with TIM2_CH1, on **PA0, PA5 or PA15 (all AF1)**.
- **TIM5_CH1–CH4** on LQFP100 exist only on **PA0–PA3 (AF2)**. The same pins carry TIM2_CH1–CH4 on AF1, and a pin carries only one AF at a time. Other TIM2 channel pins: CH1 PA5/PA15, CH2 PB3, CH3 PB10, CH4 PB11 (AF1). (The local STM32duino `PeripheralPins.c` for the H743V variant lists the same PA0–PA3/PA5/PA15/PB3/PB10/PB11 channel mapping. It does not list ETR pins.)

## 3. Input-frequency limits

**Timer kernel clock in GTE Core.** CORE sets SYSCLK 480 MHz, HCLK /2 = 240 MHz, APB1 /2 and TIMPRE=0. By RM Table 57, D2PPRE1=100 with TIMPRE=0 gives `F_timx_ker_ck = F_hclk1` = **240 MHz** for the APB1 timers, which include TIM2 and TIM5. Core's own code derives the timer clock the same way (`buzzer.cc`, `fatal.cc`). Both counters therefore run from the same 240 MHz clock. Every limit below scales with this clock: if Core ever lowers HCLK or changes the APB1/TIMPRE settings, re-check them.

| Path | Limit (source) | At TIMxCLK = 240 MHz | 25 MHz headroom |
|---|---|---|---|
| ETR, `ETPS=00` | ETRP ≤ ¼·CK_INT (RM §39.4.3 ETPS; RM §39.3.3 "at most ¼ of TIMxCLK") | **60 MHz** | 2.4× (10 MHz: 6×) |
| ETR, `ETPS=/2,/4,/8` | ETRP after the divider ≤ ¼·CK_INT (same) | 120 / 240 / 480 MHz *nominal* | see note |
| TI1/TI2, mode 1 | fEXT ≤ fTIMxCLK/2 (DS Table 93, guaranteed by design) | 120 MHz | 4.8× |
| TI1/TI2, mode 1 | TIMCLK ≥ 3 × f_input (AN §2.2/§2.3, more conservative) | 80 MHz | 3.2× |

Notes:
- The stricter ETR figure (RM's ¼) is the one to design to: **60 MHz maximum without the prescaler**. AN §2.4 quotes a looser ⅓ rule for ETRP, but the H7 RM says ¼.
- The datasheet does not specify the toggle rate the pad and the asynchronous ETR divider can accept, so the /8 "480 MHz" is a register-level bound only. Above ~60 MHz the prescaler is needed, and the actual ceiling must be measured on the board. Each prescaler step also multiplies the ±1-count quantisation by the divide ratio (§5).
- **Duty cycle.** Without the prescaler, each half-cycle must survive resynchronisation (AN §2.2: a two-flip-flop synchroniser, 2–3 kernel-clock delay). At 25 MHz and 50 % duty, each phase is 20 ns ≈ 4.8 kernel clocks, which is comfortable. Very asymmetric inputs, such as narrow pulses, eat into this. The prescaler removes the concern because its output is a divided square wave.
- **ETR filter.** At most `ETF=0001` (f_CK_INT, N=2 → rejects glitches under ~8.3 ns). Longer filters (N≥4 at 240 MHz = 16.7 ns) come too close to the 20 ns half-period at 25 MHz (RM §39.4.3 ETF table).
- The pin needs a clean 0–3.3 V logic edge. A sine 10 MHz reference must be squared by a comparator or Schmitt buffer on the board, and the timer cannot help with this. Watch PA4's `TT_a` rating.

## 4. Latching both counters on one PPS edge

**TIM2 and TIM5 cannot trigger each other directly.** RM Table 341 (*TIMx internal trigger connection*):

| Slave | ITR0 | ITR1 | ITR2 | ITR3 | ITR4 | ITR5 | ITR6 | ITR7 | ITR8 |
|---|---|---|---|---|---|---|---|---|---|
| TIM2 | TIM1 | TIM8 | TIM3 | TIM4 | ETH PPS | USB1 OTG_HS SOF | USB2 OTG_FS SOF | – | – |
| TIM5 | TIM1 | TIM8 | TIM3 | TIM4 | – | – | fdcan1_soc | USB1 OTG_HS SOF | USB2 OTG_FS SOF |

Neither timer appears in the other's ITR list. Both, however, receive **TIM1, TIM8, TIM3 and TIM4 on the same ITR0–ITR3**.

### Option A (recommended): direct input capture on each timer

- Wire the PPS net to one TIM2 channel and one TIM5 channel, for example **PA2 = TIM5_CH3 (AF2)** and **PA3 = TIM2_CH4 (AF1)**, tied together on the board. PB10/PB11 also work for TIM2_CH3/CH4.
- Configure each channel as an input capture on TIx (`CCxS=01`), rising edge, `ICxF` filter set (for example `0011`: f_CK_INT, N=8, ≈33 ns, to reject glitches on the PPS line), with `CCxIE` and optionally `CCxDE` (RM §39.3.5 *Input capture mode*).
- Both captures resynchronise the same edge to the same 240 MHz kernel clock. Their latency (synchroniser plus filter) is fixed and the same at both ends of a gate, so it cancels. Each latches CNT on the same kernel-clock edge, give or take the one clock of metastability uncertainty.
- Fully documented by ST and needs no third timer. It costs two MCU pins for one PPS net.

### Option B (fewer pins): one PPS pin into a master timer, fanned out by TRGO

- PPS drives a channel of **TIM4** (ITR3 on both), **TIM1** (ITR0) or **TIM8** (ITR1). Avoid **TIM3** (ITR2), because GTE Core's buzzer owns it (CORE `buzzer.cc`).
- Master: put the master in reset slave mode on TI1FP1 with `MMS=000`, or capture on CH1 with `MMS=011` ("Compare Pulse ... as soon as a capture or a compare match occurred", RM §39.4.2 MMS), so that each PPS edge produces a TRGO pulse.
- Slaves (TIM2/TIM5): `ECE=1` (ETR clock, mode 2), `TS` = that ITR, `SMS=0000`, and a channel with `CCxS=11` (**IC mapped on TRC**). The RM states this "is working only if an internal trigger input is selected through TS" (RM §39.4.7 TIMx_CCMR1, CC1S).
- This needs only one PPS pin, and the master timer also timestamps PPS against the kernel clock, which helps with missing-PPS detection. **Caveat:** ST does not explicitly document the combination of ECE=1, SMS=0000, TS=ITRx and CCxS=TRC capture. It follows from the block diagram (RM Figure 404 / AN Figure 8: ITR → TRC → ICx), but it must be **verified on the bench** before v2 relies on it. This option is unavailable if the counters use mode 1.

### Interrupt vs DMA

PPS arrives once a second and CCRx holds its value until the next PPS, so firmware has up to about 1 s to read it. A 1 Hz capture interrupt per timer is ample. DMA (`CCxDE`, as AN §2.6 does) is optional and only removes the interrupt. Check `CCxOF` (over-capture, RM §39.3.5) and discard the gate if it is set. RM advises reading the data before the overcapture flag.

## 5. Resolution

- **Quantisation: ±1 count per gate** (the start and end captures each fall somewhere within one input period) → **±1/N Hz** for an N-second gate:

  | Gate N | Resolution | Relative at 10 MHz | Relative at 25 MHz |
  |---|---|---|---|
  | 1 s | 1 Hz | 1×10⁻⁷ | 4×10⁻⁸ |
  | 10 s | 0.1 Hz | 1×10⁻⁸ | 4×10⁻⁹ |
  | 100 s | 0.01 Hz | 1×10⁻⁹ | 4×10⁻¹⁰ |

  With `ETPS` /k, this becomes ±k counts, or ±k/N Hz.
- **Counter span.** 2³² counts wraps after 171.8 s at 25 MHz (71.6 s at the 60 MHz limit). Per-second deltas never come near that, so the 64-bit accumulated sum makes the gate length unlimited. Firmware needs no overflow interrupt.

## 6. Error sources

1. **±1-count quantisation** (above). This dominates for short gates.
2. **PPS timing error.** MAX-M10S time-pulse accuracy is **30 ns RMS, 60 ns 99 %** (M10 data sheet). The gate-length error is the difference between two edge errors: about 42 ns RMS if they are independent, or 4.2×10⁻⁸ at N=1 (≈0.4 Hz at 10 MHz, ≈1 Hz at 25 MHz). It falls as 1/N because the errors do not accumulate. This is comparable to the quantisation error at 1 s gates. The M10 reports a per-pulse quantisation error `qErr` (ps) in **UBX-TIM-TP** (interface description §3.18.2). Firmware can correct each gate's length by the difference in qErr across it. Confirm the sign convention before using it. If the user picks a timing-grade receiver later, this term shrinks.
3. **PPS capture synchronisation.** The PPS edge is sampled by the 240 MHz kernel clock, so its timing jitters by up to one clock (4.17 ns). That is well under one 25 MHz input period (40 ns), so it is absorbed into the ±1 count. The fixed synchroniser and filter latency (AN §2.2: 2–3 clocks, plus ICxF) is the same at both ends and cancels.
4. **MCU clock (25 MHz HSE / PLL) accuracy does not enter the result.** The gate is defined by GNSS time and the counter counts the input itself. The kernel clock only has to keep the input under the limits in §3.
5. **Signal integrity on the inputs.** Slow edges, noise or ringing cause double counts. This needs a squarer with hysteresis on v2. The digital filter (`ETF`/`ICxF`) helps only marginally at 25 MHz (§3).
6. **Missing, extra or holdover PPS.** If the receiver loses its fix it may keep pulsing in holdover or stop. Validate N edges per gate (option B's master-timer capture can also check that each period is 240 M ± tolerance kernel clocks) and gate on the receiver's time-valid flags.
7. **Input above limit.** Above 60 MHz on ETR without the prescaler, counts are silently lost. The firmware cannot detect this from counts alone, so the documented range should stop at the safe limit.

## 7. Pin functions LCD Board v2 must bring out

STM32H743VIT6 (LQFP100). These are the functions v2 needs, regardless of v1's pinout:

| Signal | Required function | LQFP100 options | Recommended |
|---|---|---|---|
| Counter input A | **TIM2_ETR** (AF1) | PA0, PA5, PA15 | **PA5** (PA0 is also the only TIM5_CH1; PA15 is JTDI) |
| Counter input B | **TIM5_ETR** (AF2) | **PA4 only** (PH8 not on LQFP100) | **PA4** (`TT_a`: 3.3 V maximum) |
| PPS → TIM2 capture | **TIM2_CH3 or TIM2_CH4** (AF1) (or CH2) | CH3: PA2, PB10. CH4: PA3, PB11. CH2: PA1, PB3 | **PA3** (TIM2_CH4) |
| PPS → TIM5 capture | **TIM5_CH1–CH4** (AF2) | PA0–PA3 only | **PA2** (TIM5_CH3) |

- The two PPS pins are one net on the board. If v2 can spare only **one** PPS pin, use option B and bring PPS to a **TIM4_CH1/CH2** (PB6/PB7 or PD12/PD13), **TIM1_CH1/CH2** (PA8/PE9, PA9/PE11) or **TIM8_CH1/CH2** (PC6/PC7) pin. These are occupied on v1 (LEDs, I²C, W5500, soft keys), so v2 would need to free one, and the option still has to be bench-verified (§4).
- If the counters move to mode 1 instead, the functions become **TIM2_CH1/CH2** and **TIM5_CH1/CH2** for the inputs, plus TIM2_CH3/4 and TIM5_CH3/4 for PPS. On LQFP100 that puts three of the four TIM5 functions on PA0–PA3, and they compete with TIM2 for those same pins.
- The MAX-M10S TIMEPULSE pin is also **SAFEBOOT_N** (1 kΩ internal). If it is held low at power-up the receiver enters safeboot (M10 data sheet pin notes). v2 must not pull the PPS net low: leave the MCU capture pins without pull-down, and do not add a pull-down to the net.
- The GNSS UART pins are outside the scope of this ticket.

## Firmware sketch (register level)

```text
TIM2/TIM5:  PSC=0, ARR=0xFFFFFFFF
            AF1.ETRSEL=0 (GPIO); SMCR: ETP=0, ETPS=00, ETF=0000|0001, ECE=1, SMS=000
            CCMRx: CCyS=01 (TIy), ICyF=0011, ICyPSC=00;  CCER: CCyP=0, CCyNP=0, CCyE=1
            DIER: CCyIE=1 (or CCyDE=1)
            CR1: CEN=1   -- start both, order irrelevant (only deltas are used)
PPS ISR:    c = CCRy; if (SR & CCyOF) -> mark gate invalid, clear
            sum += (uint32_t)(c - last); last = c; if (++k == N) publish sum/N, sum = 0, k = 0
```

GTE Core keeps TIM2 and TIM5 free for Applications (CORE `STM32FreeRTOSConfig.h`, `fatal.cc`). The STM32duino H743V variant defaults `TIMER_TONE`/`TIMER_SERVO` to TIM6/TIM7, so nothing in the framework claims them.

## Open points

- Bench-verify option B (ECE + TRC capture from an ITR) if v2 offers only one PPS pin.
- Measure the real ETR ceiling with the prescaler if a range above 60 MHz is ever wanted.
- Pick the input conditioning (comparator/Schmitt, termination, AC coupling) for v2. It sets the minimum input amplitude and how often double counts occur.
- Decide whether to apply the UBX-TIM-TP `qErr` correction. That ties into the GNSS receiver setup ticket.
