#include <cassert>

#include "temperature.h"

int main() {
  assert(deciCFromMilliVolts(500) == 0);
  assert(deciCFromMilliVolts(750) == 250);
  assert(deciCFromMilliVolts(830) == 330);
  assert(deciCFromMilliVolts(499) == -1);
  assert(deciCFromMilliVolts(0) == -500);
  return 0;
}
