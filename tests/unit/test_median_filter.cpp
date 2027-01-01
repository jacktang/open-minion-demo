#include <cassert>

#include "alarm.h"

int main() {
  // Fewer than five readings: the median of the readings available.
  MedianFilter one;
  assert(one.add(250) == 250);

  // Two readings return the higher of the two, whatever the order.
  MedianFilter two;
  assert(two.add(100) == 100);
  assert(two.add(300) == 300);

  MedianFilter twoReversed;
  assert(twoReversed.add(300) == 300);
  assert(twoReversed.add(100) == 300);

  MedianFilter three;
  assert(three.add(100) == 100);
  assert(three.add(300) == 300);
  assert(three.add(200) == 200);

  // Four readings return the higher of the two middle values.
  MedianFilter four;
  assert(four.add(100) == 100);
  assert(four.add(200) == 200);
  assert(four.add(400) == 200);
  assert(four.add(300) == 300);

  MedianFilter five;
  assert(five.add(100) == 100);
  assert(five.add(500) == 500);
  assert(five.add(300) == 300);
  assert(five.add(200) == 300);
  assert(five.add(400) == 300);

  // Negative (cold) readings sort correctly.
  MedianFilter cold;
  assert(cold.add(-500) == -500);
  assert(cold.add(-100) == -100);
  assert(cold.add(-300) == -300);

  // A single spike in a full window does not move the median.
  MedianFilter spike;
  for (int i = 0; i < 5; ++i) {
    assert(spike.add(250) == 250);
  }
  assert(spike.add(330) == 250);
  assert(spike.add(330) == 250);
  assert(spike.add(330) == 330);

  // After the window wraps, the oldest reading is dropped first.
  MedianFilter rolling;
  assert(rolling.add(100) == 100);
  assert(rolling.add(200) == 200);
  assert(rolling.add(300) == 300);
  assert(rolling.add(400) == 300);
  assert(rolling.add(500) == 300);
  assert(rolling.add(600) == 400);
  assert(rolling.add(700) == 500);

  // A full cool window keeps reporting the cool median until hot readings outnumber it.
  MedianFilter warmUp;
  for (int i = 0; i < 5; ++i) {
    assert(warmUp.add(250) == 250);
  }
  assert(warmUp.add(330) == 250);
  assert(warmUp.add(330) == 250);
  assert(warmUp.add(330) == 330);

  return 0;
}
