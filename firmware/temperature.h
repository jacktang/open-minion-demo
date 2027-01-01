#pragma once

// TMP36: 500 mV at 0 C, 10 mV per degree, so (mV - 500) is tenths of a degree.
const int kTmp36ZeroMilliVolts = 500;

// Converts a TMP36 reading in millivolts to tenths of a degree Celsius.
inline int deciCFromMilliVolts(int milliVolts) { return milliVolts - kTmp36ZeroMilliVolts; }
