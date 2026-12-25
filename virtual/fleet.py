# SPDX-License-Identifier: GPL-3.0-only
"""One local input panel, up to four already running desktop simulators."""
from http.client import HTTPConnection, HTTPException
import json
import re
import time


def exchange(port, payload=None):
    # Never use a host or URL from a downloaded file, browser or environment.
    conn = HTTPConnection("127.0.0.1", port, timeout=.45)
    try:
        if payload is None:
            conn.request("GET", "/state")
        else:
            conn.request("POST", "/command", json.dumps(payload), {
                "Origin": f"http://127.0.0.1:{port}", "Content-Type": "application/json"})
        response = conn.getresponse()
        if response.status != 200:
            raise ValueError("Bench rejected input")
        return json.loads(response.read(262144))
    finally:
        conn.close()


def locked(c):
    return (c["owner"] == "handheld" or c["offered"] == "handheld" or
            c.get("requesterLabel") == "Handheld" or c["state"] == "uncertain")


def translate(sim, cmd, state):
    c = state["control"]
    accepted = c["owner"] == "handheld" and c["state"] == "accepted"
    sample = state.get("sample") or {}
    fresh = accepted and sample.get("session") not in (None, "0") and sample.get("demand") == c["demand"]
    slots = [(-1 if not s["enabled"] else s.get("pulseMs", 1000) if s["pulse"] else 0)
             for s in state["profile"]]
    args = [int(accepted), c["demand"] if accepted else 0, sample["motion"] if fresh else 0,
            sample.get("functions", -1) if fresh else -1, *slots, cmd]
    sim.stdin.write((" ".join(map(str, args)) + "\n").encode("ascii"))
    sim.stdin.flush()
    return json.loads(sim.stdout.readline())


class Fleet:
    def __init__(self, path):
        with path.open("rb") as src:
            raw = src.read(8193)
            if len(raw) > 8192:
                raise ValueError
            data = json.loads(raw)
        self.units = data["locomotives"]
        if data["format"] != "railruntime.linked-handheld.v1" or not 1 <= len(self.units) <= 4:
            raise ValueError
        for u in self.units:
            if (type(u["port"]) is not int or not 1024 <= u["port"] <= 65535 or
                    not isinstance(u["name"], str) or not 1 <= len(u["name"]) <= 60 or
                    not re.fullmatch("D[0-9a-f]{11}", u["decoderId"]) or
                    not re.fullmatch("[0-9a-f]{32}", u["instance"]) or
                    not re.fullmatch("[0-9a-f]{64}", u["profileId"])):
                raise ValueError
        for field in ("port", "decoderId", "instance"):
            if len({u[field] for u in self.units}) != len(self.units):
                raise ValueError
        self.slot = 0
        self.generation = 1
        self.owner = None

    def snapshot(self, index=None):
        u = self.units[self.slot if index is None else index]
        state = exchange(u["port"])
        c = state["control"]
        if (not state["simulated"] or state["panelInstance"] != u["instance"] or
                c["decoderId"] != u["decoderId"] or c["profileId"] != u["profileId"]):
            raise ValueError
        return state

    def send(self, action, revision):
        u = self.units[self.slot]
        exchange(u["port"], dict(target="virtual", instance=u["instance"],
                                 profileId=u["profileId"], revision=revision, command=action))

    def handle(self, sim, line):
        try:
            return self.input(sim, line)
        except (OSError, HTTPException, ValueError, KeyError, IndexError, TypeError):
            self.owner = None
            return {"error": "Check the simulator and fleet file. Open the bench to confirm a stop. Download again after a restart or profile change."}

    def input(self, sim, line):
        cmd = "read"
        notice = ""
        if line != "read":
            token, cmd = line.split(" ", 1)
            generation, revision = map(int, token.split(":"))
            if not re.fullmatch(r"stop|press|menu|reverse|left|right|lever|turn -?[0-9]{1,5}|"
                                r"offer|claim|request|approve|cancel|decline|handoff|keep|"
                                r"select [0-3]|apply [-0-9 ]+", cmd):
                raise ValueError
            if generation != self.generation:
                cmd, notice = "read", "Selection changed. Check the locomotive."
            if cmd == "stop":
                # Independent of feedback freshness, ownership and profile.
                self.send("stop", revision)
                self.owner = None
                cmd = "read"
        state = self.snapshot()
        c = state["control"]
        if cmd != "read" and revision != c["revision"]:
            cmd, notice = "read", "Control changed. Check the display."
        if cmd.startswith(("select ", "apply ")):
            if locked(c):
                cmd, notice = "read", "Release control and resolve any pending transfer first."
            elif cmd.startswith("select "):
                index = int(cmd[7:])
                if not 0 <= index < len(self.units):
                    raise ValueError
                state = self.snapshot(index)
                self.slot = index
                c = state["control"]
                self.generation += 1
                cmd = "read"
                self.owner = None
        if self.owner != c["owner"]:
            translate(sim, "reset", state)
            self.owner = c["owner"]
        if cmd == "press" and c["owner"] == "handheld" and c["state"] == "uncertain":
            self.send("stop", c["revision"])
            cmd = "read"
        mapped = translate(sim, cmd, state)
        if mapped is None:
            return None
        action = mapped["command"] if cmd != "read" else ""
        if cmd in ("offer", "claim", "request", "approve", "decline", "cancel", "handoff", "keep"):
            action = cmd
        if action == "claim" and c["offered"] != "handheld":
            notice, action = "Get an offer first, then take control.", ""
        if action in ("approve", "handoff") and (
                c["demand"] or state["decoder"].get("speed") != 0 or
                (state.get("sample") or {}).get("motion") != 1):
            notice, action = "Wait for confirmed standstill.", ""
        if action and not c.get("handheldRevoked"):
            self.send(action, c["revision"])
            # Observe acceptance. Never resend a motion or transfer command.
            for _ in range(8):
                time.sleep(.015)
                state = self.snapshot()
                if state["control"]["revision"] != c["revision"]:
                    break
            else:
                notice = "No confirmation. Check the bench before continuing."
            c = state["control"]
            if self.owner != c["owner"]:
                translate(sim, "reset", state)
                self.owner = c["owner"]
            mapped = translate(sim, "read", state)
        sample = state.get("sample") or {}
        return dict(mapped, token=f'{self.generation}:{c["revision"]}', slot=self.slot,
                    names=[u["name"] for u in self.units], control=c, locked=locked(c),
                    status=2 if c["owner"] == "handheld" and c["state"] == "accepted" else 0,
                    demand=c["demand"], active=sample.get("functions", 0), profile=state["profile"],
                    motion=sample.get("motion"), speed=state["decoder"].get("speed"),
                    trip=state["decoder"]["trip"], notice=notice)
