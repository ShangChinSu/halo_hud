#include "sensors/ImuSensor.h"
#include <cmath>


ImuSensor::ImuSensor()
{
}


const char* ImuSensor::getTypeName() const
{
    switch (detected_type)
    {
        case ImuType::MPU6050: return "MPU6050";
        case ImuType::QMI8658: return "QMI8658";
        default:              return "None";
    }
}


bool ImuSensor::begin()
{
    detected_type = ImuType::NONE;

    // 1. Try detecting MPU6050 at 0x68
    Wire.beginTransmission(0x68);
    Wire.write(0x75); // WHO_AM_I register
    if (Wire.endTransmission(false) == 0)
    {
        if (Wire.requestFrom((uint8_t)0x68, (uint8_t)1) == 1)
        {
            uint8_t who = Wire.read();
            if (who == 0x68 || who == 0x70 || who == 0x71 || who == 0x72)
            {
                i2c_addr = 0x68;
                if (initMpu6050())
                {
                    detected_type = ImuType::MPU6050;
                    return true;
                }
            }
        }
    }

    // 2. Try detecting QMI8658 at 0x6B
    Wire.beginTransmission(0x6B);
    Wire.write(0x00); // WHO_AM_I register
    if (Wire.endTransmission(false) == 0)
    {
        if (Wire.requestFrom((uint8_t)0x6B, (uint8_t)1) == 1)
        {
            uint8_t who = Wire.read();
            if (who == 0x05)
            {
                i2c_addr = 0x6B;
                if (initQmi8658())
                {
                    detected_type = ImuType::QMI8658;
                    return true;
                }
            }
        }
    }

    return false;
}


bool ImuSensor::initMpu6050()
{
    // Wake up MPU6050 by clearing sleep bit in PWR_MGMT_1 (0x6B)
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x6B);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) return false;

    // Set Accelerometer to +/- 4G (0x1C = 0x08)
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x1C);
    Wire.write(0x08);
    if (Wire.endTransmission() != 0) return false;

    // Set Gyroscope to +/- 250 deg/s (0x1B = 0x00)
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x1B);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) return false;

    // Enable the 44 Hz DLPF for noise reduction.
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x1A);
    Wire.write(0x03);
    return (Wire.endTransmission() == 0);
}


bool ImuSensor::initQmi8658()
{
    // CTRL1 (0x02): Enable address auto-increment
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x02);
    Wire.write(0x60);
    Wire.endTransmission();

    // CTRL2 (0x03): Accelerometer +/- 4G, 100Hz ODR
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x03);
    Wire.write(0x23);
    Wire.endTransmission();

    // CTRL3 (0x04): Gyroscope +/- 512 deg/s, 125 Hz ODR
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x04);
    Wire.write(0x43);
    Wire.endTransmission();

    // CTRL7 (0x08): Enable accelerometer and gyroscope
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x08);
    Wire.write(0x03);
    return (Wire.endTransmission() == 0);
}


void ImuSensor::update()
{
    const uint32_t now = millis();
    if (last_update_ms == 0)
    {
        dt_sec = 0.0f;
        last_update_ms = now;
    }
    else
    {
        dt_sec = (now - last_update_ms) / 1000.0f;
        last_update_ms = now;
        if (dt_sec < 0.001f) dt_sec = 0.001f;
        if (dt_sec > 0.100f) dt_sec = 0.100f;
    }

    if (detected_type == ImuType::MPU6050)
    {
        readMpu6050();
    }
    else if (detected_type == ImuType::QMI8658)
    {
        readQmi8658();
    }
    else
    {
        return;
    }

    // Apply the reserved Ellipsoid Fitting calibration parameters before
    // attitude estimation. Default values are pass-through.
    float raw_accel[3] = {ax, ay, az};
    float calibrated_accel[3] = {0.0f, 0.0f, 0.0f};
    calibration.accel.apply(raw_accel, calibrated_accel);
    ax = calibrated_accel[0];
    ay = calibrated_accel[1];
    az = calibrated_accel[2];

    float raw_gyro[3] = {gx_rps, gy_rps, gz_rps};
    float calibrated_gyro[3] = {0.0f, 0.0f, 0.0f};
    calibration.gyro.apply(raw_gyro, calibrated_gyro);
    gx_rps = calibrated_gyro[0];
    gy_rps = calibrated_gyro[1];
    gz_rps = calibrated_gyro[2];

    // Reserved for a future magnetometer: calibration.mag.apply(mx, my, mz).

    // Compute total acceleration magnitude
    accel_mag = sqrtf(ax * ax + ay * ay + az * az);

    // === ATTITUDE ALGORITHM INSERTION POINT ===
    // Put your custom IMU attitude-estimation method here.
    // Raw sample inputs: ax, ay, az, gx_rps, gy_rps, gz_rps, dt_sec.
    // Required outputs for the UI: pitch_deg, roll_deg, heading_deg.
    //
    // The implementation below is the default complementary filter.
    const float accel_pitch_deg = atan2f(-ax, sqrtf(ay * ay + az * az)) * (180.0f / M_PI);
    const float accel_roll_deg = atan2f(ay, az) * (180.0f / M_PI);

    if (dt_sec > 0.0f)
    {
        constexpr float alpha = 0.98f;
        pitch_deg = alpha * (pitch_deg + gy_rps * (180.0f / M_PI) * dt_sec) + (1.0f - alpha) * accel_pitch_deg;
        roll_deg = alpha * (roll_deg + gx_rps * (180.0f / M_PI) * dt_sec) + (1.0f - alpha) * accel_roll_deg;
        heading_deg += gz_rps * (180.0f / M_PI) * dt_sec;
        if (heading_deg < 0.0f) heading_deg += 360.0f;
        if (heading_deg >= 360.0f) heading_deg = fmodf(heading_deg, 360.0f);
    }
    else
    {
        pitch_deg = accel_pitch_deg;
        roll_deg = accel_roll_deg;
    }

    // Grade percentage = tan(pitch) * 100%
    grade_percent = tanf(pitch_deg * (M_PI / 180.0f)) * 100.0f;

    // Motion detection: deviation from 1.0G gravity
    moving = (fabsf(accel_mag - 1.0f) > 0.12f);
}


void ImuSensor::readMpu6050()
{
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x3B); // ACCEL_XOUT_H through GYRO_ZOUT_H
    if (Wire.endTransmission(false) != 0) return;

    if (Wire.requestFrom((uint8_t)i2c_addr, (uint8_t)14) == 14)
    {
        int16_t raw_x = (Wire.read() << 8) | Wire.read();
        int16_t raw_y = (Wire.read() << 8) | Wire.read();
        int16_t raw_z = (Wire.read() << 8) | Wire.read();
        int16_t raw_temp = (Wire.read() << 8) | Wire.read();
        int16_t raw_gx = (Wire.read() << 8) | Wire.read();
        int16_t raw_gy = (Wire.read() << 8) | Wire.read();
        int16_t raw_gz = (Wire.read() << 8) | Wire.read();

        // +/- 4G scale = 8192 LSB/g
        ax = (float)raw_x / 8192.0f;
        ay = (float)raw_y / 8192.0f;
        az = (float)raw_z / 8192.0f;

        // +/- 250 deg/s default scale = 131 LSB/(deg/s)
        gx_rps = (raw_gx / 131.0f) * (M_PI / 180.0f);
        gy_rps = (raw_gy / 131.0f) * (M_PI / 180.0f);
        gz_rps = (raw_gz / 131.0f) * (M_PI / 180.0f);
        temperature_c = raw_temp / 340.0f + 36.53f;
    }
}


void ImuSensor::readQmi8658()
{
    Wire.beginTransmission(i2c_addr);
    Wire.write(0x35); // QMI8658 Ax_L register
    if (Wire.endTransmission(false) != 0) return;

    if (Wire.requestFrom((uint8_t)i2c_addr, (uint8_t)12) == 12)
    {
        int16_t raw_x = Wire.read() | (Wire.read() << 8);
        int16_t raw_y = Wire.read() | (Wire.read() << 8);
        int16_t raw_z = Wire.read() | (Wire.read() << 8);
        int16_t raw_gx = Wire.read() | (Wire.read() << 8);
        int16_t raw_gy = Wire.read() | (Wire.read() << 8);
        int16_t raw_gz = Wire.read() | (Wire.read() << 8);

        // +/- 4G scale = 8192 LSB/g
        ax = (float)raw_x / 8192.0f;
        ay = (float)raw_y / 8192.0f;
        az = (float)raw_z / 8192.0f;

        // QMI8658 is initialized with the +/- 512 deg/s range.
        gx_rps = (raw_gx / 64.0f) * (M_PI / 180.0f);
        gy_rps = (raw_gy / 64.0f) * (M_PI / 180.0f);
        gz_rps = (raw_gz / 64.0f) * (M_PI / 180.0f);
    }

    Wire.beginTransmission(i2c_addr);
    Wire.write(0x33); // Temperature register
    if (Wire.endTransmission(false) == 0)
    {
        if (Wire.requestFrom((uint8_t)i2c_addr, (uint8_t)2) == 2)
        {
            int16_t raw_temp = Wire.read() | (Wire.read() << 8);
            temperature_c = raw_temp / 256.0f;
        }
    }
}
