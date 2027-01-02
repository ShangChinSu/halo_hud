#include "serial_hil_receiver.h"

#include "serial_byte_transport.h"
#include "cobs_framing.h"
#include "telemetry_codec.h"

#include <Arduino.h>

namespace
{
    SerialByteTransport serial_transport;
}

SerialHilReceiver::SerialHilReceiver(uint32_t timeout_ms)
    : timeout_ms_(timeout_ms), rx_length_(0), received_packet_(false)
{
}

void SerialHilReceiver::processDelimitedFrame()
{
    uint8_t decoded_with_crc[256];
    size_t payload_length = 0;
    if (!cobs_framing::decodeWithCrc(rx_buffer_, rx_length_, decoded_with_crc, sizeof(decoded_with_crc), payload_length))
    {
        rx_length_ = 0;
        return;
    }

    bike_hud_TelemetryEnvelope message = bike_hud_TelemetryEnvelope_init_zero;
    if (!telemetry_codec::decode(decoded_with_crc, payload_length, message))
    {
        rx_length_ = 0;
        return;
    }

    uint32_t now = millis();
    switch (message.which_payload)
    {
    case bike_hud_TelemetryEnvelope_motion_tag:
        telemetry_state_.motion.speed_mps = message.payload.motion.speed_mps;
        telemetry_state_.motion.climb_rate_mps = message.payload.motion.climb_rate_mps;
        telemetry_state_.motion.alt_rel_m = message.payload.motion.alt_rel_m;
        telemetry_state_.motion.seq++;
        received_motion_packet_ = true;
        last_motion_update_ms_ = now;
        break;
    case bike_hud_TelemetryEnvelope_attitude_tag:
        telemetry_state_.attitude.qw = message.payload.attitude.qw;
        telemetry_state_.attitude.qx = message.payload.attitude.qx;
        telemetry_state_.attitude.qy = message.payload.attitude.qy;
        telemetry_state_.attitude.qz = message.payload.attitude.qz;
        telemetry_state_.attitude.seq++;
        last_attitude_update_ms_ = now;
        attitude_connection_latched_ = true;
        attitude_disconnect_pending_ms_ = 0;
        break;
    case bike_hud_TelemetryEnvelope_gnss_tag:
        telemetry_state_.gnss.lat_deg = message.payload.gnss.lat_deg;
        telemetry_state_.gnss.lon_deg = message.payload.gnss.lon_deg;
        telemetry_state_.gnss.alt_msl_m = message.payload.gnss.alt_msl_m;
        telemetry_state_.gnss.sat_count = message.payload.gnss.sat_count;
        telemetry_state_.gnss.fix_type = message.payload.gnss.fix_type;
        telemetry_state_.gnss.has_hdop = message.payload.gnss.has_hdop;
        telemetry_state_.gnss.hdop = message.payload.gnss.hdop;
        telemetry_state_.gnss.has_heading_deg = message.payload.gnss.has_heading_deg;
        telemetry_state_.gnss.heading_deg = message.payload.gnss.heading_deg;
        telemetry_state_.gnss.has_speed_mps = message.payload.gnss.has_speed_mps;
        telemetry_state_.gnss.speed_mps = message.payload.gnss.speed_mps;
        telemetry_state_.gnss.seq++;
        last_gnss_update_ms_ = now;
        gnss_connection_latched_ = true;
        gnss_disconnect_pending_ms_ = 0;
        break;
    case bike_hud_TelemetryEnvelope_imu_tag:
        telemetry_state_.imu.ax_mps2 = message.payload.imu.ax_mps2;
        telemetry_state_.imu.ay_mps2 = message.payload.imu.ay_mps2;
        telemetry_state_.imu.az_mps2 = message.payload.imu.az_mps2;
        telemetry_state_.imu.gx_rps = message.payload.imu.gx_rps;
        telemetry_state_.imu.gy_rps = message.payload.imu.gy_rps;
        telemetry_state_.imu.gz_rps = message.payload.imu.gz_rps;
        telemetry_state_.imu.temp_c = message.payload.imu.temp_c;
        telemetry_state_.imu.dt_sec = message.payload.imu.dt_sec;
        telemetry_state_.imu.seq++;
        break;
    case bike_hud_TelemetryEnvelope_trip_tag:
        telemetry_state_.trip.avg_speed_mps = message.payload.trip.avg_speed_mps;
        telemetry_state_.trip.distance_m = message.payload.trip.distance_m;
        telemetry_state_.trip.elapsed_sec = message.payload.trip.elapsed_sec;
        telemetry_state_.trip.seq++;
        break;
    case bike_hud_TelemetryEnvelope_bike_tag:
        telemetry_state_.bike.cadence_rpm = message.payload.bike.cadence_rpm;
        telemetry_state_.bike.ble_connected = message.payload.bike.ble_connected;
        telemetry_state_.bike.seq++;
        break;
    case bike_hud_TelemetryEnvelope_nav_plan_tag:
        telemetry_state_.navigation.distance_to_go_m = message.payload.nav_plan.distance_to_go_m;
        telemetry_state_.navigation.remaining_waypoints = message.payload.nav_plan.remaining_waypoints;
        telemetry_state_.navigation.seq++;
        break;
    default:
        rx_length_ = 0;
        return;
    }

    received_packet_ = true;
    connection_latched_ = true;
    connection_disconnect_pending_ms_ = 0;
    last_update_ms_ = now;
    rx_length_ = 0;
}

void SerialHilReceiver::update()
{
    while (serial_transport.available() > 0)
    {
        int value = serial_transport.read();
        if (value < 0)
        {
            return;
        }

        uint8_t byte = static_cast<uint8_t>(value);
        if (byte == 0)
        {
            if (rx_length_ > 0)
            {
                processDelimitedFrame();
            }
        }
        else if (rx_length_ < RX_BUFFER_SIZE)
        {
            rx_buffer_[rx_length_++] = byte;
        }
        else
        {
            rx_length_ = 0;
        }
    }
}

bool SerialHilReceiver::isTimedOut() const
{
    if (!received_packet_ || last_update_ms_ == 0)
    {
        return false;
    }
    return (millis() - last_update_ms_) >= timeout_ms_;
}

bool SerialHilReceiver::isMotionTimedOut() const
{
    if (!received_motion_packet_ || last_motion_update_ms_ == 0)
    {
        return true;
    }
    return (millis() - last_motion_update_ms_) >= timeout_ms_;
}

bool SerialHilReceiver::isGnssTimedOut() const
{
    if (telemetry_state_.gnss.seq == 0 || last_gnss_update_ms_ == 0)
    {
        return true;
    }
    return (millis() - last_gnss_update_ms_) >= connection_timeout_ms_;
}

bool SerialHilReceiver::isAttitudeTimedOut() const
{
    if (telemetry_state_.attitude.seq == 0 || last_attitude_update_ms_ == 0)
    {
        return true;
    }
    return (millis() - last_attitude_update_ms_) >= connection_timeout_ms_;
}

bool SerialHilReceiver::isConnected() const
{
    const uint32_t now = millis();
    bool packet_active = received_packet_ &&
                         last_update_ms_ != 0 &&
                         (now - last_update_ms_) < connection_timeout_ms_;
    if (packet_active)
    {
        connection_latched_ = true;
        connection_disconnect_pending_ms_ = 0;
        return true;
    }
    if (connection_disconnect_pending_ms_ == 0)
    {
        connection_disconnect_pending_ms_ = now;
    }
    if ((now - connection_disconnect_pending_ms_) >= HALO_CONNECTION_DEBOUNCE_MS)
    {
        connection_latched_ = false;
    }
    return connection_latched_;
}

bool SerialHilReceiver::isGnssConnected() const
{
    const uint32_t now = millis();
    if (!isGnssTimedOut())
    {
        gnss_connection_latched_ = true;
        gnss_disconnect_pending_ms_ = 0;
        return true;
    }
    if (gnss_disconnect_pending_ms_ == 0)
    {
        gnss_disconnect_pending_ms_ = now;
    }
    if ((now - gnss_disconnect_pending_ms_) >= HALO_CONNECTION_DEBOUNCE_MS)
    {
        gnss_connection_latched_ = false;
    }
    return gnss_connection_latched_;
}

bool SerialHilReceiver::isAttitudeConnected() const
{
    const uint32_t now = millis();
    if (!isAttitudeTimedOut())
    {
        attitude_connection_latched_ = true;
        attitude_disconnect_pending_ms_ = 0;
        return true;
    }
    if (attitude_disconnect_pending_ms_ == 0)
    {
        attitude_disconnect_pending_ms_ = now;
    }
    if ((now - attitude_disconnect_pending_ms_) >= HALO_CONNECTION_DEBOUNCE_MS)
    {
        attitude_connection_latched_ = false;
    }
    return attitude_connection_latched_;
}
