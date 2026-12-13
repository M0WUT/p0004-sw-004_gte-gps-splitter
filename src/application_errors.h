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

// GNSS Receiver health Warnings. Each matches a status lamp on the receiver
// details page and is raised when that lamp gets worse (green to amber, amber
// to red, or green to red) and stays worse for 10 s. Supplementary text gives
// the old and new state, such as "3D -> 2D". The Application clears it when the
// lamp is green again. 1907-1909 are held back until their lamp has been green
// once since power-up, so acquiring after boot raises nothing.

// Raised when no UBX message has arrived for 3 s, or when the GNSS Receiver
// answers the start-up probe at neither 115200 nor 9600 baud.
GTE_ERROR_CODE(kReceiverLost, 1904, kWarning, "GNSS Receiver lost");

// Raised when MON-RF reports the antenna short or open circuit.
GTE_ERROR_CODE(kAntennaFault, 1905, kWarning, "GNSS antenna fault");

// Raised when MON-RF's jamming state rises to warning or critical.
GTE_ERROR_CODE(kJamming, 1906, kWarning, "GNSS jamming detected");

// Raised when the fix drops from 3D to 2D or time-only, or is lost.
GTE_ERROR_CODE(kFixDegraded, 1907, kWarning, "GNSS fix degraded");

// Raised when the time is no longer fully resolved, or its accuracy is worse
// than 1 us.
GTE_ERROR_CODE(kTimeDegraded, 1908, kWarning, "GNSS time degraded");

// Raised when TIM-TP says the next PPS edge is not locked to GNSS.
GTE_ERROR_CODE(kPpsNotLocked, 1909, kWarning, "PPS not locked to GNSS");
