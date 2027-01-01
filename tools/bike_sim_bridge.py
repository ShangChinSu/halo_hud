"""Physics-based bicycle telemetry simulator for the ESP32 serial bridge."""

from __future__ import annotations

import argparse
import glob
import json
import math
import select
import signal
import sys
import time
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from threading import Lock, Thread
from typing import Optional

import serial

import telemetry_pb2


DEFAULT_BAUDRATE = 115200
DEFAULT_TIMEOUT = 1.0
DEFAULT_RATE_HZ = 10.0


def crc8(data: bytes) -> int:
    crc = 0
    for value in data:
        crc ^= value
        for _ in range(8):
            crc = ((crc << 1) ^ 0x07) & 0xFF if crc & 0x80 else (crc << 1) & 0xFF
    return crc


def cobs_encode(data: bytes) -> bytes:
    output = bytearray()
    code_index = 0
    output.append(0)
    code = 1
    for value in data:
        if value == 0:
            output[code_index] = code
            code_index = len(output)
            output.append(0)
            code = 1
        else:
            output.append(value)
            code += 1
            if code == 0xFF:
                output[code_index] = code
                code_index = len(output)
                output.append(0)
                code = 1
    output[code_index] = code
    return bytes(output)


def cobs_decode(encoded: bytes) -> bytes:
    output = bytearray()
    index = 0
    while index < len(encoded):
        code = encoded[index]
        if code == 0:
            raise ValueError("invalid COBS frame")
        index += 1
        for _ in range(1, code):
            if index >= len(encoded):
                raise ValueError("truncated COBS frame")
            value = encoded[index]
            if value == 0:
                raise ValueError("zero byte in COBS frame")
            output.append(value)
            index += 1
        if code != 0xFF and index < len(encoded):
            output.append(0)
    return bytes(output)


class ESP32SerialClient:
    def __init__(
        self,
        port: Optional[str] = None,
        baudrate: int = DEFAULT_BAUDRATE,
        timeout: float = DEFAULT_TIMEOUT,
    ) -> None:
        self.port = port
        self.baudrate = baudrate
        self.timeout = timeout
        self._serial: Optional[serial.Serial] = None

    @staticmethod
    def auto_detect_port() -> Optional[str]:
        candidates = sorted(
            glob.glob("/dev/cu.usbmodem*") + glob.glob("/dev/cu.usbserial*")
        )
        return candidates[0] if candidates else None

    @property
    def is_connected(self) -> bool:
        return self._serial is not None and self._serial.is_open

    def connect(self) -> "ESP32SerialClient":
        if self.is_connected:
            return self
        port = self.port or self.auto_detect_port()
        if not port:
            raise serial.SerialException(
                "No ESP32 serial port found (looked for /dev/cu.usbmodem* "
                "and /dev/cu.usbserial*)"
            )
        self._serial = serial.Serial(
            port=port,
            baudrate=self.baudrate,
            timeout=self.timeout,
        )
        self.port = port
        return self

    def disconnect(self) -> None:
        if self._serial is not None:
            if self._serial.is_open:
                self._serial.close()
            self._serial = None

    def __enter__(self) -> "ESP32SerialClient":
        return self.connect()

    def __exit__(self, exc_type, exc_value, traceback) -> None:
        self.disconnect()

    def send_frame(self, payload_bytes: bytes) -> None:
        if not self.is_connected:
            raise serial.SerialException("Serial port is not connected")
        assert self._serial is not None
        framed = cobs_encode(payload_bytes + bytes((crc8(payload_bytes),)))
        self._serial.write(framed + b"\0")

    def read_frame(self) -> Optional[bytes]:
        if not self.is_connected:
            raise serial.SerialException("Serial port is not connected")
        assert self._serial is not None
        encoded = self._serial.read_until(b"\0")
        if not encoded:
            return None
        encoded = encoded[:-1] if encoded.endswith(b"\0") else encoded
        decoded = cobs_decode(encoded)
        if len(decoded) < 2 or crc8(decoded[:-1]) != decoded[-1]:
            raise ValueError("CRC-8 or COBS frame validation failed")
        return decoded[:-1]

    def _send_envelope(self, envelope: telemetry_pb2.TelemetryEnvelope) -> None:
        envelope.timestamp_ms = int(time.monotonic() * 1000) & 0xFFFFFFFF
        self.send_frame(envelope.SerializeToString())

    def send_motion(self, speed_mps: float) -> None:
        envelope = telemetry_pb2.TelemetryEnvelope()
        envelope.motion.speed_mps = float(speed_mps)
        envelope.motion.alt_rel_m = 100.0
        self._send_envelope(envelope)

    def send_trip(
        self,
        avg_speed_mps: float,
        distance_m: float,
        elapsed_sec: int,
    ) -> None:
        envelope = telemetry_pb2.TelemetryEnvelope()
        envelope.trip.avg_speed_mps = float(avg_speed_mps)
        envelope.trip.distance_m = float(distance_m)
        envelope.trip.elapsed_sec = int(elapsed_sec)
        self._send_envelope(envelope)

    def send_bike_sensors(self, cadence_rpm: float) -> None:
        envelope = telemetry_pb2.TelemetryEnvelope()
        envelope.bike.cadence_rpm = float(cadence_rpm)
        envelope.bike.ble_connected = True
        self._send_envelope(envelope)


class BikePhysics:
    def __init__(self, wheel_circumference_m: float) -> None:
        self.wheel_circumference_m = wheel_circumference_m
        self.wheel_rev_count = 0.0
        self.elapsed_s = 0.0
        self.distance_m = 0.0
        self.speed_mps = 0.0
        self.max_speed_mps = 0.0
        self.avg_speed_mps = 0.0

    def reset(self) -> None:
        self.wheel_rev_count = 0.0
        self.elapsed_s = 0.0
        self.distance_m = 0.0
        self.speed_mps = 0.0
        self.max_speed_mps = 0.0
        self.avg_speed_mps = 0.0

    def step(self, dt_s: float, target_speed_mps: float) -> None:
        remaining = max(0.0, dt_s)
        while remaining > 0.0:
            step_s = min(0.1, remaining)
            speed_difference = target_speed_mps - self.speed_mps
            acceleration_mps2 = 1.2 if speed_difference >= 0.0 else -2.0
            speed_change = acceleration_mps2 * step_s
            if abs(speed_change) >= abs(speed_difference):
                self.speed_mps = target_speed_mps
            else:
                self.speed_mps += speed_change

            step_distance = self.speed_mps * step_s
            self.distance_m += step_distance
            self.elapsed_s += step_s
            self.wheel_rev_count += (
                step_distance / self.wheel_circumference_m
                if self.wheel_circumference_m > 0.0
                else 0.0
            )
            self.max_speed_mps = max(self.max_speed_mps, self.speed_mps)
            self.avg_speed_mps = (
                self.distance_m / self.elapsed_s
                if self.elapsed_s > 0.0
                else 0.0
            )
            remaining -= step_s

    def cadence_rpm(self) -> float:
        if self.speed_mps <= 0.0:
            return 0.0
        wheel_rpm = (
            self.speed_mps
            / self.wheel_circumference_m
            * 60.0
            if self.wheel_circumference_m > 0.0
            else 0.0
        )
        cadence = wheel_rpm / 1.75
        return max(0.0, min(130.0, cadence))


def format_elapsed(elapsed_s: float) -> str:
    total = int(elapsed_s)
    hours, remainder = divmod(total, 3600)
    minutes, seconds = divmod(remainder, 60)
    if hours:
        return f"{hours:d}:{minutes:02d}:{seconds:02d}"
    return f"{minutes:02d}:{seconds:02d}"


def get_keyboard() -> Optional[object]:
    if not sys.stdin.isatty():
        return None
    try:
        import termios
        import tty
    except ImportError:
        return None
    old_settings = termios.tcgetattr(sys.stdin)
    tty.setcbreak(sys.stdin.fileno())
    return old_settings


def restore_keyboard(old_settings: object) -> None:
    if old_settings is None:
        return
    try:
        import termios

        termios.tcsetattr(sys.stdin, termios.TCSADRAIN, old_settings)
    except (ImportError, termios.error):
        pass


DASHBOARD_HTML = """<!doctype html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Halo Bike Simulator</title>
  <style>
    :root { color-scheme: dark; font-family: system-ui, sans-serif; }
    body { margin: 0; background: #10151b; color: #edf4f7; }
    main { max-width: 980px; margin: 0 auto; padding: 24px; }
    h1 { margin: 0 0 20px; }
    .grid { display: grid; grid-template-columns: repeat(3, 1fr); gap: 12px; }
    .card { background: #1a222b; border: 1px solid #33404d; border-radius: 12px; padding: 16px; }
    .label { color: #9fb0be; font-size: 0.85rem; }
    .value { font-size: 2rem; font-weight: 700; margin-top: 6px; }
    .controls { display: flex; flex-wrap: wrap; gap: 10px; margin-top: 18px; }
    button { border: 0; border-radius: 8px; padding: 12px 16px; background: #2c7be5; color: white; cursor: pointer; font-weight: 700; }
    button.stop { background: #d9534f; }
    button.secondary { background: #465563; }
    #mode { color: #72d572; }
    @media (max-width: 700px) { .grid { grid-template-columns: 1fr 1fr; } }
  </style>
</head>
<body>
<main>
  <h1>Bike Telemetry Simulator</h1>
  <div class="grid">
    <div class="card"><div class="label">Mode</div><div class="value" id="mode">RIDE</div></div>
    <div class="card"><div class="label">Speed</div><div class="value"><span id="speed">0.0</span> km/h</div></div>
    <div class="card"><div class="label">Target</div><div class="value"><span id="target">20</span> km/h</div></div>
    <div class="card"><div class="label">Average</div><div class="value"><span id="average">0.0</span> km/h</div></div>
    <div class="card"><div class="label">Maximum</div><div class="value"><span id="maximum">0.0</span> km/h</div></div>
    <div class="card"><div class="label">Cadence</div><div class="value"><span id="cadence">0</span> rpm</div></div>
    <div class="card"><div class="label">Distance</div><div class="value"><span id="distance">0.000</span> km</div></div>
    <div class="card"><div class="label">Elapsed</div><div class="value" id="elapsed">00:00</div></div>
    <div class="card"><div class="label">Wheel Revolutions</div><div class="value" id="revolutions">0</div></div>
  </div>
  <div class="controls">
    <button onclick="action('speed_up')">+ 2 km/h</button>
    <button onclick="action('speed_down')">- 2 km/h</button>
    <button class="stop" onclick="action('stop')">Stop / Red Light</button>
    <button onclick="action('sprint')">Sprint</button>
    <button class="secondary" onclick="action('warp')">Toggle 20x</button>
    <button class="secondary" onclick="action('reset')">Reset Trip</button>
  </div>
</main>
<script>
async function action(name) {
  await fetch('/api/action', {
    method: 'POST',
    headers: {'Content-Type': 'application/json'},
    body: JSON.stringify({action: name})
  });
}

async function refresh() {
  const response = await fetch('/api/status');
  const state = await response.json();
  document.getElementById('mode').textContent = state.mode;
  document.getElementById('speed').textContent = state.speed_kmh.toFixed(1);
  document.getElementById('target').textContent = state.target_kmh.toFixed(0);
  document.getElementById('average').textContent = state.avg_kmh.toFixed(1);
  document.getElementById('maximum').textContent = state.max_kmh.toFixed(1);
  document.getElementById('cadence').textContent = state.cadence_rpm.toFixed(0);
  document.getElementById('distance').textContent = state.distance_km.toFixed(3);
  document.getElementById('elapsed').textContent = state.elapsed;
  document.getElementById('revolutions').textContent = state.wheel_rev_count.toFixed(1);
}
setInterval(refresh, 250);
refresh();
</script>
</body>
</html>
"""


def start_web_dashboard(
    port: int,
    physics: "BikePhysics",
    controls: dict,
    state_lock: Lock,
) -> ThreadingHTTPServer:
    dashboard = DASHBOARD_HTML

    class DashboardHandler(BaseHTTPRequestHandler):
        def do_GET(self) -> None:
            if self.path == "/api/status":
                with state_lock:
                    mode = "STOP" if controls["stopped"] else (
                        "SPRINT" if controls["sprint"] else "RIDE"
                    )
                    status = {
                        "mode": mode,
                        "speed_kmh": physics.speed_mps * 3.6,
                        "target_kmh": controls["target_kmh"],
                        "avg_kmh": physics.avg_speed_mps * 3.6,
                        "max_kmh": physics.max_speed_mps * 3.6,
                        "cadence_rpm": physics.cadence_rpm(),
                        "distance_km": physics.distance_m / 1000.0,
                        "elapsed": format_elapsed(physics.elapsed_s),
                        "wheel_rev_count": physics.wheel_rev_count,
                        "warp": controls["time_warp"],
                    }
                self._send_json(status)
                return
            if self.path == "/" or self.path.startswith("/index"):
                body = dashboard.encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
                return
            self.send_error(404)

        def do_POST(self) -> None:
            if self.path != "/api/action":
                self.send_error(404)
                return
            length = int(self.headers.get("Content-Length", "0"))
            try:
                request = json.loads(self.rfile.read(length) or b"{}")
                action = str(request.get("action", ""))
                with state_lock:
                    if action == "speed_up":
                        controls["stopped"] = False
                        controls["target_kmh"] = min(80.0, controls["target_kmh"] + 2.0)
                    elif action == "speed_down":
                        controls["stopped"] = False
                        controls["target_kmh"] = max(0.0, controls["target_kmh"] - 2.0)
                    elif action == "stop":
                        controls["stopped"] = not controls["stopped"]
                    elif action == "sprint":
                        controls["sprint"] = True
                    elif action == "warp":
                        controls["time_warp"] = 20 if controls["time_warp"] == 1 else 1
                    elif action == "reset":
                        controls["reset"] = True
                    else:
                        self.send_error(400)
                        return
                self._send_json({"ok": True})
            except (json.JSONDecodeError, ValueError):
                self.send_error(400)

        def _send_json(self, payload: dict) -> None:
            body = json.dumps(payload).encode("utf-8")
            self.send_response(200)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, format: str, *args: object) -> None:
            return

    server = ThreadingHTTPServer(("127.0.0.1", port), DashboardHandler)
    return server


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Physics-based bicycle telemetry simulator."
    )
    parser.add_argument("--port", default=None, help="Serial port (auto-detect if omitted)")
    parser.add_argument("--baud", "--baudrate", dest="baud", type=int, default=DEFAULT_BAUDRATE)
    parser.add_argument("--rate", type=float, default=DEFAULT_RATE_HZ, help="Telemetry rate in Hz")
    parser.add_argument("--wheel-mm", type=float, default=2105.0, help="Wheel circumference in mm")
    parser.add_argument("--timeout", type=float, default=DEFAULT_TIMEOUT, help="Serial read timeout")
    parser.add_argument("--web", action="store_true", help="Serve a browser-based control dashboard")
    parser.add_argument("--web-port", type=int, default=8080, help="Browser dashboard port")
    args = parser.parse_args()

    if args.rate <= 0.0:
        parser.error("--rate must be greater than zero")
    if args.wheel_mm <= 0.0:
        parser.error("--wheel-mm must be greater than zero")
    if args.web_port < 1 or args.web_port > 65535:
        parser.error("--web-port must be between 1 and 65535")

    stop = False

    def request_stop(_signum, _frame) -> None:
        nonlocal stop
        stop = True

    signal.signal(signal.SIGINT, request_stop)
    signal.signal(signal.SIGTERM, request_stop)

    physics = BikePhysics(args.wheel_mm / 1000.0)
    target_kmh = 20.0
    stopped = False
    time_warp = 1
    sprint_end_s = -1.0
    stopped_target_kmh = target_kmh
    state_lock = Lock()
    controls = {
        "target_kmh": target_kmh,
        "stopped": stopped,
        "time_warp": time_warp,
        "sprint": False,
        "reset": False,
    }

    keyboard_settings = get_keyboard()
    web_server: Optional[ThreadingHTTPServer] = None
    web_thread: Optional[Thread] = None
    if args.web:
        try:
            web_server = start_web_dashboard(
                args.web_port,
                physics,
                controls,
                state_lock,
            )
            web_thread = Thread(target=web_server.serve_forever, daemon=True)
            web_thread.start()
            url = f"http://127.0.0.1:{args.web_port}/"
            print(f"Web dashboard: {url}")
            webbrowser.open(url)
        except OSError as exc:
            print(f"\nWeb dashboard error: {exc}")
            web_server = None

    try:
        with ESP32SerialClient(args.port, args.baud, args.timeout) as client:
            print(f"Connected to {client.port} at {client.baudrate} baud")
            print(
                "Keys: +/- target speed | s stop/red light | b sprint | "
                "f 20x warp | r reset | q quit"
            )
            interval_s = 1.0 / args.rate
            next_tick = time.monotonic()
            last_status = 0.0

            while not stop:
                now = time.monotonic()
                real_dt = max(0.0, now - next_tick)
                if real_dt < interval_s:
                    time.sleep(interval_s - real_dt)
                    continue

                next_tick = now

                with state_lock:
                    target_kmh = controls["target_kmh"]
                    stopped = controls["stopped"]
                    time_warp = controls["time_warp"]
                    if controls["reset"]:
                        physics.reset()
                        sprint_end_s = -1.0
                        controls["sprint"] = False
                        controls["reset"] = False
                    if controls["sprint"]:
                        if sprint_end_s < 0.0:
                            sprint_end_s = physics.elapsed_s + 5.0
                        controls["sprint"] = True

                sim_dt = interval_s * time_warp

                if keyboard_settings is not None and select.select(
                    [sys.stdin], [], [], 0
                )[0]:
                    key = sys.stdin.read(1).lower()
                    if key == "q":
                        stop = True
                        continue
                    if key == "+":
                        if stopped:
                            stopped = False
                        target_kmh = min(80.0, target_kmh + 2.0)
                        stopped_target_kmh = target_kmh
                        controls["stopped"] = stopped
                        controls["target_kmh"] = target_kmh
                        print(f"\nTarget speed: {target_kmh:.0f} km/h")
                    elif key == "-":
                        if stopped:
                            stopped = False
                        target_kmh = max(0.0, target_kmh - 2.0)
                        stopped_target_kmh = target_kmh
                        controls["stopped"] = stopped
                        controls["target_kmh"] = target_kmh
                        print(f"\nTarget speed: {target_kmh:.0f} km/h")
                    elif key == "s":
                        stopped = not stopped
                        if stopped:
                            stopped_target_kmh = target_kmh
                            print("\nSTOP / RED LIGHT: speed target is 0 km/h")
                        else:
                            target_kmh = stopped_target_kmh
                            print(f"\nRIDE: target speed restored to {target_kmh:.0f} km/h")
                        controls["stopped"] = stopped
                        controls["target_kmh"] = target_kmh
                    elif key == "b":
                        sprint_end_s = physics.elapsed_s + 5.0
                        controls["sprint"] = True
                        print("\nSPRINT: 40 km/h for 5 simulated seconds")
                    elif key == "f":
                        time_warp = 20 if time_warp == 1 else 1
                        controls["time_warp"] = time_warp
                        print(f"\nTIME WARP: {time_warp}x")
                    elif key == "r":
                        physics.reset()
                        sprint_end_s = -1.0
                        controls["sprint"] = False
                        controls["reset"] = False
                        print("\nTRIP RESET")

                if physics.elapsed_s >= sprint_end_s and sprint_end_s >= 0.0:
                    sprint_end_s = -1.0
                    controls["sprint"] = False

                if sprint_end_s >= 0.0:
                    desired_kmh = 40.0
                elif stopped:
                    desired_kmh = 0.0
                else:
                    desired_kmh = target_kmh

                physics.step(sim_dt, desired_kmh / 3.6)

                client.send_motion(physics.speed_mps)
                client.send_trip(
                    physics.avg_speed_mps,
                    physics.distance_m,
                    int(physics.elapsed_s),
                )
                client.send_bike_sensors(physics.cadence_rpm())

                status_elapsed = time.monotonic() - last_status
                if status_elapsed >= 0.25:
                    mode = "STOP" if stopped else ("SPRINT" if sprint_end_s >= 0.0 else "RIDE")
                    speed_kmh = physics.speed_mps * 3.6
                    avg_kmh = physics.avg_speed_mps * 3.6
                    max_kmh = physics.max_speed_mps * 3.6
                    distance_km = physics.distance_m / 1000.0
                    sys.stdout.write(
                        f"\r{mode} | {time_warp}x | "
                        f"Speed {speed_kmh:5.1f} km/h | "
                        f"Avg {avg_kmh:5.1f} | Max {max_kmh:5.1f} km/h | "
                        f"Dist {distance_km:6.3f} km | "
                        f"Elapsed {format_elapsed(physics.elapsed_s)} | "
                        f"[+/- s b f r q]"
                    )
                    sys.stdout.flush()
                    last_status = time.monotonic()
    except (serial.SerialException, ValueError) as exc:
        print(f"\nSerial bridge error: {exc}")
        return
    finally:
        if web_server is not None:
            web_server.shutdown()
            web_server.server_close()
        restore_keyboard(keyboard_settings)
        print()


if __name__ == "__main__":
    main()
