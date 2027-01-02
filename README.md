# Instruction
~/.platformio/penv/bin/pio pkg install

## Headless LVGL UI rendering

The PlatformIO executable may not be in your shell's `PATH`. This project
uses the PlatformIO Core environment installed at
`~/.platformio/penv/bin/pio`. You can add it permanently with:

```sh
echo 'export PATH="$HOME/.platformio/penv/bin:$PATH"' >> ~/.zshrc
source ~/.zshrc
```

Then `pio --version` should work. Alternatively, run it directly:

```sh
~/.platformio/penv/bin/pio --version
```

Build and run the native 240x240 LVGL renderer:

```sh
pio run -e headless_ui
pio run -t exec -e headless_ui
```

The runner writes BMP snapshots to `build/ui-snapshots/`:

- `dashboard-bike.bmp`
- `dashboard-drone.bmp`
- `attitude.bmp`
- `gnss.bmp`
- `trip-stats.bmp`
- `rest-reminder.bmp`
- `clock.bmp`
- `imu-debug.bmp`

The default PlatformIO environments are `dev_all` and `headless_ui`, so a
general VS Code **Build** command also builds the native runner and generates
these snapshots automatically.

In GitHub Actions, the workflow converts the BMP snapshots to PNG and uploads
them as the `halo-hud-ui-snapshots` artifact. Open the completed workflow run
and download that artifact to inspect all screen results. PNG exports use a
circular 240 x 240 halo mask, with pixels outside the screen made transparent.

After any UI or shared rendering change, verify every generated screen snapshot,
not only the affected screen. Inspect both the BMP and PNG sets and confirm the
circular halo clipping remains intact. A single-screen layout change must not
unintentionally alter or obscure any of the other screens.

After a successful push to `main`, the workflow also publishes a browser-ready
snapshot gallery to GitHub Pages. The gallery URL is:

```text
https://shangchinsu.github.io/halo_hud/
```

An alternate output directory can be passed directly to the generated
program:

```sh
.pio/build/headless_ui/program build/my-ui-snapshots
```

## VehicleMetrics data-to-screen map

`VehicleMetrics` is the shared UI data model in `include/metrics.h`. The
currently active `IScreen` receives a reference to it through
`ScreenManager::render()`.

```text
VehicleMetrics
└── ScreenManager::render(metrics)
    ├── AttitudeIndicatorScreen
    │   ├── roll_deg
    │   ├── pitch_deg
    │   ├── heading_deg
    │   ├── altitude_m
    │   └── speed_mps
    ├── GnssStatusScreen
    │   └── gnss
    │       ├── lat_deg
    │       ├── lon_deg
    │       ├── alt_m
    │       ├── hdop / has_hdop
    │       ├── speed_mps / has_speed
    │       ├── heading_deg / has_heading
    │       ├── satellites
    │       └── fix_type
    ├── DashboardScreen
    │   ├── speed_mps
    │   ├── avg_speed_mps
    │   ├── trip_distance_km
    │   ├── distance_to_target_m
    │   ├── remaining_waypoints
    │   └── has_navigation
    ├── TripStatsScreen
    │   ├── avg_speed_mps
    │   ├── trip_distance_km
    │   ├── moving_time_sec
    │   ├── max_speed_mps
    │   ├── cadence_rpm
    │   └── associated availability flags
    └── ClockScreen
        └── battery_percent
```

Speed values in `VehicleMetrics` use meters/second. Screens convert to km/h
only for display. GNSS data is kept in the nested `gnss` structure and does not
replace the vehicle's motion-derived `speed_mps` or attitude-derived
`heading_deg`.

## IMU attitude TODO

The local sensor preparation and attitude data path are implemented. Add the
selected attitude-estimation algorithm at the `ATTITUDE ALGORITHM INSERTION
POINT` inside `ImuSensor::update()` in `src/sensors/ImuSensor.cpp`.

At that point, the raw sample is available through `ax`, `ay`, `az`,
`gx_rps`, `gy_rps`, `gz_rps`, `temperature_c`, and `dt_sec`. The method must
set `pitch_deg`, `roll_deg`, and `heading_deg`; `main.cpp` then forwards those
values through `VehicleMetrics` to `AttitudeIndicatorScreen`.

See `docs/imu_attitude_todo.md` for calibration, fusion, and validation notes.

## ESP32 USB serial HIL bridges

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
tools/.venv/bin/python tools/ui_demo_bridge.py
```

`tools/ui_demo_bridge.py` is specifically for UI testing and demonstrations:
it sends smooth fake telemetry for the Bike and UAV dashboards.
`tools/bike_sim_bridge.py` provides a physics-based wheel-counter simulation
for testing bicycle trip statistics, stop/rest thresholds, and edge cases.

The script auto-detects `/dev/cu.usbmodem*` and `/dev/cu.usbserial*` ports.
ESP32 transport, COBS/CRC framing, Nanopb codec, receiver routing, and UI
integration are separate layers under `src/`. The receiver is integrated into
the main loop without calling LVGL and does not block `lv_timer_handler()`.
Valid HIL packets replace the built-in telemetry simulation, and bike speed is
zeroed after 3000 ms without a valid bike packet.


To run the physics-based bicycle simulator:

```sh
tools/.venv/bin/python tools/bike_sim_bridge.py
tools/.venv/bin/python tools/bike_sim_bridge.py --port /dev/cu.usbmodem1101 --baud 115200 --rate 10 --wheel-mm 2105
tools/.venv/bin/python tools/bike_sim_bridge.py --web
tools/.venv/bin/python tools/bike_sim_bridge.py --web --web-port 8080
```

The simulator derives wheel revolutions from the configured circumference,
updates distance and elapsed trip time, tracks average and maximum speed, and
calculates cadence from wheel speed. Its default wheel circumference is
`2105` mm (700c road tire). Use `+` / `-` to change the target speed by 2 km/h,
`s` to toggle a stop/red-light state, `b` for a five-second 40 km/h sprint,
`f` to toggle 20x time warp, `r` to reset the trip, and `q` or `Ctrl+C` to exit.

Pass `--web` to serve a browser-based control dashboard at
`http://127.0.0.1:8080/`. Use `--web-port` to select another port. The
dashboard shows live speed, average, maximum, cadence, distance, elapsed time,
wheel revolutions, and provides buttons for stop, sprint, time warp, reset, and
target-speed changes.

The default bridge run also sends changing Motion, NavigationPlan, attitude,
IMU, and GNSS envelopes at 10 Hz. This prepares Bike and UAV dashboard data
from one command:

```sh
tools/.venv/bin/python tools/ui_demo_bridge.py
```

## Remote firmware builds

Every push to `main`, pull request, and `workflow_dispatch` run builds the
`dev_all`, `bike_hud`, and `drone_hud` PlatformIO environments. Open the
GitHub Actions run and download the `halo-hud-firmware` artifact. The artifact
contains, for each environment:

- `*-merged.bin`: a complete 4 MB image that can be flashed at address `0x0`
- `*-app.bin`: application image that can be flashed at address `0x10000`
- `*-bootloader.bin` and `*-partitions.bin`
- `*-firmware.elf`
- `SHA256SUMS`

For automatic builds, pushing a tag such as `v1.2.0` also creates a GitHub
Release containing the firmware files.

### Download and optionally flash

Install and authenticate GitHub CLI, install esptool, then run:

```sh
gh auth login
python3 -m pip install esptool

# Download the latest successful main-branch build to ./dist
tools/download_latest_firmware.sh drone_hud ./dist

# Download and flash it to an ESP32-C3
ESP32_PORT=/dev/cu.usbmodem1101 tools/download_latest_firmware.sh drone_hud ./dist
```

The download script defaults to `drone_hud`; use `bike_hud` or `dev_all` for
the other builds.
