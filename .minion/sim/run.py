"""Builds the sketch with Velxio and runs scenarios on its simulated ESP32.

python .minion/sim/run.py build    compile firmware/ into build/firmware.b64
python .minion/sim/run.py sim      run every scenario against that build
"""

import asyncio
import json
import re
import sys
import time
import urllib.request
import uuid
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
BASE = "http://127.0.0.1:3080"
FIRMWARE = ROOT / "build" / "firmware.b64"
SCENARIO_DIRS = (ROOT / ".minion" / "sim" / "scenarios", ROOT / "tests" / "scenarios")
# GPIO number to the simulator's ADC channel (ADC1 of the classic ESP32).
ADC1 = {36: 0, 37: 1, 38: 2, 39: 3, 32: 4, 33: 5, 34: 6, 35: 7}


class Failed(Exception):
    pass


def http(path: str, body: dict | None = None) -> dict:
    data = None if body is None else json.dumps(body).encode()
    request = urllib.request.Request(
        BASE + path, data=data, headers={"Content-Type": "application/json"}
    )
    with urllib.request.urlopen(request, timeout=60) as response:
        return json.load(response)


def build(timeout_s: float = 900) -> None:
    files = [
        {"name": p.name, "content": p.read_text()}
        for p in sorted((ROOT / "firmware").iterdir())
        if p.suffix in (".ino", ".h", ".cpp", ".c")
    ]
    started = time.monotonic()
    job = http("/api/compile/start", {"files": files, "board_fqbn": "esp32:esp32:esp32"})
    while True:
        status = http(f"/api/compile/status/{job['job_id']}")
        if status["state"] in ("done", "error"):
            break
        if time.monotonic() - started > timeout_s:
            raise Failed(f"compile did not finish in {timeout_s:.0f} s")
        time.sleep(2)
    result = status.get("result") or {}
    if not result.get("success") or not result.get("binary_content"):
        log = "\n".join(
            str(part)
            for part in (result.get("stderr"), result.get("error"), status.get("error"))
            if part
        )
        raise Failed("compile failed:\n" + (log or status.get("stdout", ""))[-8000:])
    FIRMWARE.parent.mkdir(exist_ok=True)
    FIRMWARE.write_text(result["binary_content"])
    print(f"compiled in {time.monotonic() - started:.0f} s")


class Board:
    """What the simulated board has said so far, and the steps that wait on it."""

    def __init__(self, send, receive):
        self.send = send
        self.receive = receive
        self.lines: list[str] = []
        self.pins: dict[int, int] = {}
        self.changes: list[str] = []
        self.partial = ""
        self.cursor = 0

    def history(self, scenario: dict) -> list[str]:
        """Changes of the pins the scenario looks at; boot toggles many others."""
        pins = {a["pin"] for s in scenario["steps"] for k, a in s.items() if "gpio" in k}
        return [c for c in self.changes if int(c[4 : c.index("=")]) in pins][-20:]

    async def pump(self, deadline: float) -> bool:
        """Handles one event. False when the deadline passed first."""
        left = deadline - time.monotonic()
        if left <= 0:
            return False
        try:
            event = await asyncio.wait_for(self.receive(), left)
        except TimeoutError:
            return False
        kind, data = event.get("type"), event.get("data") or {}
        if kind == "serial_output" and data.get("uart", 0) == 0:
            *done, self.partial = (self.partial + data.get("data", "")).split("\n")
            self.lines += [line.rstrip("\r") for line in done]
        elif kind == "gpio_change":
            self.pins[int(data["pin"])] = int(data["state"])
            self.changes.append(f"gpio{data['pin']}={data['state']} after line {len(self.lines)}")
        elif kind == "error":
            raise Failed(f"simulator error: {data.get('message', data)}")
        elif kind == "system" and data.get("event") == "crash":
            raise Failed("the firmware crashed")
        return True

    async def step(self, step: dict) -> None:
        ((kind, arg),) = step.items()
        if kind == "set_adc":
            await self.send(
                "esp32_adc_set",
                {"channel": ADC1[arg["pin"]], "millivolts": arg["millivolts"]},
            )
            self.cursor = len(self.lines)
        elif kind == "expect_serial":
            await self.expect_serial(arg, 60)
        elif kind == "expect_gpio":
            deadline = time.monotonic() + arg.get("within_s", 20)
            while self.pins.get(arg["pin"], 0) != arg["state"]:
                if not await self.pump(deadline):
                    raise Failed(f"gpio{arg['pin']} did not become {arg['state']}")
        elif kind == "expect_gpio_stays":
            await self.expect_stays(arg["pin"], arg["state"], arg.get("for_lines", 6))
        else:
            raise Failed(f"unknown step: {kind}")

    async def expect_serial(self, pattern: str, within_s: float) -> None:
        deadline = time.monotonic() + within_s
        while True:
            while self.cursor < len(self.lines):
                self.cursor += 1
                if re.search(pattern, self.lines[self.cursor - 1]):
                    return
            if not await self.pump(deadline):
                raise Failed(f"no serial line matched {pattern!r}")

    async def expect_stays(self, pin: int, state: int, for_lines: int) -> None:
        # Counted in serial lines, so a slow simulator cannot make this pass early.
        target = len(self.lines) + for_lines
        deadline = time.monotonic() + 60
        while True:
            if self.pins.get(pin, 0) != state:
                raise Failed(f"gpio{pin} did not stay {state}")
            if len(self.lines) >= target:
                return
            if not await self.pump(deadline):
                raise Failed(f"the board stopped printing while watching gpio{pin}")


async def run_scenario(path: Path, firmware: str) -> None:
    from websockets.asyncio.client import connect

    scenario = yaml.safe_load(path.read_text())
    url = f"{BASE.replace('http', 'ws')}/api/simulation/ws/{uuid.uuid4().hex}"
    async with connect(url, max_size=None) as socket:

        async def send(kind: str, data: dict) -> None:
            await socket.send(json.dumps({"type": kind, "data": data}))

        async def receive() -> dict:
            return json.loads(await socket.recv())

        board = Board(send, receive)
        await send("start_esp32", {"board": "esp32", "firmware_b64": firmware, "sensors": []})
        try:
            for number, step in enumerate(scenario["steps"], 1):
                try:
                    await board.step(step)
                except Failed as failure:
                    raise Failed(
                        f"{path.relative_to(ROOT)} step {number} {step}: {failure}\n"
                        f"pin changes: {board.history(scenario)}\nlast serial lines:\n"
                        + "\n".join(board.lines[-20:])
                    ) from None
        finally:
            await send("stop_esp32", {})


def sim() -> None:
    firmware = FIRMWARE.read_text()
    failures = []
    paths = [p for d in SCENARIO_DIRS for p in sorted(d.glob("*.yaml"))]
    if not paths:
        raise Failed("no scenarios found")
    for path in paths:
        started = time.monotonic()
        try:
            asyncio.run(run_scenario(path, firmware))
            print(f"PASS {path.relative_to(ROOT)} ({time.monotonic() - started:.0f} s)")
        except Failed as failure:
            failures.append(str(failure))
            print(f"FAIL {path.relative_to(ROOT)}")
    if failures:
        raise Failed("\n\n".join(failures))


if __name__ == "__main__":
    try:
        {"build": build, "sim": sim}[sys.argv[1]]()
    except Failed as failure:
        sys.exit(str(failure))
