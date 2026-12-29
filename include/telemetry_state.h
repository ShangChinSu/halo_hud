#pragma once

#include <stdint.h>

struct MotionState {
    float speed_mps = 0.0f;
    float climb_rate_mps = 0.0f;
    float alt_rel_m = 0.0f;
    uint32_t seq = 0;
};

struct AttitudeState {
    float qw = 0.0f;
    float qx = 0.0f;
    float qy = 0.0f;
    float qz = 0.0f;
    uint32_t seq = 0;
};

struct GnssState {
    double lat_deg = 0.0;
    double lon_deg = 0.0;
    float alt_msl_m = 0.0f;
    uint32_t sat_count = 0;
    uint32_t fix_type = 0;
    bool has_hdop = false;
    float hdop = 0.0f;
    bool has_heading_deg = false;
    float heading_deg = 0.0f;
    bool has_speed_mps = false;
    float speed_mps = 0.0f;
    uint32_t seq = 0;
};

struct ImuState {
    float ax_mps2 = 0.0f;
    float ay_mps2 = 0.0f;
    float az_mps2 = 0.0f;
    float gx_rps = 0.0f;
    float gy_rps = 0.0f;
    float gz_rps = 0.0f;
    float temp_c = 0.0f;
    float dt_sec = 0.0f;
    uint32_t seq = 0;
};

struct TripState {
    float avg_speed_mps = 0.0f;
    float distance_m = 0.0f;
    uint32_t elapsed_sec = 0;
    uint32_t seq = 0;
};

struct BikeState {
    float cadence_rpm = 0.0f;
    bool ble_connected = false;
    uint32_t seq = 0;
};

struct NavigationState {
    float distance_to_go_m = 0.0f;
    uint32_t remaining_waypoints = 0;
    uint32_t seq = 0;
};

struct TelemetryState {
    MotionState motion;
    AttitudeState attitude;
    GnssState gnss;
    ImuState imu;
    TripState trip;
    BikeState bike;
    NavigationState navigation;
};
