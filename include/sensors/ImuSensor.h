#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "sensors/ISensor.h"
#include "sensors/ImuCalibration.h"


enum class ImuType
{
    NONE = 0,
    MPU6050,
    QMI8658
};


class ImuSensor : public ISensor
{
public:
    ImuSensor();

    const char* getName() const override { return "IMU"; }
    bool begin() override;
    void update() override;
    bool isConnected() const override { return (detected_type != ImuType::NONE); }

    // Motion and Orientation metrics
    float getPitchDeg() const { return pitch_deg; }
    float getRollDeg() const { return roll_deg; }
    float getHeadingDeg() const { return heading_deg; }
    float getGradePercent() const { return grade_percent; }
    float getAccelMagnitude() const { return accel_mag; }
    float getAccelXMps2() const { return ax * 9.80665f; }
    float getAccelYMps2() const { return ay * 9.80665f; }
    float getAccelZMps2() const { return az * 9.80665f; }
    float getGyroXRps() const { return gx_rps; }
    float getGyroYRps() const { return gy_rps; }
    float getGyroZRps() const { return gz_rps; }
    float getTemperatureC() const { return temperature_c; }
    float getDtSec() const { return dt_sec; }
    bool isMoving() const { return moving; }

    ImuCalibration calibration;

    void setCalibration(const ImuCalibration& calibration_params)
    {
        calibration = calibration_params;
    }

    const ImuCalibration& getCalibration() const
    {
        return calibration;
    }

    ImuType getType() const { return detected_type; }
    const char* getTypeName() const;

private:
    ImuType detected_type = ImuType::NONE;
    uint8_t i2c_addr = 0x00;

    // Raw acceleration in Gs
    float ax = 0.0f;
    float ay = 0.0f;
    float az = 1.0f;
    float gx_rps = 0.0f;
    float gy_rps = 0.0f;
    float gz_rps = 0.0f;
    float temperature_c = 0.0f;
    float dt_sec = 0.0f;
    uint32_t last_update_ms = 0;

    // Computed angles
    float pitch_deg = 0.0f;
    float roll_deg = 0.0f;
    float heading_deg = 0.0f;
    float grade_percent = 0.0f;
    float accel_mag = 1.0f;
    bool moving = false;

    bool initMpu6050();
    bool initQmi8658();
    void readMpu6050();
    void readQmi8658();
};
