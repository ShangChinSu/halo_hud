#pragma once

#include <Arduino.h>


/**
 * @brief Unified telemetry data model for Bike and UAV dashboards.
 * Represents the shared vehicle state passed to UI and loggers.
 */
struct VehicleMetrics
{
    // Instantaneous readings
    float speed_kph = 0.0f;
    uint16_t cadence_rpm = 0;
    uint8_t heart_rate_bpm = 0;
    float grade_percent = 0.0f;
    float pitch_deg = 0.0f;
    float roll_deg = 0.0f;
    float heading_deg = 0.0f;
    float altitude_m = 0.0f;
    float speed_mps = 0.0f;
    double gnss_lat_deg = 35.718600;
    double gnss_lon_deg = 139.754000;
    float gnss_alt_m = 24.5f;
    float gnss_hdop = 0.85f;
    uint32_t gnss_satellites = 14;
    uint32_t gnss_fix_type = 3;

    // Trip aggregated statistics
    float trip_distance_km = 0.0f;
    float avg_speed_kph = 0.0f;
    float max_speed_kph = 0.0f;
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
};
