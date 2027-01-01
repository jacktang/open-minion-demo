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

// Filters raw readings and applies the alarm hysteresis to the filtered value.
class Alarm {
 public:
  // Adds a raw reading and returns the filtered (median) reading.
  int update(int rawDeciC) {
    int filtered = filter_.add(rawDeciC);
    on_ = nextAlarm(on_, filtered);
    return filtered;
  }

  bool on() const { return on_; }

 private:
  MedianFilter filter_;
  bool on_ = false;
};
