# ESP32 temperature alarm

- `firmware/firmware.ino` does the I/O. Decision logic goes in `firmware/alarm.h`, with no
  Arduino dependencies, so the host tests in `tests/unit/` can check it.
- Code is formatted with clang-format, Google style, 100 columns.
- The board runs in a simulator in CI. When behaviour changes, add a scenario under
  `tests/scenarios/`. Files under `.minion/` and `.github/` cannot be changed.

## Scenario format

```yaml
name: short description
steps:
  - expect_serial: "^ready"                      # regular expression, waits for a new line
  - set_adc: {pin: 34, millivolts: 750}          # TMP36: 500 mV + 10 mV per degree C
  - expect_serial: "^temp_dC=2[345]\\d "         # wait until the board has read the new value
  - expect_gpio: {pin: 2, state: 0}              # the alarm LED
  - expect_gpio_stays: {pin: 2, state: 0, for_lines: 6}
```

The simulated ADC is not exact, so match a range of readings and keep test temperatures at
least 1 degree away from a threshold. Print `ready` once at start-up and
`temp_dC=<tenths> alarm=<0|1>` for every reading; the scenarios rely on both.
