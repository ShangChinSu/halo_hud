#include "serial_hil_receiver.h"

#include "serial_byte_transport.h"
#include "cobs_framing.h"
#include "telemetry_codec.h"

#include <Arduino.h>
#include <string.h>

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
    case bike_hud_TelemetryEnvelope_bike_tag:
        bike_state_.speed_kmh = message.payload.bike.speed_kmh;
        bike_state_.avg_speed_kmh = message.payload.bike.avg_speed_kmh;
        bike_state_.distance_km = message.payload.bike.distance_km;
        bike_state_.ride_time_sec = message.payload.bike.ride_time_sec;
        bike_state_.cadence_rpm = message.payload.bike.cadence_rpm;
        bike_state_.ble_connected = message.payload.bike.ble_connected;
        bike_state_.last_update_ms = now;
        break;
    case bike_hud_TelemetryEnvelope_imu_tag:
        imu_state_.ax = message.payload.imu.ax;
        imu_state_.ay = message.payload.imu.ay;
        imu_state_.az = message.payload.imu.az;
        imu_state_.gx = message.payload.imu.gx;
        imu_state_.gy = message.payload.imu.gy;
        imu_state_.gz = message.payload.imu.gz;
        imu_state_.slope_deg = message.payload.imu.slope_deg;
        imu_state_.roll_deg = message.payload.imu.roll_deg;
        imu_state_.last_update_ms = now;
        break;
    case bike_hud_TelemetryEnvelope_host_tag:
        strncpy(host_info_state_.title, message.payload.host.title,
                sizeof(host_info_state_.title) - 1);
        host_info_state_.title[sizeof(host_info_state_.title) - 1] = '\0';
        strncpy(host_info_state_.body, message.payload.host.body,
                sizeof(host_info_state_.body) - 1);
        host_info_state_.body[sizeof(host_info_state_.body) - 1] = '\0';
        host_info_state_.battery_pct = message.payload.host.battery_pct;
        host_info_state_.last_update_ms = now;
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
    if (!received_packet_ || bike_state_.last_update_ms == 0)
    {
        return false;
    }
    return (millis() - bike_state_.last_update_ms) >= timeout_ms_;
}

bool SerialHilReceiver::getLatestState(BikeState &out_state)
{
    if (bike_state_.last_update_ms == 0)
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

bool SerialHilReceiver::getLatestImu(ImuState &out_state)
{
    if (imu_state_.last_update_ms == 0)
    {
        return false;
    }
    out_state = imu_state_;
    return true;
}

bool SerialHilReceiver::getLatestHostInfo(HostInfoState &out_state)
{
    if (host_info_state_.last_update_ms == 0)
    {
        return false;
    }
    out_state = host_info_state_;
    return true;
}
