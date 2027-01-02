# Copilot Instructions for halo_hud

## Project overview

This is a PlatformIO ESP32-C3 HUD project built with Arduino, LVGL 8, Arduino_GFX, and Nanopb.

- Firmware targets the ESP32-C3 in `src/` and `include/`.
- Bike, drone, and combined dashboard modes are selected in `platformio.ini`.
- Shared telemetry and UI state live in `include/telemetry_state.h`, `include/metrics.h`, and `include/hud_config.h`.
- LVGL screens live under `include/ui/` and `src/ui/`.
- The Nanopb schema is `proto/telemetry.proto`; generated C files are in `src/generated/`.
- Native UI validation is provided by the `headless_ui` environment.

## Repository conventions

- Keep bike and drone behavior behind the existing `HALO_HUD_MODE` build modes.
- Keep ESP32 firmware paths separate from native/headless UI code. Use `HEADLESS_UI` guards or compatibility stubs only when required.
- Preserve separate transport, framing, codec, telemetry routing, and UI responsibilities.
- Vehicle speed values in `VehicleMetrics` are meters per second; convert to km/h only for display.
- Keep GNSS values in the nested `gnss` structure. Do not replace motion-derived `speed_mps` or attitude-derived `heading_deg`.

## PlatformIO builds

The PlatformIO executable may be at `~/.platformio/penv/bin/pio` if it is not on `PATH`.

Build or validate the relevant firmware target:

```sh
~/.platformio/penv/bin/pio run -e dev_all
~/.platformio/penv/bin/pio run -e bike_hud
~/.platformio/penv/bin/pio run -e drone_hud
```

Build and run the native 240x240 LVGL renderer:

```sh
~/.platformio/penv/bin/pio run -e headless_ui
~/.platformio/penv/bin/pio run -t exec -e headless_ui
```

The native runner writes BMP snapshots under `build/ui-snapshots/`. Changes to
LVGL screens or shared rendering code should be validated with `headless_ui`
and visually reviewed through the resulting BMP/PNG snapshots.

## Telemetry and proto changes

- `proto/telemetry.proto` is the source schema.
- After changing screen or proto code, update the telemetry flow documentation and generated flow assets under `docs/`. Regenerate `docs/telemetry_flow.dot`, `docs/telemetry_flow.svg`, and `docs/telemetry_flow.png` using `tools/gen_telemetry_flow.py`.
- After changing screen or proto code, implement or update the relevant `*bridge.py` verification/test sender under `tools/` so the changed UI or telemetry message can be exercised.
- If the schema or generation inputs change, use the project generation tooling under `tools/`.
- Keep C codec and Python bridge assumptions synchronized with generated telemetry types.
- Preserve COBS framing and CRC behavior for serial HIL transport unless the request explicitly changes the protocol.
- Valid HIL packets replace built-in telemetry simulation. Bike speed should remain zero after 3000 ms without a valid bike packet.

## Validation expectations

- For firmware changes, run the smallest relevant PlatformIO environment, then the combined environment when practical.
- For any UI or shared rendering change, run `headless_ui` and verify every generated screen snapshot, not only the directly affected screen.
- After rendering, inspect all BMP and PNG snapshots under `build/ui-snapshots/` and confirm the circular halo clip/black BMP and transparent PNG outside the 240x240 circle are unchanged.
- When changing an individual screen layout or behavior, compare it with the same snapshot before and after the change and verify no other screen changed unintentionally.
- For bridge or Python changes, use the existing Python environment and targeted scripts under `tools/`.
- Do not claim a build or test passed unless the command was actually run successfully.
