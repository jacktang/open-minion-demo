#include <cassert>

#include "alarm.h"

int main() {
  assert(!nextAlarm(false, 250));
  assert(nextAlarm(false, 330));

  // Above 30.0 C the alarm turns on, below 28.0 C it turns off.
  assert(nextAlarm(false, 301));
  assert(nextAlarm(true, 301));
  assert(!nextAlarm(false, 279));
  assert(!nextAlarm(true, 279));

  // Inside the 28.0-30.0 C band the current state is kept, thresholds included.
  for (int deciC = 280; deciC <= 300; ++deciC) {
    assert(!nextAlarm(false, deciC));
    assert(nextAlarm(true, deciC));
  }

  // A reading hovering around 30 C must not turn a running alarm off.
  const int wobble[] = {299, 290, 301, 295, 300, 285};
  bool on = nextAlarm(false, 330);
  assert(on);
  for (int deciC : wobble) {
    on = nextAlarm(on, deciC);
    assert(on);
  }

  // Only a reading below 28.0 C turns it off, and the band then keeps it off.
  on = nextAlarm(on, 275);
  assert(!on);
  assert(!nextAlarm(on, 299));
  assert(!nextAlarm(on, 280));

  // The alarm follows the filtered median, not a single reading.
  Alarm alarm;
  for (int i = 0; i < 5; ++i) {
    assert(alarm.update(250) == 250);
  }
  assert(!alarm.on());
  assert(alarm.update(330) == 250);
  assert(!alarm.on());
  assert(alarm.update(330) == 250);
  assert(!alarm.on());
  // Three hot readings out of five move the median above 30.0 C.
  assert(alarm.update(330) == 330);
  assert(alarm.on());

  // The 28.0-30.0 C band keeps a running alarm on the filtered value.
  assert(alarm.update(290) == 330);
  assert(alarm.on());
  assert(alarm.update(290) == 330);
  assert(alarm.on());
  assert(alarm.update(290) == 290);
  assert(alarm.on());

  // The alarm turns off only once the filtered median falls below 28.0 C.
  assert(alarm.update(279) == 290);
  assert(alarm.on());
  assert(alarm.update(279) == 290);
  assert(alarm.on());
  assert(alarm.update(279) == 279);
  assert(!alarm.on());

  return 0;
}
