#pragma once

// Temperatures are in tenths of a degree Celsius.
// Returns whether the alarm should be on after this reading.
inline bool nextAlarm(bool on, int deciC) {
  (void)on;
  return deciC > 300;
}
