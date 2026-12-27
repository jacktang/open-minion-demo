"""Tests the scenario steps of run.py against a scripted board."""

import asyncio
import importlib.util
from pathlib import Path

import pytest

PATH = Path(__file__).with_name("run.py")
spec = importlib.util.spec_from_file_location("sim_run", PATH)
sim = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sim)


def serial(text):
    return {"type": "serial_output", "data": {"data": text, "uart": 0}}


def pin(state):
    return {"type": "gpio_change", "data": {"pin": 2, "state": state}}


def run(events, *steps):
    sent = []

    async def send(kind, data):
        sent.append((kind, data))

    async def receive():
        if events:
            return events.pop(0)
        await asyncio.sleep(3600)

    async def main():
        board = sim.Board(send, receive)
        for step in steps:
            await board.step(step)

    asyncio.run(main())
    return sent


def test_serial_lines_are_joined_from_chunks():
    run([serial("rea"), serial("dy\r\n")], {"expect_serial": "^ready$"})


def test_set_adc_maps_the_pin_and_skips_earlier_lines():
    events = [serial("old\nnew\n")]
    sent = run(
        events,
        {"expect_serial": "old"},
        {"set_adc": {"pin": 34, "millivolts": 750}},
    )
    assert sent == [("esp32_adc_set", {"channel": 6, "millivolts": 750})]


def test_gpio_that_drops_fails_the_stays_step():
    events = [pin(1), serial("a\n"), pin(0)]
    with pytest.raises(sim.Failed, match="did not stay 1"):
        run(
            events,
            {"expect_gpio": {"pin": 2, "state": 1}},
            {"expect_gpio_stays": {"pin": 2, "state": 1, "for_lines": 3}},
        )


def test_gpio_that_holds_passes():
    run(
        [pin(1), serial("a\nb\nc\n")],
        {"expect_gpio": {"pin": 2, "state": 1}},
        {"expect_gpio_stays": {"pin": 2, "state": 1, "for_lines": 3}},
    )


def test_missing_gpio_change_times_out():
    with pytest.raises(sim.Failed, match="did not become 1"):
        run([], {"expect_gpio": {"pin": 2, "state": 1, "within_s": 0.05}})


def test_crash_is_a_failure():
    with pytest.raises(sim.Failed, match="crashed"):
        run([{"type": "system", "data": {"event": "crash"}}], {"expect_serial": "x"})
