#pragma once

// The monitor is in exactly one of these states.
enum class Level { kNormal, kWarning, kAlarm };

// Temperatures are in tenths of a degree Celsius.
// Returns the level after this reading.
// Alarm: on above 30.0 C, off below 28.0 C, otherwise keep it.
// Warning: on above 27.0 C, off below 26.0 C, otherwise keep it.
inline Level nextLevel(Level level, int deciC) {
  if (deciC > 300) {
    return Level::kAlarm;
  }
  if (level == Level::kAlarm) {
    if (deciC < 280) {
      // The alarm clears; the warning stays on from 26.0 C upwards.
      return deciC >= 260 ? Level::kWarning : Level::kNormal;
    }
    return Level::kAlarm;
  }
  if (deciC < 260) {
    return Level::kNormal;
  }
  if (deciC > 270) {
    return Level::kWarning;
  }
  return level;
}

inline const char* levelName(Level level) {
  switch (level) {
    case Level::kNormal:
      return "normal";
    case Level::kWarning:
      return "warning";
    case Level::kAlarm:
      return "alarm";
  }
  return "normal";
}

// Median of the last five readings; with an even count, the higher middle value.
class MedianFilter {
 public:
  static const int kWindow = 5;

  int add(int deciC) {
    samples_[next_] = deciC;
    next_ = (next_ + 1) % kWindow;
    if (count_ < kWindow) {
      ++count_;
    }
    return median();
  }

 private:
  int median() const {
    int sorted[kWindow];
    for (int i = 0; i < count_; ++i) {
      sorted[i] = samples_[i];
    }
    for (int i = 1; i < count_; ++i) {
      int value = sorted[i];
      int j = i - 1;
      while (j >= 0 && sorted[j] > value) {
        sorted[j + 1] = sorted[j];
        --j;
      }
      sorted[j + 1] = value;
    }
    return sorted[count_ / 2];
  }

  int samples_[kWindow] = {};
  int next_ = 0;
  int count_ = 0;
};

// Filters raw readings and applies the level transitions to the filtered value.
class TemperatureMonitor {
 public:
  // Adds a raw reading and returns the filtered (median) reading.
  int update(int rawDeciC) {
    int filtered = filter_.add(rawDeciC);
    level_ = nextLevel(level_, filtered);
    return filtered;
  }

  Level level() const { return level_; }

 private:
  MedianFilter filter_;
  Level level_ = Level::kNormal;
};
