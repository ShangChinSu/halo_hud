#pragma once

#include "telemetry_state.h"
#include "hud_config.h"

#include <stdint.h>
#include <stddef.h>

class SerialHilReceiver
{
public:
    explicit SerialHilReceiver(uint32_t timeout_ms = 3000);

    void update();
    const TelemetryState &getTelemetryState() const { return telemetry_state_; }
    bool hasReceivedPacket() const { return received_packet_; }
    bool hasReceivedMotionPacket() const { return received_motion_packet_; }
    bool isTimedOut() const;
    bool isMotionTimedOut() const;
    bool isGnssTimedOut() const;
    bool isAttitudeTimedOut() const;
    bool isConnected() const;
    bool isGnssConnected() const;
    bool isAttitudeConnected() const;
    uint32_t lastPacketUpdateMs() const { return last_update_ms_; }
    uint32_t timeoutMs() const { return timeout_ms_; }
    void setTimeoutMs(uint32_t timeout_ms) { timeout_ms_ = timeout_ms; }
    uint32_t connectionTimeoutMs() const { return connection_timeout_ms_; }
    void setConnectionTimeoutMs(uint32_t timeout_ms) { connection_timeout_ms_ = timeout_ms; }

private:
    static constexpr size_t RX_BUFFER_SIZE = 256;

    void processDelimitedFrame();

    uint32_t timeout_ms_;
    uint8_t rx_buffer_[RX_BUFFER_SIZE];
    size_t rx_length_;
    TelemetryState telemetry_state_;
    uint32_t last_update_ms_ = 0;
    uint32_t last_motion_update_ms_ = 0;
    uint32_t last_gnss_update_ms_ = 0;
    uint32_t last_attitude_update_ms_ = 0;
    uint32_t connection_timeout_ms_ = HALO_CONNECTION_TIMEOUT_MS;
    bool received_packet_;
    bool received_motion_packet_ = false;
    mutable bool connection_latched_ = false;
    mutable bool gnss_connection_latched_ = false;
    mutable bool attitude_connection_latched_ = false;
    mutable uint32_t connection_disconnect_pending_ms_ = 0;
    mutable uint32_t gnss_disconnect_pending_ms_ = 0;
    mutable uint32_t attitude_disconnect_pending_ms_ = 0;
};
