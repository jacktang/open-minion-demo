---
name: add-a-simulator-scenario
description: When the board's behaviour changes and the simulator should check it
---
# Adding a simulator scenario

1. Add one `tests/scenarios/<name>.yaml` for each behaviour. The format is in `AGENTS.md`.
2. Start with `- expect_serial: "^ready"`.
3. Temperature is set in millivolts on pin 34: 500 mV is 0 °C and each degree adds 10 mV, so
   30 °C is 800 mV.
4. After each `set_adc`, wait for a `temp_dC=` line in the new range before checking the LED on
   pin 2. Without the wait, the check can see the old reading.
5. Keep test temperatures at least 1 degree from a threshold, and match a range of readings.
6. When the LED should not change, use `expect_gpio_stays`, not `expect_gpio`.
7. Test the decision itself in `tests/unit/test_alarm.cpp` as well.
