#pragma once

#include <Arduino.h>
#include "telemetry_state.h"


/**
 * @brief Unified telemetry data model for Bike and UAV dashboards.
 * Represents the shared vehicle state passed to UI and loggers.
 */
struct VehicleMetrics
{
    // Instantaneous readings
    float speed_mps = 0.0f;
    uint16_t cadence_rpm = 0;
    uint8_t heart_rate_bpm = 0;
    float grade_percent = 0.0f;

    // Essential vehicle (e.g. bike, UAV) information
    float pitch_deg = 0.0f;
    float roll_deg = 0.0f;
    float heading_deg = 0.0f;
    float altitude_m = 0.0f;
    bool attitude_telemetry_connected = false;

    // Latest local or HIL IMU sample
    struct {
        float ax_mps2 = 0.0f;
        float ay_mps2 = 0.0f;
        float az_mps2 = 0.0f;
        float gx_rps = 0.0f;
        float gy_rps = 0.0f;
        float gz_rps = 0.0f;
        float temp_c = 0.0f;
        float dt_sec = 0.0f;
        uint32_t seq = 0;
    } imu;

    // GNSS readings
    struct {
        double lat_deg = 0.0;
        double lon_deg = 0.0;
        float alt_m = 0.0f;
        float hdop = 0.0f;
        float speed_mps = 0.0f;
        float heading_deg = 0.0f;
        bool has_hdop = false;
        bool has_speed = false;
        bool has_heading = false;
        uint32_t satellites = 0;
        uint32_t fix_type = 0;
        bool telemetry_connected = false;
    } gnss;

    // Trip aggregated statistics
    float trip_distance_km = 0.0f;
    float avg_speed_mps = 0.0f;
    float max_speed_mps = 0.0f;
    uint32_t moving_time_sec = 0;
    bool has_trip_stats = false;
    bool has_speed = false;
    bool has_cadence = false;

    // UAV navigation
    float distance_to_target_m = 0.0f;
    uint32_t remaining_waypoints = 0;
    bool has_navigation = false;

    // System status
    uint8_t battery_percent = 100;
    bool is_recording = true;
    bool telemetry_connected = false;
    uint32_t heartbeat_seq = 0;

    // Shared bike ride/rest state. Keep protocol trip fields above synchronized
    // with this state for reset and reminder calculations.
    RideMetrics ride;
};
