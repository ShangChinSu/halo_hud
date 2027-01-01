"""UI demo serial bridge for smooth, fake telemetry over the Protobuf/COBS HIL protocol.

This tool is for UI testing and demonstrations. Functional bike simulation will
be provided separately by tools/bike_sim_bridge.py when that tool is added.
"""

from __future__ import annotations

import argparse
import glob
import math
import signal
import time
from typing import Optional

import serial

import telemetry_pb2


DEFAULT_BAUDRATE = 115200
DEFAULT_TIMEOUT = 1.0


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
    """Raw-byte serial transport. Subclasses should own source/sink semantics."""

    def __init__(self, port: Optional[str] = None, baudrate: int = DEFAULT_BAUDRATE, timeout: float = DEFAULT_TIMEOUT,) -> None:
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
            raise serial.SerialException("No ESP32 serial port found (looked for /dev/cu.usbmodem* " "and /dev/cu.usbserial*)")
        self._serial = serial.Serial(port=port, baudrate=self.baudrate, timeout=self.timeout)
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
        framed = cobs_encode(payload_bytes + bytes((crc8(payload_bytes),)))
        assert self._serial is not None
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

    @staticmethod
    def _finite(name: str, value: float) -> float:
        number = float(value)
        if not math.isfinite(number):
            raise ValueError(f"{name} must be finite")
        return number

    def _send_envelope(self, envelope: telemetry_pb2.TelemetryEnvelope) -> None:
        envelope.timestamp_ms = int(time.monotonic() * 1000) & 0xFFFFFFFF
        self.send_frame(envelope.SerializeToString())

    def send_bike_telemetry(self, speed_kmh: float, avg_speed_kmh: float, distance_km: float, ride_time_sec: int, cadence_rpm: float = 0.0, ble_connected: bool = False, altitude_m: float = 100.0,) -> None:
        motion = telemetry_pb2.TelemetryEnvelope()
        motion.motion.speed_mps = self._finite("speed_kmh", speed_kmh) / 3.6
        motion.motion.alt_rel_m = self._finite("altitude_m", altitude_m)
        self._send_envelope(motion)

        trip = telemetry_pb2.TelemetryEnvelope()
        trip.trip.avg_speed_mps = self._finite("avg_speed_kmh", avg_speed_kmh) / 3.6
        trip.trip.distance_m = self._finite("distance_km", distance_km) * 1000.0
        trip.trip.elapsed_sec = int(ride_time_sec)
        self._send_envelope(trip)

        bike = telemetry_pb2.TelemetryEnvelope()
        bike.bike.cadence_rpm = self._finite("cadence_rpm", cadence_rpm)
        bike.bike.ble_connected = bool(ble_connected)
        self._send_envelope(bike)

    def send_imu(self, ax: float, ay: float, az: float, gx: float, gy: float, gz: float,) -> None:
        envelope = telemetry_pb2.TelemetryEnvelope()
        imu = envelope.imu
        imu.ax_mps2 = self._finite("ax", ax)
        imu.ay_mps2 = self._finite("ay", ay)
        imu.az_mps2 = self._finite("az", az)
        imu.gx_rps = self._finite("gx", gx)
        imu.gy_rps = self._finite("gy", gy)
        imu.gz_rps = self._finite("gz", gz)
        self._send_envelope(envelope)

    def send_attitude(self, roll_deg: float, pitch_deg: float, yaw_deg: float,) -> None:
        roll = math.radians(roll_deg)
        pitch = math.radians(pitch_deg)
        yaw = math.radians(yaw_deg)
        cr = math.cos(roll * 0.5)
        sr = math.sin(roll * 0.5)
        cp = math.cos(pitch * 0.5)
        sp = math.sin(pitch * 0.5)
        cy = math.cos(yaw * 0.5)
        sy = math.sin(yaw * 0.5)

        envelope = telemetry_pb2.TelemetryEnvelope()
        attitude = envelope.attitude
        attitude.qw = cr * cp * cy + sr * sp * sy
        attitude.qx = sr * cp * cy - cr * sp * sy
        attitude.qy = cr * sp * cy + sr * cp * sy
        attitude.qz = cr * cp * sy - sr * sp * cy
        self._send_envelope(envelope)

    def send_gnss(self, lat_deg: float, lon_deg: float, alt_msl_m: float, sat_count: int, fix_type: int, hdop: float, heading_deg: float, speed_mps: float,) -> None:
        envelope = telemetry_pb2.TelemetryEnvelope()
        gnss = envelope.gnss
        gnss.lat_deg = self._finite("lat_deg", lat_deg)
        gnss.lon_deg = self._finite("lon_deg", lon_deg)
        gnss.alt_msl_m = self._finite("alt_msl_m", alt_msl_m)
        gnss.sat_count = int(sat_count)
        gnss.fix_type = int(fix_type)
        gnss.hdop = self._finite("hdop", hdop)
        gnss.heading_deg = self._finite("heading_deg", heading_deg)
        gnss.speed_mps = self._finite("speed_mps", speed_mps)
        self._send_envelope(envelope)

    def send_navigation(self, distance_to_go_m: float, remaining_waypoints: int,) -> None:
        envelope = telemetry_pb2.TelemetryEnvelope()
        envelope.nav_plan.distance_to_go_m = self._finite(
            "distance_to_go_m", distance_to_go_m
        )
        envelope.nav_plan.remaining_waypoints = int(remaining_waypoints)
        self._send_envelope(envelope)


class MockRider(ESP32SerialClient):
    pass


def main() -> None:
    parser = argparse.ArgumentParser(description="Send telemetry protobuf frames to the ESP32.")
    parser.add_argument("--trip-stats-test", action="store_true", help="send changing speed, trip, and cadence values for the TripStatsScreen",)
    args = parser.parse_args()

    stop = False

    def request_stop(_signum, _frame) -> None:
        nonlocal stop
        stop = True

    signal.signal(signal.SIGINT, request_stop)
    signal.signal(signal.SIGTERM, request_stop)

    try:
        with MockRider() as client:
            print(f"Connected to {client.port} at {client.baudrate} baud")
            if args.trip_stats_test:
                print("TripStats test active: values update every 2 seconds; Ctrl+C to stop.")
                samples = (
                    (12.0, 10.0, 0.25, 30, 60.0),
                    (24.0, 15.0, 0.50, 60, 75.0),
                    (18.0, 16.0, 0.75, 90, 90.0),
                )
                sample_index = 0
                while not stop:
                    speed, avg_speed, distance, elapsed, cadence = samples[sample_index]
                    client.send_bike_telemetry(
                        speed, avg_speed, distance, elapsed, cadence, True,
                        100.0 + 25.0 * (sample_index - 1),
                    )
                    sample_index = (sample_index + 1) % len(samples)
                    time.sleep(2.0)
                return

            start = time.monotonic()
            next_tick = start
            distance = 0.0
            while not stop:
                now = time.monotonic()
                if now < next_tick:
                    time.sleep(max(0.0, next_tick - now))
                    continue
                elapsed = now - start
                phase = elapsed * 0.35
                speed = 22.5 + 22.5 * math.sin(phase)
                altitude_m = 100.0 + 50.0 * math.sin(phase * 0.35)
                distance += max(speed, 0.0) / 3600.0 * 0.1
                client.send_bike_telemetry(speed, speed * 0.9, distance, int(elapsed), 80.0, True, altitude_m)
                distance_to_go_m = 1250.0 - 25.0 * elapsed
                while distance_to_go_m < 25.0:
                    distance_to_go_m += 1225.0
                remaining_waypoints = max(0, 7 - int(elapsed / 49.0) % 8)
                client.send_navigation(distance_to_go_m, remaining_waypoints)
                client.send_imu(0.1, 0.2, 9.8, 0.01, 0.02, 0.03)
                client.send_attitude(18.0 * math.sin(phase), 8.0 * math.sin(phase * 0.5), elapsed * 12.0,)
                fix_states = (
                    (0, 0, 99.99),
                    (1, 4, 5.00),
                    (2, 8, 2.00),
                    (3, 14, 0.85),
                )
                fix_type, sat_count, hdop = fix_states[int(elapsed / 4.0) % 4]
                client.send_gnss(35.718600 + 0.000020 * math.sin(phase * 0.3), 139.754000 + 0.000020 * math.cos(phase * 0.3), 24.5 + 2.0 * math.sin(phase * 0.2), sat_count, fix_type, hdop, (elapsed * 12.0) % 360.0, max(0.0, speed) / 3.6,)
                next_tick += 0.1
    except (serial.SerialException, ValueError) as exc:
        print(f"Serial bridge error: {exc}")

		# !
        # @
        # #
        # $
        # *
        # TODO
        # TBC
        # TBD
        # //
        # ?
		# %
		# ^


if __name__ == "__main__":
    main()
