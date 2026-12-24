# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the host panel with the firmware profile format."""
import json
import sys
from pathlib import Path
from subprocess import check_output
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "virtual"))
from app import build

with TemporaryDirectory() as work:
    binary = Path(work) / "panel"
    build(binary)
    claim = ["menu", "press", "press"]
    profile = "apply 1 0 0 1 50 600 3 1 1 0 2"
    commands = [profile, *claim, "turn -1", "turn -4", "turn 20", "turn 1",
                "press", "turn 1", "left", "lever", "stop", "turn 1",
                profile, "turn 32768", "read"]
    output = check_output([binary], input="\n".join(commands) + "\n", text=True)
    states = [json.loads(line) for line in output.splitlines()]
    assert len(states) == len(commands)
    assert [s["demand"] for s in states[4:10]] == [50, 600, 0, 0, 0, -50]
    assert [s["active"] for s in states[10:13]] == [2, 6, 0]
    assert states[13]["status"] == 0 and states[13]["demand"] == 0
    assert states[14:16] == [None, None]
    assert states[-1]["record"] == states[0]["record"]
    print("Virtual panel passed")
