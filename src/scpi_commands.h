// The GTE GPS Splitter's own SCPI commands, as the spec for the Application
// Service (decided in the wayfinder ticket "SCPI command tree for this
// Instrument", issue #13). Every command sits under APPLication: (GTE Core
// USER_MANUAL.md, "The APPLication root").
//
// There are no handlers yet: this file holds only the @scpi blocks, which the
// SCPI manual generator (p0004-sw-003) turns into this Instrument's manual.
// When the Application Service is written, each block moves above its
// r->Register(...) call, as in GTE Core.
//
// Channel suffixes: 1 = input A (PA5), 2 = input B (PA4).
//
// Rule (wayfinder ticket "Prototype: Sky plot page", issue #6): every one of the
// Application's Config Parameters has an alias under APPLication:, with the same
// checks and EEPROM save as SYSTem:GTE:PARameter "APPL",... So far they are
// gateA, gateB, autoGateLimit (Frequency Counter) and skyPlotIds (Display).
#pragma once

// ---------------------------------------------------------------- Frequency Counter

/** @scpi
 * command: APPLication:FETCh#:FREQuency
 * form: query
 * brief: Read a channel's current rolling frequency reading.
 * details: The reading covers the channel's Gate and is updated on every PPS. It is corrected with the GNSS Receiver's qErr. Before the Gate is full, or without valid PPS, it returns 9.91E37 (SCPI NaN) and raises a Warning. Above 40 MHz the reading is returned and Warning 1903 is raised; above about 60 MHz it may be wrong without a Warning.
 * response: Frequency in Hz, or 9.91E37 if there is no valid reading
 * errors: 1901, 1902, -114
 * group: Frequency Counter
 * example: APPL:FETC1:FREQ? | 1.00000000E+07 | Input A reads 10 MHz.
 * example: APPL:FETC2:FREQ? | 9.91E37 | Input B's Gate is not full yet; Warning 1901 is raised.
 */

/** @scpi
 * command: APPLication:FETCh#:FREQuency:STATe
 * form: query
 * brief: Read why a channel's reading is or isn't valid.
 * details: VALid: a full Gate of valid PPS. FILLing: the Gate is not full yet. NOPPs: no PPS within about 1.1 s. NOTime: PPS without valid GNSS time. OVERrange: valid, but above the 40 MHz specified maximum. While any channel is OVERrange, NOPPs or NOTime, STATus:QUEStionable bit 5 (FREQuency) is set.
 * response: VAL, FILL, NOPP, NOT or OVER
 * errors: -114
 * group: Frequency Counter
 * example: APPL:FETC1:FREQ:STAT? | FILL | Input A's Gate is still filling.
 */

/** @scpi
 * command: APPLication:SENSe#:FREQuency:GATE:TIME
 * form: set
 * syntax: APPLication:SENSe#:FREQuency:GATE:TIME <gate>|AUTO|MIN|MAX|DEF
 * brief: Set a channel's Gate, in PPS periods, or Auto.
 * details: The Gate is 1, 2 or 5 times a power of ten from 1 to 1000. A manual Gate gives no reading until a full Gate has passed; the capture history is kept, so a Gate it already covers reads at once. Auto starts at 1 s, steps up once 3 non-overlapping Gates agree within 2 counts, stops at the Auto Gate limit, and drops back to 1 s when the input changes by more than that. An alias of the gateA / gateB Config Parameter. DEF is 1.
 * param: gate | integer 1, 2, 5, 10 ... 1000, AUTO, MIN, MAX or DEF | Gate in PPS periods (seconds)
 * errors: -114, -222, -224
 * group: Frequency Counter
 * example: APPL:SENS1:FREQ:GATE:TIME 10 | Input A counts over 10 s, resolving 0.1 Hz.
 * example: APPL:SENS2:FREQ:GATE:TIME AUTO | Input B chooses its own Gate.
 */

/** @scpi
 * command: APPLication:SENSe#:FREQuency:GATE:TIME
 * form: query
 * brief: Read a channel's Gate setting.
 * response: AUTO, or the Gate in seconds as an integer
 * errors: -114
 * group: Frequency Counter
 * example: APPL:SENS1:FREQ:GATE:TIME? | 10 | Input A's Gate is set to 10 s.
 */

/** @scpi
 * command: APPLication:SENSe#:FREQuency:GATE:TIME:ACTual
 * form: query
 * brief: Read the seconds the channel's current reading covers.
 * details: With a manual Gate this is the Gate once it is full, and less while it fills. In Auto it is the Gate Auto has reached.
 * response: Integer seconds, 0 if there is no reading
 * errors: -114
 * group: Frequency Counter
 * example: APPL:SENS2:FREQ:GATE:TIME:ACT? | 20 | Input B, in Auto, has climbed to a 20 s Gate.
 */

/** @scpi
 * command: APPLication:SENSe:FREQuency:GATE:AUTO:LIMit
 * form: set
 * syntax: APPLication:SENSe:FREQuency:GATE:AUTO:LIMit <limit>|MIN|MAX|DEF
 * brief: Set the longest Gate Auto may reach, for both channels.
 * details: An alias of the autoGateLimit Config Parameter. DEF is 100.
 * param: limit | integer 1, 2, 5, 10 ... 1000, MIN, MAX or DEF | Limit in seconds
 * errors: -222, -224
 * group: Frequency Counter
 * example: APPL:SENS:FREQ:GATE:AUTO:LIM 1000 | Auto may climb to a 1000 s Gate.
 */

/** @scpi
 * command: APPLication:SENSe:FREQuency:GATE:AUTO:LIMit
 * form: query
 * brief: Read the longest Gate Auto may reach.
 * response: Integer seconds
 * group: Frequency Counter
 * example: APPL:SENS:FREQ:GATE:AUTO:LIM? | 100 | Auto stops at a 100 s Gate.
 */

// ---------------------------------------------------------------- GNSS

/** @scpi
 * command: APPLication:GNSS:FIX
 * form: query
 * brief: Read the GNSS Receiver's fix.
 * response: NONE, 2D, 3D or TIME (time only)
 * group: GNSS
 * example: APPL:GNSS:FIX? | 3D | The receiver has a 3D fix.
 */

/** @scpi
 * command: APPLication:GNSS:POSition
 * form: query
 * brief: Read the GNSS Receiver's position.
 * response: Latitude and longitude in degrees, height above mean sea level in metres, comma-separated; 9.91E37 for each without a fix
 * group: GNSS
 * example: APPL:GNSS:POS? | 51.5007,-0.1246,12.3 | 51.5007 N, 0.1246 W, 12.3 m.
 */

/** @scpi
 * command: APPLication:GNSS:TIME
 * form: query
 * brief: Read UTC from the GNSS Receiver.
 * response: ISO 8601 UTC string, or "" without valid GNSS time
 * group: GNSS
 * example: APPL:GNSS:TIME? | "2026-12-13T14:05:09Z" | GNSS time is valid.
 */

/** @scpi
 * command: APPLication:GNSS:SATellite:COUNt
 * form: query
 * brief: Count the satellites used in the fix and the satellites visible.
 * response: Two integers: used,visible
 * group: GNSS
 * example: APPL:GNSS:SAT:COUN? | 14,27 | 14 of the 27 visible satellites are in the fix.
 */

/** @scpi
 * command: APPLication:GNSS:SATellite:LIST
 * form: query
 * brief: List every visible satellite.
 * details: Six fields per satellite, all satellites in one comma-separated line: constellation (GPS, GAL, GLO, BDS, QZSS or SBAS), satellite number, elevation in degrees, azimuth in degrees, C/N0 in dB-Hz, and 1 if used in the fix, else 0.
 * response: constellation,number,elevation,azimuth,cn0,used for each satellite
 * group: GNSS
 * example: APPL:GNSS:SAT:LIST? | GPS,5,62,301,44,1,GAL,11,18,95,31,0 | GPS 5 high in the north-west, used; Galileo 11 low in the east, not used.
 */

/** @scpi
 * command: APPLication:GNSS:PPS:QERRor
 * form: query
 * brief: Read the quantisation error of the next PPS edge.
 * details: From UBX-TIM-TP. The Frequency Counter corrects its readings with it.
 * response: Nanoseconds, or 9.91E37 if unknown
 * group: GNSS
 * example: APPL:GNSS:PPS:QERR? | -4.2 | The next PPS edge will be 4.2 ns early.
 */

/** @scpi
 * command: APPLication:GNSS:AZIMuth:DATA
 * form: query
 * brief: Read the Azimuth History.
 * details: The bin layout is fixed by the Azimuth History page prototype, and this block will be updated to match.
 * response: The average C/N0 in dB-Hz of each azimuth bin, comma-separated, starting at north and going clockwise; 9.91E37 for a bin with no data
 * group: GNSS
 * example: APPL:GNSS:AZIM:DATA? | 38.5,40.1,9.91E37,35.0 | Four bins, one with nothing seen yet.
 */

/** @scpi
 * command: APPLication:GNSS:AZIMuth:CLEar
 * form: event
 * brief: Clear the Azimuth History.
 * details: The same as the reset-stats action on the page. *RST also clears it, along with the Frequency Counter's capture history (both Gates refill and Auto restarts at 1 s); *RST changes no Config Parameter.
 * group: GNSS
 */

// ---------------------------------------------------------------- Display

/** @scpi
 * command: APPLication:DISPlay:SKY:IDS
 * form: set
 * syntax: APPLication:DISPlay:SKY:IDS <state>|ON|OFF
 * brief: Show or hide satellite ID labels on the LCD sky plot.
 * details: An alias of the skyPlotIds Config Parameter, which Soft Key 2 on the sky plot page also toggles. It affects only the LCD; the web page always shows IDs as hover tooltips. DEF is OFF.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON labels every plotted satellite
 * errors: -224
 * group: Display
 * example: APPL:DISP:SKY:IDS ON | Every plotted satellite gets its ID label, e.g. G14.
 */

/** @scpi
 * command: APPLication:DISPlay:SKY:IDS
 * form: query
 * brief: Read whether the LCD sky plot labels satellite IDs.
 * response: 1 if labels are shown, 0 if not
 * group: Display
 * example: APPL:DISP:SKY:IDS? | 0 | No ID labels (the default).
 */
