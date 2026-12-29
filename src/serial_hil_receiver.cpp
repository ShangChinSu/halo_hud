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
        bike_state_.speed_kmh = telemetry_state_.motion.speed_mps * 3.6f;
        bike_state_.last_update_ms = now;
        bike_last_update_ms_ = now;
        break;
    case bike_hud_TelemetryEnvelope_attitude_tag:
        telemetry_state_.attitude.qw = message.payload.attitude.qw;
        telemetry_state_.attitude.qx = message.payload.attitude.qx;
        telemetry_state_.attitude.qy = message.payload.attitude.qy;
        telemetry_state_.attitude.qz = message.payload.attitude.qz;
        telemetry_state_.attitude.seq++;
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
        imu_state_.ax = telemetry_state_.imu.ax_mps2;
        imu_state_.ay = telemetry_state_.imu.ay_mps2;
        imu_state_.az = telemetry_state_.imu.az_mps2;
        imu_state_.gx = telemetry_state_.imu.gx_rps;
        imu_state_.gy = telemetry_state_.imu.gy_rps;
        imu_state_.gz = telemetry_state_.imu.gz_rps;
        imu_state_.last_update_ms = now;
        imu_last_update_ms_ = now;
        break;
    case bike_hud_TelemetryEnvelope_trip_tag:
        telemetry_state_.trip.avg_speed_mps = message.payload.trip.avg_speed_mps;
        telemetry_state_.trip.distance_m = message.payload.trip.distance_m;
        telemetry_state_.trip.elapsed_sec = message.payload.trip.elapsed_sec;
        telemetry_state_.trip.seq++;
        bike_state_.avg_speed_kmh = telemetry_state_.trip.avg_speed_mps * 3.6f;
        bike_state_.distance_km = telemetry_state_.trip.distance_m / 1000.0f;
        bike_state_.ride_time_sec = telemetry_state_.trip.elapsed_sec;
        bike_state_.last_update_ms = now;
        bike_last_update_ms_ = now;
        break;
    case bike_hud_TelemetryEnvelope_bike_tag:
        telemetry_state_.bike.cadence_rpm = message.payload.bike.cadence_rpm;
        telemetry_state_.bike.ble_connected = message.payload.bike.ble_connected;
        telemetry_state_.bike.seq++;
        bike_state_.cadence_rpm = telemetry_state_.bike.cadence_rpm;
        bike_state_.ble_connected = telemetry_state_.bike.ble_connected;
        bike_state_.last_update_ms = now;
        bike_last_update_ms_ = now;
        break;
    case bike_hud_TelemetryEnvelope_nav_plan_tag:
        telemetry_state_.navigation.distance_to_go_m = message.payload.nav_plan.distance_to_go_m;
        telemetry_state_.navigation.remaining_waypoints = message.payload.nav_plan.remaining_waypoints;
        telemetry_state_.navigation.seq++;
        bike_state_.last_update_ms = now;
        bike_last_update_ms_ = now;
        break;
    default:
        rx_length_ = 0;
        return;
    }

    received_packet_ = true;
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
    if (!received_packet_ || bike_last_update_ms_ == 0)
    {
        return false;
    }
    return (millis() - bike_last_update_ms_) >= timeout_ms_;
}

bool SerialHilReceiver::getLatestState(LegacyBikeState &out_state)
{
    if (bike_last_update_ms_ == 0)
    {
        return false;
    }
    out_state = bike_state_;
    if (isTimedOut())
    {
        out_state.speed_kmh = 0.0f;
    }
    return true;
}

bool SerialHilReceiver::getLatestImu(LegacyImuState &out_state)
{
    if (imu_last_update_ms_ == 0)
    {
        return false;
    }
    out_state = imu_state_;
    return true;
}
