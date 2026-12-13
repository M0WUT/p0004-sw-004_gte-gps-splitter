// Error Codes of the GTE GPS Splitter's Application Service
// (gte::ServiceId::kApplicationGnssSplitter = 18, so codes are 1901-1999).
// The SCPI manual generator (p0004-sw-003) reads these lines for the manual's
// error table; GTE Core defines the macro.
#pragma once

// Raised when SCPI reads a channel's frequency before its Gate is full; the
// query returns 9.91E37. Supplementary text names the channel. Never cleared
// by the Application: the user acknowledges it.
GTE_ERROR_CODE(kReadBeforeFullGate, 1901, kWarning,
               "Frequency read before the Gate was full");

// Raised when SCPI reads a frequency while there is no valid PPS (none within
// about 1.1 s, or the GNSS Receiver has no valid time); the query returns
// 9.91E37. Supplementary text says which.
GTE_ERROR_CODE(kReadWithoutPps, 1902, kWarning,
               "Frequency read without valid PPS");

// Raised each time a channel goes above the 40 MHz specified maximum, and
// cleared by the Application when it comes back in range. Supplementary text
// names the channel.
GTE_ERROR_CODE(kOverRange, 1903, kWarning, "Frequency Counter input over range");
