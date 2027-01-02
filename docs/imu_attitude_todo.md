# IMU Attitude Estimation TODO

## Algorithm location

Add or replace the attitude-estimation method in `ImuSensor::update()`:

```text
src/sensors/ImuSensor.cpp
  ImuSensor::update()
```

The source contains an `ATTITUDE ALGORITHM INSERTION POINT` marker before the
default complementary-filter implementation. Replace or extend the
implementation at that location.

## Available inputs

Inside `ImuSensor::update()`, the algorithm can use:

- `ax`, `ay`, `az`: accelerometer readings in g
- `gx_rps`, `gy_rps`, `gz_rps`: gyroscope readings in radians/second
- `temperature_c`: measured temperature
- `dt_sec`: time since the previous sample

## Required outputs

Set these class members so the existing firmware and UI automatically receive
the estimated attitude:

- `pitch_deg`
- `roll_deg`
- `heading_deg`

The existing update logic also derives `grade_percent` and `moving`. Update
those values if the selected estimator or vehicle integration requires it.

## Data flow

```text
IMU hardware
  -> ImuSensor::readMpu6050() / readQmi8658()
  -> ImuSensor::update()
  -> VehicleMetrics.pitch_deg / roll_deg / heading_deg
  -> AttitudeIndicatorScreen
  -> attitude indicator UI
```

HIL telemetry can replace this path while it is active. In that case,
`main.cpp` uses the decoded `TelemetryState.attitude` quaternion and
`TelemetryState.imu` sample instead of calling the local sensor update.

## TODO before hardware validation

- Add stationary gyroscope bias calibration.
- Add accelerometer and gyroscope mounting-axis transforms.
- Use magnetometer data if absolute heading is required.
- Tune or replace the complementary filter.
- Verify sign conventions against the screen's pitch and roll definitions.
- Define behavior for lost I2C reads and invalid sensor samples.
- **Before final release:** Persist `ImuCalibration` in ESP32 NVM.
  - Load accel, gyro, and optional mag parameters during `setup()`.
  - Save parameters after Ellipsoid Fitting calibration completes.
  - Validate stored data and fall back to the pass-through defaults on missing,
    invalid, or incompatible calibration data.
