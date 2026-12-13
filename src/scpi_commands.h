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
// gateA, gateB, autoGateLimit (Frequency Counter), skyPlotIds (Display) and the
// Clock page's (Clock): showPrimaryClock, showSecondaryClock, secondaryUtcOffset,
// secondaryAutoBst, secondaryClockSize, clockHours, clockFont, primaryClockColour,
// secondaryClockColour, nixieGlowColour, nixieScrollEvery, sevenSegmentUnlit,
// sevenSegmentSlanted and blinkSeparators. GTE Core's primaryUtcOffset and
// primaryAutoBst are Linked into the Application, so they have aliases too;
// every edit goes to CORE, with CORE's checks.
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
 * brief: Count the satellites used in the fix and the satellites tracked.
 * details: Tracked satellites are those whose signal the GNSS Receiver is receiving. Satellites it only predicts to be in the sky are not counted.
 * response: Two integers: used,tracked
 * group: GNSS
 * example: APPL:GNSS:SAT:COUN? | 14,27 | 14 of the 27 tracked satellites are in the fix.
 */

/** @scpi
 * command: APPLication:GNSS:SATellite:LIST
 * form: query
 * brief: List every tracked satellite.
 * details: Six fields per satellite, all satellites in one comma-separated line: constellation (GPS, GAL, GLO, BDS, QZSS or SBAS), satellite number, elevation in degrees, azimuth in degrees, C/N0 in dB-Hz, and 1 if used in the fix, else 0. Only satellites whose signal the GNSS Receiver is receiving are listed, not those it only predicts to be in the sky. Elevation and azimuth are 9.91E37 for a satellite with no orbit data.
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
 * details: 36 bins of 10 degrees each, the first covering 0 to 10 degrees (north to just east of north) and the rest following clockwise. Each bin holds the mean of every per-second C/N0 sample from a Tracked satellite below 45 degrees elevation whose azimuth falls in it, SBAS included, since power-up or the last reset. Gathering continues without a fix and pauses with no GNSS Receiver.
 * response: 36 comma-separated values, the average C/N0 in dB-Hz of each bin, or 9.91E37 for a bin with no data
 * group: GNSS
 * example: APPL:GNSS:AZIM:DATA? | 38.5,40.1,9.91E37,35.0,... | The first four of 36 bins: 0 to 10 degrees averages 38.5 dB-Hz, and 20 to 30 degrees has seen nothing yet.
 */

/** @scpi
 * command: APPLication:GNSS:AZIMuth:RESet
 * form: event
 * brief: Reset the Azimuth History.
 * details: Empties every bin; the same as Reset Stats on the Azimuth History page, which resets only the Azimuth History. *RST also resets it, along with the Frequency Counter's capture history (both Gates refill and Auto restarts at 1 s); *RST changes no Config Parameter.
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

// ---------------------------------------------------------------- Clock
// Decided in the wayfinder ticket "Prototype: Clock page", issue #10.

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:STATe
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:PRIMary:STATe <state>|ON|OFF|DEF
 * brief: Show or hide the Primary clock on the Clock page.
 * details: An alias of the showPrimaryClock Config Parameter. With both clocks hidden the Clock page stays in the carousel and says so. DEF is ON.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON shows the Primary clock
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:STAT OFF | Only the Secondary clock is shown.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:STATe
 * form: query
 * brief: Read whether the Primary clock is shown.
 * response: 1 if shown, 0 if not
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:STAT? | 1 | The Primary clock is shown.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:STATe
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SECondary:STATe <state>|ON|OFF|DEF
 * brief: Show or hide the Secondary clock on the Clock page.
 * details: An alias of the showSecondaryClock Config Parameter. While both clocks give the same time, only the Primary clock is shown. DEF is ON.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON shows the Secondary clock
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:STAT OFF | Only the Primary clock is shown.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:STATe
 * form: query
 * brief: Read whether the Secondary clock is shown.
 * response: 1 if shown, 0 if not
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:STAT? | 1 | The Secondary clock is shown.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:OFFSet
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:PRIMary:OFFSet <hours>|MIN|MAX|DEF
 * brief: Set the Primary clock's offset from UTC.
 * details: A Linked alias of GTE Core's primaryUtcOffset Config Parameter: the Primary clock is GTE's local time, used for every timestamp GTE shows or records, so the value is stored once, in CORE. Refused with -221 while the Primary clock's Auto-BST is on. DEF is 0.
 * param: hours | number -12 to 14 in steps of 0.25, MIN, MAX or DEF | Offset from UTC in hours
 * errors: -221, -222, -224
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:OFFS 5.5 | The Primary clock shows UTC+5:30.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:OFFSet
 * form: query
 * brief: Read the Primary clock's offset from UTC.
 * response: Hours, a multiple of 0.25 (the fixed offset, even while Auto-BST is on)
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:OFFS? | 0 | The Primary clock shows UTC.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:BST
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:PRIMary:BST <state>|ON|OFF|DEF
 * brief: Turn the Primary clock's Auto-BST on or off.
 * details: A Linked alias of GTE Core's primaryAutoBst Config Parameter. While it is on, the Primary clock follows UK rules, GMT in winter and BST in summer, and is labelled GMT or BST. DEF is OFF.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON follows UK rules
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:BST ON | The Primary clock shows GMT or BST.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:BST
 * form: query
 * brief: Read whether the Primary clock's Auto-BST is on.
 * response: 1 if on, 0 if off
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:BST? | 0 | Auto-BST is off.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:OFFSet
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SECondary:OFFSet <hours>|MIN|MAX|DEF
 * brief: Set the Secondary clock's offset from UTC.
 * details: An alias of the secondaryUtcOffset Config Parameter. Refused with -221 while the Secondary clock's Auto-BST is on. DEF is 0.
 * param: hours | number -12 to 14 in steps of 0.25, MIN, MAX or DEF | Offset from UTC in hours
 * errors: -221, -222, -224
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:OFFS -5 | The Secondary clock shows UTC-5.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:OFFSet
 * form: query
 * brief: Read the Secondary clock's offset from UTC.
 * response: Hours, a multiple of 0.25
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:OFFS? | 0 | The Secondary clock shows UTC.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:BST
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SECondary:BST <state>|ON|OFF|DEF
 * brief: Turn the Secondary clock's Auto-BST on or off.
 * details: An alias of the secondaryAutoBst Config Parameter. While it is on, the Secondary clock follows UK rules, GMT in winter and BST in summer, and is labelled GMT or BST. DEF is OFF.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON follows UK rules
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:BST ON | The Secondary clock shows GMT or BST.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:BST
 * form: query
 * brief: Read whether the Secondary clock's Auto-BST is on.
 * response: 1 if on, 0 if off
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:BST? | 0 | Auto-BST is off.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:SIZE
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SECondary:SIZE BIG|SMALl|DEF
 * brief: Set the Secondary clock's size on the Clock page.
 * details: An alias of the secondaryClockSize Config Parameter. BIG gives two equal rows on the LCD (equal cards on the web page) with full-size seconds; SMALl gives the Primary clock large with the Secondary clock on a line below (2 : 1 cards), with small seconds. DEF is BIG.
 * param: size | BIG, SMALl or DEF | Secondary clock size
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:SIZE SMAL | The Primary clock fills the page.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:SIZE
 * form: query
 * brief: Read the Secondary clock's size.
 * response: BIG or SMAL
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:SIZE? | BIG | Two equal rows.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:HOURs
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:HOURs 12|24|DEF
 * brief: Show both clocks in 12 h or 24 h time.
 * details: An alias of the clockHours Config Parameter. In 12 h the leading zero is blank and AM or PM is shown. Timestamps GTE records stay 24 h ISO 8601. DEF is 24.
 * param: hours | 12, 24 or DEF | 12 h or 24 h
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:HOUR 12 | 2:05:09 PM.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:HOURs
 * form: query
 * brief: Read whether the clocks show 12 h or 24 h time.
 * response: 12 or 24
 * group: Clock
 * example: APPL:DISP:CLOC:HOUR? | 24 | 24 h time.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:FONT
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:FONT DEFault|SSEGment|NIXie
 * brief: Set the font both clocks are drawn in.
 * details: An alias of the clockFont Config Parameter. DEFault is the Default font (Montserrat), which is also the Config Parameter's default value, so DEF selects it either way. SSEGment is Seven Segment and NIXie draws Nixie tubes.
 * param: font | DEFault, SSEGment or NIXie | Clock font
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:FONT NIX | Nixie tubes.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:FONT
 * form: query
 * brief: Read the clock font.
 * response: DEF, SSEG or NIX
 * group: Clock
 * example: APPL:DISP:CLOC:FONT? | DEF | The Default font.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:COLour
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:PRIMary:COLour <colour>|DEF
 * brief: Set the colour of the Primary clock in the Default and Seven Segment fonts.
 * details: An alias of the primaryClockColour Config Parameter. Nixie uses the Glow colour instead. When only one clock is shown because both give the same time, it takes the Primary colour. DEF is GTE Core's Channel Colour 1 (ChannelColour(1), the M0WUT orange), read from Core rather than copied, so it follows any change there.
 * param: colour | string "#RRGGBB" or DEF | Colour as hex RGB
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:COL "#FFFFFF" | The Primary clock is white.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:PRIMary:COLour
 * form: query
 * brief: Read the colour of the Primary clock.
 * response: String "#RRGGBB"
 * group: Clock
 * example: APPL:DISP:CLOC:PRIM:COL? | "#FFFFFF" | Set to white earlier.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:COLour
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SECondary:COLour <colour>|DEF
 * brief: Set the colour of the Secondary clock in the Default and Seven Segment fonts.
 * details: An alias of the secondaryClockColour Config Parameter. Nixie uses the Glow colour instead. When only one clock is shown because both give the same time, it takes the Primary colour. DEF is GTE Core's Channel Colour 2 (ChannelColour(2), light green), read from Core rather than copied, so it follows any change there.
 * param: colour | string "#RRGGBB" or DEF | Colour as hex RGB
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:COL "#39FF6A" | The Secondary clock is green.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SECondary:COLour
 * form: query
 * brief: Read the colour of the Secondary clock.
 * response: String "#RRGGBB"
 * group: Clock
 * example: APPL:DISP:CLOC:SEC:COL? | "#39FF6A" | Set to green earlier.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:NIXie:COLour
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:NIXie:COLour <colour>|DEF
 * brief: Set the glow colour of the Nixie font.
 * details: An alias of the nixieGlowColour Config Parameter, used for both clocks, the separator bulbs and AM/PM. DEF is "#FF7A1A".
 * param: colour | string "#RRGGBB" or DEF | Glow colour as hex RGB
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:NIX:COL "#FF9030" | A warmer orange glow.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:NIXie:COLour
 * form: query
 * brief: Read the glow colour of the Nixie font.
 * response: String "#RRGGBB"
 * group: Clock
 * example: APPL:DISP:CLOC:NIX:COL? | "#FF7A1A" | The default glow.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:NIXie:SCRoll
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:NIXie:SCRoll <minutes>|MIN|MAX|DEF
 * brief: Set how often the Nixie tubes run the slot-machine scroll.
 * details: An alias of the nixieScrollEvery Config Parameter. At the start of every minute whose minute of the hour (on the Primary clock) is a multiple of it, the tubes start scrolling through every digit right to left and stop on the real digit left to right, taking under 2 s. It restarts each hour: 7 runs at :00, :07 ... :56, then :00. 0 turns it off. DEF is 1.
 * param: minutes | integer 0 to 60, MIN, MAX or DEF | Interval in minutes; 0 is off
 * errors: -222, -224
 * group: Clock
 * example: APPL:DISP:CLOC:NIX:SCR 15 | Scroll at :00, :15, :30 and :45.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:NIXie:SCRoll
 * form: query
 * brief: Read how often the Nixie tubes scroll.
 * response: Integer minutes; 0 is off
 * group: Clock
 * example: APPL:DISP:CLOC:NIX:SCR? | 1 | Every minute.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SSEGment:UNLit
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SSEGment:UNLit <state>|ON|OFF|DEF
 * brief: Show or hide the unlit segments of the Seven Segment font.
 * details: An alias of the sevenSegmentUnlit Config Parameter. When on, unlit segments show faintly, as on a real display. DEF is ON.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON shows unlit segments
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SSEG:UNL OFF | Only lit segments are drawn.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SSEGment:UNLit
 * form: query
 * brief: Read whether unlit segments show.
 * response: 1 if shown, 0 if not
 * group: Clock
 * example: APPL:DISP:CLOC:SSEG:UNL? | 1 | Unlit segments show.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SSEGment:SLANt
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SSEGment:SLANt <state>|ON|OFF|DEF
 * brief: Slant the Seven Segment font or stand it upright.
 * details: An alias of the sevenSegmentSlanted Config Parameter. DEF is ON.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON slants the digits
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SSEG:SLAN OFF | Upright digits.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SSEGment:SLANt
 * form: query
 * brief: Read whether the Seven Segment font is slanted.
 * response: 1 if slanted, 0 if upright
 * group: Clock
 * example: APPL:DISP:CLOC:SSEG:SLAN? | 1 | Slanted.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SEParator:BLINk
 * form: set
 * syntax: APPLication:DISPlay:CLOCk:SEParator:BLINk <state>|ON|OFF|DEF
 * brief: Blink the clocks' separators once a second.
 * details: An alias of the blinkSeparators Config Parameter. When on, the separators show for the first half of each second, timed from PPS, and go dark (or unlit) for the second half. DEF is OFF.
 * param: state | boolean 0, 1, ON, OFF or DEF | 1 or ON blinks the separators
 * errors: -224
 * group: Clock
 * example: APPL:DISP:CLOC:SEP:BLIN ON | The separators blink.
 */

/** @scpi
 * command: APPLication:DISPlay:CLOCk:SEParator:BLINk
 * form: query
 * brief: Read whether the separators blink.
 * response: 1 if blinking, 0 if steady
 * group: Clock
 * example: APPL:DISP:CLOC:SEP:BLIN? | 0 | Steady separators.
 */
