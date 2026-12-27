#pragma once

#include "telemetry_state.h"

#include <stdint.h>
#include <stddef.h>

struct LegacyBikeState
{
    float speed_kmh = 0.0f;
    float avg_speed_kmh = 0.0f;
    float distance_km = 0.0f;
    uint32_t ride_time_sec = 0;
    float cadence_rpm = 0.0f;
    bool ble_connected = false;
    uint32_t last_update_ms = 0;
};

struct LegacyImuState
{
    float ax = 0.0f;
    float ay = 0.0f;
    float az = 0.0f;
    float gx = 0.0f;
    float gy = 0.0f;
    float gz = 0.0f;
    float slope_deg = 0.0f;
    float roll_deg = 0.0f;
    uint32_t last_update_ms = 0;
};

class SerialHilReceiver
{
public:
    explicit SerialHilReceiver(uint32_t timeout_ms = 3000);

    void update();
    bool getLatestState(LegacyBikeState &out_state);
    bool getLatestImu(LegacyImuState &out_state);
    const TelemetryState &getTelemetryState() const { return telemetry_state_; }
    bool hasReceivedPacket() const { return received_packet_; }
    bool isTimedOut() const;
    uint32_t timeoutMs() const { return timeout_ms_; }
    void setTimeoutMs(uint32_t timeout_ms) { timeout_ms_ = timeout_ms; }

private:
    static constexpr size_t RX_BUFFER_SIZE = 256;

    void processDelimitedFrame();

    uint32_t timeout_ms_;
    uint8_t rx_buffer_[RX_BUFFER_SIZE];
    size_t rx_length_;
    TelemetryState telemetry_state_;
    LegacyBikeState bike_state_;
    LegacyImuState imu_state_;
    uint32_t bike_last_update_ms_ = 0;
    uint32_t imu_last_update_ms_ = 0;
    bool received_packet_;
};
