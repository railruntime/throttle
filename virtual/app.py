# SPDX-License-Identifier: GPL-3.0-only
"""Build the local firmware harness and serve its front panel on loopback."""
import argparse
import json
import os
from fleet import Fleet
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from subprocess import PIPE, Popen, run
from tempfile import TemporaryDirectory
from threading import Lock

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
CPP = Path(os.environ.get("RAILRUNTIME_PROTOCOL", ROOT.parent / "protocol")) / "reference/cpp"


def build(binary):
    run([os.environ.get("CXX", "c++"), "-std=c++17", "-Wall", "-Wextra",
         "-Werror", "-pedantic", "-I", CPP, "-I", ROOT / "main",
         CPP / "wire.cpp", CPP / "control.cpp", ROOT / "main/simulation.cpp",
         HERE / "handheld.cpp", "-o", binary], check=True)


class Panel(BaseHTTPRequestHandler):
    lock = Lock()

    def setup(self):
        super().setup()
        self.connection.settimeout(4)

    def log_message(self, *args):
        pass

    def send(self, mime, data):
        self.send_response(200)
        self.send_header("Content-Type", mime)
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Security-Policy", "default-src 'self'; frame-ancestors 'none'; base-uri 'none'")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        files = {"/": ("index.html", "text/html; charset=utf-8"),
                 "/rail.svg": ("rail.svg", "image/svg+xml"),
                 "/panel.css": ("panel.css", "text/css"),
                 "/panel.js": ("panel.js", "text/javascript")}
        if self.headers.get("Host") != self.server.host or self.path not in files:
            return self.send_error(404)
        file, mime = files[self.path]
        self.send(mime, (HERE / file).read_bytes())

    def do_POST(self):
        if (self.path != "/input" or self.headers.get("Host") != self.server.host
                or self.headers.get("Origin") != "http://" + self.server.host):
            return self.send_error(403)
        length = self.headers.get("Content-Length", "")
        if not length.isascii() or not length.isdigit() or len(length) > 3 or not 0 < int(length) <= 128:
            return self.send_error(400)
        data = self.rfile.read(int(length))
        if len(data) != int(length) or any(b < 32 or b > 126 for b in data):
            return self.send_error(400)
        with self.lock:
            sim = self.server.sim
            if self.server.fleet:
                reply = json.dumps(self.server.fleet.handle(sim, data.decode("ascii"))).encode()
            else:
                sim.stdin.write(data + b"\n")
                sim.stdin.flush()
                reply = sim.stdout.readline()
        if not reply:
            return self.send_error(503)
        self.send("application/json", reply)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fleet", type=Path, help="linked-handheld.json exported from Devices")
    args = parser.parse_args()
    try:
        fleet = Fleet(args.fleet) if args.fleet else None
    except (KeyError, TypeError, ValueError, OSError):
        parser.error("Expected a linked handheld file from Devices")
    with TemporaryDirectory() as work:
        binary = Path(work) / "panel"
        build(binary)
        with ThreadingHTTPServer(("127.0.0.1", 0), Panel) as server, Popen(
                [binary, "--linked"] if fleet else [binary], stdin=PIPE, stdout=PIPE) as sim:
            server.sim = sim
            server.fleet = fleet
            server.host = f"127.0.0.1:{server.server_port}"
            print("Virtual handheld at http://" + server.host, flush=True)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
            finally:
                sim.stdin.close()
