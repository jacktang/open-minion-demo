#include <cassert>

#include "alarm.h"

int main() {
  assert(!nextAlarm(false, 250));
  assert(nextAlarm(false, 330));
  return 0;
}
