#pragma once

// Temperatures are in tenths of a degree Celsius.
// Returns whether the alarm should be on after this reading.
// Hysteresis: on above 30.0 C, off below 28.0 C, otherwise keep the current state.
inline bool nextAlarm(bool on, int deciC) {
  if (deciC > 300) {
    return true;
  }
  if (deciC < 280) {
    return false;
  }
  return on;
}
