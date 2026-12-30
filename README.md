# open-minion-demo

An ESP32 temperature alarm that [Open Minion](https://github.com/jacktang/open-minion) can work on.
Every push to `main` or `minion/**` checks formatting, runs host tests, compiles the sketch and
runs it on a simulated ESP32 ([Velxio](https://github.com/davidmonterocrespo24/velxio), AGPL-3.0,
run unmodified as a container). No board is needed. A simulated pass is not a hardware test.

Before it pushes, Minion runs the format and unit checks in Docker on its worker. Build that image
there once:

```bash
docker build -f .minion/verify.Dockerfile -t open-minion-demo-verify .minion
```

Demo issue to give Minion:

> **The alarm flickers near 30 °C.** Add hysteresis: turn the alarm on above 30 °C and off only
> below 28 °C.
