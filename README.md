# Instruction
~/.platformio/penv/bin/pio pkg install

## ESP32 USB serial HIL bridge

The PC and ESP32 exchange Nanopb-encoded `TelemetryEnvelope` messages at
115200 baud. Frames use payload + CRC-8 + COBS encoding and a `0x00` delimiter.
The schema is in `proto/telemetry.proto`; `proto/telemetry.options` contains
Nanopb fixed-size string settings.

Create a Python environment, install dependencies, generate `telemetry_pb2.py`,
and run the 10 Hz example:

```sh
python3 -m venv tools/.venv
tools/.venv/bin/pip install -r tools/requirements.txt
tools/.venv/bin/python tools/compile_proto.py
tools/.venv/bin/python tools/esp32_serial_bridge.py
```

The script auto-detects `/dev/cu.usbmodem*` and `/dev/cu.usbserial*` ports.
ESP32 transport, COBS/CRC framing, Nanopb codec, receiver routing, and UI
integration are separate layers under `src/`. The receiver is integrated into
the main loop without calling LVGL and does not block `lv_timer_handler()`.
Valid HIL packets replace the built-in telemetry simulation, and bike speed is
zeroed after 3000 ms without a valid bike packet.

To exercise the Trip Stats screen with changing protobuf values, run:

```sh
tools/.venv/bin/python tools/esp32_serial_bridge.py --trip-stats-test
```

This sends changing Motion, TripStats, and BikeSensors envelopes every two
seconds. Max speed should reach 24.0 km/h and remain there when current speed
drops; heart rate displays `--` because the schema has no heart-rate field.

The default bridge run also sends changing Motion, NavigationPlan, attitude,
IMU, and GNSS envelopes at 10 Hz. This prepares Bike and UAV dashboard data
from one command:

```sh
tools/.venv/bin/python tools/esp32_serial_bridge.py
```
